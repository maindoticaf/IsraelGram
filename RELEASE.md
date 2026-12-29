# Making an IsraelGram release

Releases are published at `https://github.com/maindoticaf/IsraelGram/releases` and announced in https://t.me/IsraelGramReleases.

## Rules

- Never attach `tdata/`, `ayudata.db`, `ayu_settings.json`, logs, PDBs or any personal data.
- Build Release configuration only for published binaries (Debug is for development only).
- Attach SHA-256 checksums for every asset.

## Windows portable

1. Build Release x64 with Visual Studio 2022 (see `README.md`, use `--config Release`).
2. Create a folder containing:
   - `IsraelGram.exe`
   - `modules/` from the build output
   - empty `TelegramForcePortable` marker (keeps all data next to the EXE)
   - `README.txt`
3. Zip it as `IsraelGram-win64-portable.zip`.

## Linux x86_64 (including OtsOS)

1. Build on Linux (glibc or musl) with Qt5/Qt6 dependencies, or via the supplied Docker environment `Telegram/build/docker/centos_env/build_debug.sh` adapted for Release.
2. From `Portable/Linux/IsraelGram`, run:
   ```sh
   ./make_tarball.sh /path/to/IsraelGram
   ```
3. This creates `IsraelGram-linux-x86_64.tar.gz` — the exact asset name expected by OtsOS `ots get israelgram`.
4. Attach it to the GitHub Release and update `israelgram_sha256` in OtsOS `/etc/ots/apps.conf`.

## Automated release

Pushing a tag `v*` triggers `.github/workflows/release.yml`, which builds the Windows portable ZIP and Linux tarball and publishes them to GitHub Releases.
