// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/features/performance/performance.h"

#include "ayu/ayu_settings.h"
#include "base/basic_types.h"
#include "base/timer.h"

#include <gsl/util>
#include "ui/power_saving.h"

#include <QtCore/QFile>
#include <QtCore/QStringList>
#include <QtCore/QThread>
#include <QtCore/QThreadPool>
#include <QtGui/QPixmapCache>

#include <algorithm>

#if defined Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace AyuFeatures::Performance {
namespace {

constexpr auto kPollInterval = crl::time(5000);
constexpr auto kConfirmDelay = crl::time(15000);
constexpr auto kMinDwell = crl::time(60000);
constexpr auto kWeakCores = 4;
constexpr auto kWeakMemory = uint64(8) * 1024 * 1024 * 1024;
constexpr auto kLowMemoryPart = uint64(12);
constexpr auto kHeavyAppWorkingSet = uint64(1500) * 1024 * 1024;

struct MemoryInfo {
	uint64 total = 0;
	uint64 available = 0;
};

struct State {
	bool weakPc = false;
	bool ots = false;
	bool lowMemory = false;
	bool busyApp = false;
	bool fullscreenApp = false;
	bool pressure = false;
	bool active = false;
	bool stripVisuals = false;
};

[[nodiscard]] PowerSaving::Flags PerformanceFlags() {
	return PowerSaving::kAll;
}

[[nodiscard]] MemoryInfo ReadMemory() {
#if defined Q_OS_WIN
	auto status = MEMORYSTATUSEX{ sizeof(MEMORYSTATUSEX) };
	if (GlobalMemoryStatusEx(&status)) {
		return { status.ullTotalPhys, status.ullAvailPhys };
	}
	return {};
#else
	auto result = MemoryInfo();
	const auto pageSize = sysconf(_SC_PAGE_SIZE);
	const auto pages = sysconf(_SC_PHYS_PAGES);
	if (pageSize > 0 && pages > 0) {
		result.total = uint64(pageSize) * uint64(pages);
		result.available = result.total;
	}
#if !defined Q_OS_MAC
	auto file = QFile(u"/proc/meminfo"_q);
	if (file.open(QIODevice::ReadOnly)) {
		const auto lines = QString::fromLatin1(file.readAll()).split('\n');
		auto total = uint64(0);
		auto available = uint64(0);
		for (const auto &line : lines) {
			const auto parts = line.split(' ', Qt::SkipEmptyParts);
			if (parts.size() < 2) {
				continue;
			}
			if (parts[0] == u"MemTotal:"_q) {
				total = parts[1].toULongLong() * 1024;
			} else if (parts[0] == u"MemAvailable:"_q) {
				available = parts[1].toULongLong() * 1024;
			}
		}
		if (total) {
			result.total = total;
			result.available = available;
		}
	}
#endif
	return result;
#endif
}

[[nodiscard]] bool IsOtsOS() {
#if !defined Q_OS_WIN && !defined Q_OS_MAC
	if (QFile::exists(u"/etc/ots/system.conf"_q)) {
		return true;
	}
	auto file = QFile(u"/etc/os-release"_q);
	if (file.open(QIODevice::ReadOnly)) {
		const auto data = QString::fromUtf8(file.readAll()).toLower();
		return data.contains(u"otsos"_q) || data.contains(u"ots os"_q);
	}
#endif
	return false;
}

#if defined Q_OS_WIN
struct ForegroundApp {
	bool heavy = false;
	bool fullscreen = false;
};

[[nodiscard]] ForegroundApp InspectForegroundApp() {
	auto result = ForegroundApp();
	const auto window = GetForegroundWindow();
	if (!window) {
		return result;
	}
	auto processId = DWORD();
	GetWindowThreadProcessId(window, &processId);
	if (processId == GetCurrentProcessId()) {
		return result;
	}
	const auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
	if (!process) {
		return result;
	}
	const auto guard = gsl::finally([=] { CloseHandle(process); });
	auto info = PROCESS_MEMORY_COUNTERS_EX{};
	info.cb = sizeof(info);
	if (GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&info), sizeof(info))) {
		result.heavy = (info.WorkingSetSize >= kHeavyAppWorkingSet)
			|| (info.PrivateUsage >= kHeavyAppWorkingSet);
	}
	auto rect = RECT();
	if (GetWindowRect(window, &rect)) {
		const auto monitor = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);
		auto monitorInfo = MONITORINFO{ sizeof(MONITORINFO) };
		if (GetMonitorInfo(monitor, &monitorInfo)) {
			const auto &area = monitorInfo.rcMonitor;
			result.fullscreen = rect.left <= area.left
				&& rect.top <= area.top
				&& rect.right >= area.right
				&& rect.bottom >= area.bottom;
		}
	}
	return result;
}
#endif

[[nodiscard]] State DetectState() {
	const auto &settings = AyuSettings::getInstance();
	const auto manual = settings.performanceMode();
	const auto automatic = settings.autoPerformanceMode();

	const auto memory = ReadMemory();
	const auto cores = QThread::idealThreadCount();
	auto state = State();
	state.weakPc = (cores > 0 && cores <= kWeakCores)
		|| (memory.total > 0 && memory.total <= kWeakMemory);
	state.ots = IsOtsOS();
	state.lowMemory = (memory.total > 0)
		&& (memory.available * 100 / memory.total < kLowMemoryPart);
#if defined Q_OS_WIN
	const auto foreground = InspectForegroundApp();
	state.busyApp = foreground.heavy || foreground.fullscreen;
	state.fullscreenApp = foreground.fullscreen;
#endif
	state.pressure = state.ots || state.lowMemory || state.busyApp;
	state.active = manual || (automatic && (state.pressure || state.weakPc));
	state.stripVisuals = manual || (automatic && state.pressure);
	return state;
}

