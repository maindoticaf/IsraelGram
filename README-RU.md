# IsraelGram Desktop

IsraelGram — кастомный клиент Telegram для Windows и Linux с упором на приватность, кастомизацию и низкое потребление ресурсов.

- Канал: https://t.me/israelgramOFF
- Релизы: https://t.me/IsraelGramReleases
- Исходный код /issue/релизы: https://github.com/maindoticaf/IsraelGram

## Возможности

- IsraelGram Preferences: настройки внешнего вида и круглые иконки приложения
- Анти-удалёнка и архив удалённых сообщений, фильтры сообщений, Ghost Mode
- Streamer Mode, настройка шрифтов и интерфейса
- Управление музыкой в трее с отдельным выключателем
- Performance Mode: автоматический режим для слабых ПК, OtsOS, нехватки ОЗУ и тяжёлых игр
- Визуальная замена Stars на шекель (только отображение, серверные платежи остаются Stars)

## Сборка (Windows, x64)

1. Visual Studio 2022 Build Tools (C++), Windows 11 SDK, Python 3.11, CMake, Ninja.
2. Зависимости в `../Libraries` и `../ThirdParty` по требованиям Telegram Desktop.
3. В x64 Native Tools Command Prompt:

```bat
Telegram\build\prepare\win.bat skip-release
cd Telegram
configure.bat x64 -D TDESKTOP_API_ID=<ваш_id> -D TDESKTOP_API_HASH=<ваш_hash>
cmake --build ..\out --config Debug --target Telegram
```

Файл: `out/Debug/IsraelGram.exe`.

## Релизы и portable

См. [RELEASE.md](RELEASE.md). Для OtsOS подходит архив `IsraelGram-linux-x86_64.tar.gz` (`ots get israelgram`).

## Участие в разработке

См. [CONTRIBUTING.md](CONTRIBUTING.md): сделай fork, изменения и pull request.

## Основа и лицензия

На базе Telegram Desktop и AyuGram Desktop, GPLv3 с исключением OpenSSL. См. [LEGAL](LEGAL) и [LICENSE](LICENSE).
