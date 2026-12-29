/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "tray.h"
#include "tray_accounts_menu.h"

#include "core/application.h"
#include "core/core_settings.h"
#include "data/data_document.h"
#include "media/audio/media_audio.h"
#include "media/player/media_player_instance.h"
#include "platform/platform_notifications_manager.h"
#include "platform/platform_specific.h"
#include "ui/text/format_song_document_name.h"
#include "lang/lang_keys.h"

#include <QtWidgets/QApplication>

// AyuGram includes
#include "ayu/ayu_settings.h"
#include "window/window_controller.h"
#include "lang_auto.h"


namespace Core {

namespace {

[[nodiscard]] QString TraySongName(not_null<DocumentData*> document) {
	auto result = Ui::Text::FormatSongNameFor(document).string();
	constexpr auto kLimit = 40;
	if (result.size() > kLimit) {
		result = result.left(kLimit - 3) + QStringLiteral("...");
	}
	return result;
}

} // namespace

Tray::Tray() {
}

void Tray::create() {
	rebuildMenu();
	using WorkMode = Settings::WorkMode;
	if (Core::App().settings().workMode() != WorkMode::WindowOnly) {
		_tray.createIcon();
	}

	Core::App().settings().workModeValue(
	) | rpl::combine_previous(
	) | rpl::on_next([=](WorkMode previous, WorkMode state) {
		const auto wasHasIcon = (previous != WorkMode::WindowOnly);
		const auto nowHasIcon = (state != WorkMode::WindowOnly);
		if (wasHasIcon != nowHasIcon) {
			if (nowHasIcon) {
				_tray.createIcon();
			} else {
				_tray.destroyIcon();
			}
		}
	}, _tray.lifetime());

	Core::App().settings().trayIconMonochromeChanges(
	) | rpl::on_next([=] {
		updateIconCounters();
	}, _tray.lifetime());

	Core::App().passcodeLockChanges(
	) | rpl::on_next([=] {
		rebuildMenu();
	}, _tray.lifetime());

	Media::Player::instance()->trackChanged(
	) | rpl::on_next([=] {
		rebuildMenu();
	}, _tray.lifetime());

	AyuSettings::getInstance().showMusicInTrayChanges(
	) | rpl::on_next([=] {
		rebuildMenu();
	}, _tray.lifetime());

	TrayAccountsMenu::SetupChangesSubscription(
		[=] { rebuildMenu(); },
		_tray.lifetime());

	_tray.iconClicks(
	) | rpl::on_next([=] {
		const auto skipTrayClick = (_lastTrayClickTime > 0)
			&& (crl::now() - _lastTrayClickTime
				< QApplication::doubleClickInterval());
		if (!skipTrayClick) {
			_activeForTrayIconAction = Core::App().isActiveForTrayMenu();
			_minimizeMenuItemClicks.fire({});
			_lastTrayClickTime = crl::now();
		}
	}, _tray.lifetime());
}

void Tray::rebuildMenu() {
	_tray.destroyMenu();
	_tray.createMenu();

	{
		auto minimizeText = _textUpdates.events(
		) | rpl::map([=] {
			_activeForTrayIconAction = Core::App().isActiveForTrayMenu();
			return _activeForTrayIconAction
				? tr::lng_minimize_to_tray(tr::now)
				: tr::lng_open_from_tray(tr::now).replace("Telegram", "IsraelGram");
		});

		_tray.addAction(
			std::move(minimizeText),
			[=] { _minimizeMenuItemClicks.fire({}); });
	}

	if (!Core::App().passcodeLocked()) {
		auto notificationsText = _textUpdates.events(
		) | rpl::map([=] {
			return Core::App().settings().desktopNotify()
				? tr::lng_disable_notifications_from_tray(tr::now)
				: tr::lng_enable_notifications_from_tray(tr::now);
		});

		_tray.addAction(
			std::move(notificationsText),
			[=] { toggleSoundNotifications(); });
	}

	if (AyuSettings::getInstance().showMusicInTray()) {
		const auto player = Media::Player::instance();
		if (player->current(AudioMsgId::Type::Song).audio()) {
			auto musicText = rpl::merge(
				_textUpdates.events_starting_with({}),
				player->updatedNotifier() | rpl::map_to(rpl::empty)
			) | rpl::map([=] {
				const auto state = player->getState(AudioMsgId::Type::Song);
				const auto current = player->current(AudioMsgId::Type::Song);
				const auto document = current.audio();
				const auto name = document
					? TraySongName(document)
					: QString();
				const auto action = Media::Player::ShowPauseIcon(state.state)
					? tr::lng_shortcuts_media_pause(tr::now)
					: tr::lng_shortcuts_media_play(tr::now);
				return name.isEmpty()
					? action
					: (action + QStringLiteral(" - ") + name);
			}) | rpl::distinct_until_changed();
			_tray.addAction(std::move(musicText), [=] {
				player->playPause(AudioMsgId::Type::Song);
			});
			if (player->nextAvailable(AudioMsgId::Type::Song)) {
				_tray.addAction(
					rpl::single(tr::lng_shortcuts_media_next(tr::now)),
					[=] { player->next(AudioMsgId::Type::Song); });
			}
			if (player->previousAvailable(AudioMsgId::Type::Song)) {
				_tray.addAction(
					rpl::single(tr::lng_shortcuts_media_previous(tr::now)),
					[=] { player->previous(AudioMsgId::Type::Song); });
			}
		}
	}

	const auto &settings = AyuSettings::getInstance();

	if (settings.showGhostToggleInTray()) {
		auto ghostActiveChanges = AyuSettings::getInstance().useGlobalGhostModeValue()
			| rpl::map([](bool) {
				return AyuSettings::ghost().ghostModeActiveValue();
			})
			| rpl::flatten_latest();

		auto turnGhostModeText = rpl::combine(
			_textUpdates.events_starting_with({}),
			std::move(ghostActiveChanges)
		) | rpl::map([=](auto, bool active) {
			return active
				? tr::ayu_DisableGhostModeTray(tr::now)
				: tr::ayu_EnableGhostModeTray(tr::now);
		});
		_tray.addAction(
			std::move(turnGhostModeText),
			[=]
			{
				auto &ghost = AyuSettings::ghost();
				ghost.setGhostModeEnabled(!ghost.isGhostModeActive());
			});
	}

	if (settings.showStreamerToggleInTray()) {
		auto turnStreamerModeText = rpl::combine(
			_textUpdates.events_starting_with({}),
			AyuSettings::getInstance().streamerModeValue()
		) | rpl::map([=](auto, bool enabled) {
			return enabled
					   ? tr::ayu_DisableStreamerModeTray(tr::now)
					   : tr::ayu_EnableStreamerModeTray(tr::now);
		});
		_tray.addAction(
			std::move(turnStreamerModeText),
			[]
			{
				auto &ayuSettings = AyuSettings::getInstance();
				ayuSettings.setStreamerMode(!ayuSettings.streamerMode());
			});
	}

	auto quitText = _textUpdates.events(
	) | rpl::map([=]
	{
		return tr::lng_quit_from_tray(tr::now).replace("Telegram", "IsraelGram");
	});
	_tray.addAction(std::move(quitText), [] { Core::Quit(); });

	TrayAccountsMenu::Fill(_tray);

	updateMenuText();
}

void Tray::updateMenuText() {
	_textUpdates.fire({});
}

void Tray::updateIconCounters() {
	_tray.updateIcon();
}

rpl::producer<> Tray::aboutToShowRequests() const {
	return _tray.aboutToShowRequests();
}

rpl::producer<> Tray::showFromTrayRequests() const {
	return rpl::merge(
		_tray.showFromTrayRequests(),
		_minimizeMenuItemClicks.events() | rpl::filter([=] {
			return !_activeForTrayIconAction;
		})
	);
}

rpl::producer<> Tray::hideToTrayRequests() const {
	auto triggers = rpl::merge(
		_tray.hideToTrayRequests(),
		_minimizeMenuItemClicks.events() | rpl::filter([=] {
			return _activeForTrayIconAction;
		})
	);
	if (_tray.hasTrayMessageSupport()) {
		return std::move(triggers) | rpl::map([=]() -> rpl::empty_value {
			_tray.showTrayMessage();
			return {};
		});
	} else {
		return triggers;
	}
}

void Tray::toggleSoundNotifications() {
	auto soundNotifyChanged = false;
	auto flashBounceNotifyChanged = false;
	auto &settings = Core::App().settings();
	settings.setDesktopNotify(!settings.desktopNotify());
	if (settings.desktopNotify()) {
		if (settings.rememberedSoundNotifyFromTray()
			&& !settings.soundNotify()) {
			settings.setSoundNotify(true);
			settings.setRememberedSoundNotifyFromTray(false);
			soundNotifyChanged = true;
		}
		if (settings.rememberedFlashBounceNotifyFromTray()
			&& !settings.flashBounceNotify()) {
			settings.setFlashBounceNotify(true);
			settings.setRememberedFlashBounceNotifyFromTray(false);
			flashBounceNotifyChanged = true;
		}
	} else {
		if (settings.soundNotify()) {
			settings.setSoundNotify(false);
			settings.setRememberedSoundNotifyFromTray(true);
			soundNotifyChanged = true;
		} else {
			settings.setRememberedSoundNotifyFromTray(false);
		}
		if (settings.flashBounceNotify()) {
			settings.setFlashBounceNotify(false);
			settings.setRememberedFlashBounceNotifyFromTray(true);
			flashBounceNotifyChanged = true;
		} else {
			settings.setRememberedFlashBounceNotifyFromTray(false);
		}
	}
	Core::App().saveSettingsDelayed();
	using Change = Window::Notifications::ChangeType;
	auto &notifications = Core::App().notifications();
	notifications.notifySettingsChanged(Change::DesktopEnabled);
	if (soundNotifyChanged) {
		notifications.notifySettingsChanged(Change::SoundEnabled);
	}
	if (flashBounceNotifyChanged) {
		notifications.notifySettingsChanged(Change::FlashBounceEnabled);
	}
}

bool Tray::has() const {
	return _tray.hasIcon() && Platform::TrayIconSupported();
}

} // namespace Core
