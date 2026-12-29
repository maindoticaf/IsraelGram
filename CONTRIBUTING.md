# Contributing to IsraelGram

Thanks for contributing! IsraelGram is based on Telegram Desktop / AyuGram Desktop, so follow the repository style guides in `AGENTS.md` and `REVIEW.md`.

## Workflow

1. Fork `https://github.com/maindoticaf/IsraelGram`.
2. Create a branch from `main`.
3. Make a focused change; keep production code free of debug-only machinery (see `AGENTS.md`).
4. Use Debug builds for testing: `cmake --build out --config Debug --target Telegram`.
5. Open a pull request describing what changed and why.

## Important rules

- Never commit personal data: `out/`, `tdata/`, `ayudata.db`, `ayu_settings.json`, logs, tokens, API hashes, session files, account IDs.
- Keep Windows text files with CRLF and UTF-8 without BOM.
- Do not hardcode UI sizes; define them in `.style` files.
- Keep upstream includes separate from IsraelGram/AyuGram includes (`// AyuGram includes` marker).
- New binary settings must be appended at the end of serialization streams with `!stream.atEnd()` guards.

## Where to start

- `Telegram/SourceFiles/ayu/` — IsraelGram-specific features and settings UI.
- `Telegram/SourceFiles/ayu/features/performance/` — Performance Mode and OtsOS detection.
- `Telegram/Resources/art/ayu/` and `Telegram/Resources/qrc/ayu/ayu.qrc` — app icons.
