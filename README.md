# IsraelGram Desktop

IsraelGram is a customized Telegram Desktop client for Windows and Linux, with a focus on privacy, appearance customization and low resource usage.

- Channel: https://t.me/israelgramOFF
- Releases: https://t.me/IsraelGramReleases
- Source / issues / releases: https://github.com/maindoticaf/IsraelGram

## Features

- IsraelGram Preferences with customizable appearance and app icons (rounded IsraelGram icons)
- Anti-recall and deleted message archive, message filters, Ghost Mode
- Streamer Mode, font and UI customization
- Music controls in the system tray, with an on/off setting
- Performance Mode with automatic detection of weak PCs, OtsOS, memory pressure and heavy fullscreen apps
- Shekel visual currency instead of Stars (visual only; server-side payments stay Telegram Stars)

## Build (Windows, x64)

1. Visual Studio 2022 Build Tools (C++ workload), Windows 11 SDK, Python 3.11, CMake, Ninja.
2. Prepare dependencies in `../Libraries` and `../ThirdParty` as required by Telegram Desktop.
3. From an x64 Native Tools Command Prompt:

```bat
Telegram\build\prepare\win.bat skip-release
cd Telegram
configure.bat x64 -D TDESKTOP_API_ID=<your_id> -D TDESKTOP_API_HASH=<your_hash>
cmake --build ..\out --config Debug --target Telegram
```

Executable: `out/Debug/IsraelGram.exe`.

## Releases and portable builds

See [RELEASE.md](RELEASE.md) for Windows portable packaging and Linux tarball packaging.
The Linux tarball `IsraelGram-linux-x86_64.tar.gz` is compatible with OtsOS (`ots get israelgram`).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Fork the repository, make your change and open a pull request.

## Credits and license

Based on Telegram Desktop and AyuGram Desktop (GPLv3 with OpenSSL exception). See [LEGAL](LEGAL) and [LICENSE](LICENSE).