void SetPriorityLevel(int level) {
#if defined Q_OS_WIN
	const auto priority = (level >= 2)
		? IDLE_PRIORITY_CLASS
		: (level == 1)
		? BELOW_NORMAL_PRIORITY_CLASS
		: NORMAL_PRIORITY_CLASS;
	SetPriorityClass(GetCurrentProcess(), priority);
#else
	if (level > 0) {
		setpriority(PRIO_PROCESS, 0, level >= 2 ? 19 : 10);
	} else {
		setpriority(PRIO_PROCESS, 0, 0);
	}
#endif
}

class Manager final {
public:
	void start();
	void refresh();

	[[nodiscard]] bool active() const {
		return _active.current();
	}
	[[nodiscard]] rpl::producer<bool> activeValue() const {
		return _active.value();
	}
	[[nodiscard]] rpl::producer<QString> statusValue() const {
		return _status.value();
	}

private:
	base::Timer _timer;
	rpl::variable<bool> _active = false;
	rpl::variable<QString> _status;
	rpl::lifetime _lifetime;
	bool _started = false;
	bool _applied = false;
	bool _appliedVisuals = false;
	bool _candidate = false;
	int _priorityLevel = 0;
	crl::time _candidateSince = 0;
	crl::time _lastSwitch = 0;
	int _oldThreadCount = 0;
	int _oldPixmapLimit = 0;
};

void Manager::start() {
	if (_started) {
		return;
	}
	_started = true;

	_timer.setCallback([=] {
		refresh();
		_timer.callOnce(kPollInterval);
	});
	_timer.callOnce(kPollInterval);

	const auto &settings = AyuSettings::getInstance();
	settings.autoPerformanceModeValue(
	) | rpl::on_next([=] {
		refresh();
	}, _lifetime);
	settings.performanceModeValue(
	) | rpl::on_next([=] {
		refresh();
	}, _lifetime);

	const auto initial = DetectState();
	if (initial.active) {
		_candidate = true;
		_candidateSince = crl::now() - kConfirmDelay;
	}
	refresh();
}

void Manager::refresh() {
	const auto state = DetectState();
	const auto now = crl::now();
	const auto &settings = AyuSettings::getInstance();

	auto active = _applied;
	if (state.active != _candidate) {
		_candidate = state.active;
		_candidateSince = now;
	}
	if (_candidate != active
		&& now - _candidateSince >= kConfirmDelay
		&& now - _lastSwitch >= kMinDwell) {
		active = _candidate;
	}
	if (!settings.autoPerformanceMode() && !settings.performanceMode()) {
		active = false;
		_candidate = false;
	}
	if (active != _applied) {
		_applied = active;
		_lastSwitch = now;
		if (active) {
			_oldThreadCount = QThreadPool::globalInstance()->maxThreadCount();
			_oldPixmapLimit = QPixmapCache::cacheLimit();
			QThreadPool::globalInstance()->setMaxThreadCount(
				std::min(state.ots || state.weakPc ? 1 : 2, _oldThreadCount));
			QPixmapCache::setCacheLimit(
				std::min(state.ots || state.weakPc ? 512 : 2048, _oldPixmapLimit));
		} else {
			QThreadPool::globalInstance()->setMaxThreadCount(_oldThreadCount);
			QPixmapCache::setCacheLimit(_oldPixmapLimit);
		}
	}
	const auto priority = !_applied
		? 0
		: (state.busyApp || state.lowMemory)
		? 2
		: 1;
	if (priority != _priorityLevel) {
		_priorityLevel = priority;
		SetPriorityLevel(priority);
	}
	const auto stripVisuals = _applied && state.stripVisuals;
	if (stripVisuals != _appliedVisuals) {
		_appliedVisuals = stripVisuals;
		PowerSaving::SetExtra(stripVisuals
			? PerformanceFlags()
			: PowerSaving::Flags());
	}

	_active = _applied;

	auto reasons = QStringList();
	if (state.ots) {
		reasons.push_back(u"OtsOS"_q);
	}
	if (state.busyApp) {
		reasons.push_back(u"busy app"_q);
	}
	if (state.lowMemory) {
		reasons.push_back(u"high memory load"_q);
	}
	if (state.weakPc) {
		reasons.push_back(u"low-end PC"_q);
	}
	if (settings.performanceMode()) {
		reasons.push_front(u"manual"_q);
	}
	_status = _applied
		? (reasons.isEmpty()
			? u"Active"_q
			: (u"Active: "_q + reasons.join(u", "_q)))
		: settings.autoPerformanceMode()
		? u"Automatic: no issues detected"_q
		: u"Off"_q;
}

[[nodiscard]] Manager &Instance() {
	static auto manager = Manager();
	return manager;
}

} // namespace

void Start() {
	Instance().start();
}

void Refresh() {
	Instance().refresh();
}

bool Active() {
	return Instance().active();
}

rpl::producer<bool> ActiveValue() {
	return Instance().activeValue();
}

rpl::producer<QString> StatusValue() {
	return Instance().statusValue();
}

} // namespace AyuFeatures::Performance
