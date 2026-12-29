# IsraelGram

Свой мод-клиент Телеграма на базе AyuGram Desktop (форк официального Telegram Desktop).

## Что это

IsraelGram подключается к обычным серверам Телеграма — отдельного сервера нет. Все стандартные функции
Телеграма доступны как есть, а поверх них включены возможности мода:

- сохранение удалённых и отредактированных сообщений (`ayudata.db`);
- просмотр удалённых сообщений через меню чата → **View Deleted**;
- anti-recall, Ghost Mode, фильтры сообщений, настройка внешнего вида и шрифтов;
- streamer mode, перевод сообщений и прочие возможности AyuGram.

## Важное ограничение

Удалённые сообщения сохраняются, **только если приложение было запущено и сообщение попало в локальный
кэш в момент удаления**. Если сообщение удалили, пока клиент был закрыт или чат не открывался,
восстановить его невозможно — это ограничение механизма, а не баг.

## Сборка (Windows, x64)

1. Visual Studio 2022 Build Tools, C++ workload, toolset v14.44, Windows 11 SDK 10.0.26100.0.
2. Python 3.11, Git, CMake, Ninja.
3. Из `x64 Native Tools Command Prompt`:

```bat
cd E:\IsraelGram
Telegram\build\prepare\win.bat skip-release
cd Telegram
configure.bat x64 -D TDESKTOP_API_ID=<ваш id> -D TDESKTOP_API_HASH=<ваш hash>
cmake --build ..\out --config Debug --target Telegram
```

Готовый исполняемый файл: `out\Debug\IsraelGram.exe`.

## Кредиты и лицензия

Основа — [AyuGram Desktop](https://github.com/AyuGram/AyuGramDesktop) и
[Telegram Desktop](https://github.com/telegramdesktop/tdesktop), GPLv3 с исключением OpenSSL.
Изменения брендинга и иконки — часть IsraelGram.
