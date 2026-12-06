# Echo Show 8 (1st generation) — Crown

FrankenASP V3 implementation for **Echo Show 8 (1st generation)** (`crown`, C7H6N3). Crown is officially supported since FrankenASP 3.7, thanks to [@njoythegame](https://github.com/njoythegame).

## Supported firmware

| Fire OS | Amazon build (CLI identifier) |
| --- | --- |
| **6.5.7.3** (NS6573/7595) | **13054618500** |

This factory firmware profile has been validated on physical hardware with TECHO5 v1.6.64. Other firmware versions have not been verified.

## Installation

Use the [Crown release package](https://github.com/dmit2k/frankenasp-v3/releases/latest) and a compatible TECHO5 build with Crown software-reference support (v1.6.63 or later).

Supply the compatible factory files from your own device's backup or a matching full Amazon OTA. **An OTA is not required if you have a compatible backup or verified extraction cache.**

- **Recommended (Linux x86_64):** use [asp-extractor](../../docs/ASP-EXTRACTOR.md) with an owner-provided full OTA (`--ota`) or supported raw ext4 backup images (`--backup-dir`), including raw ext4 partition backups from TWRP. Transfer the selected cache and Crown release using `deploy-all`, then install on the Echo.
- **Directly on the Echo:** use [asp-installer](../../docs/ASP-INSTALL.md) with a compatible full OTA or an existing verified factory cache.

The backup workflow has been tested on Crown. Backup images must be regular files, not symbolic links; compressed or tar-based backups are not accepted directly. See the desktop guide for supported formats.

Crown uses the bundled runtime mode. The installer automatically applies the required Speaker configuration change to the local deployment copy; no manual firmware or configuration modification is needed. The factory cache remains unchanged.

Disable External ASP before installation or updates. Verify the installed runtime, then enable External ASP in TECHO5. Neither the release nor the installer distributes original Amazon firmware, factory libraries or calibration data.

## Audio processing

The helper uses the factory ASR and Speaker pipelines with four microphone channels and two playback-reference channels. It synchronizes the playback reference for acoustic echo cancellation and preserves the original factory PCM output without additional gain or limiting.

## Testing status

- Host tests, ASAN and UBSAN, and factory-runtime validation in QEMU: **passed**.
- Physical Echo Show 8 (1st generation): activation, wake-word detection and STT during playback, mute/unmute, playback resume and automatic fallback recovery **verified**.
- Desktop extraction from a raw ext4 backup, installation lifecycle (update, check and rollback): **verified**.

Hardware validation covered one Crown device; it is not an exhaustive compatibility or long-duration stability claim. See [PR #4](https://github.com/dmit2k/frankenasp-v3/pull/4) for the contributor's detailed measurements and hardware report.

## Building and tests

Run from `platforms/crown/`:

```sh
make test
make sanitize
```

For ARM32 target builds, provide the appropriate toolchains and an owner-supplied compatible factory runtime. Keep both output directories outside the source checkout:

```sh
OUT_DIR=/path/to/child-build BIONIC_ROOT=/path/to/factory-runtime ./build_bionic.sh
OUT_DIR=/path/to/launcher-build ./build_launcher.sh
```

Use the [universal release packager](../../docs/RELEASING.md) with Crown's `release-contract.json` and the required platform-owned configuration transformation resource:

```sh
--data assets/factory-config-transform.json=lib/rootfs/factory/factory-config-transform.json:platforms/crown/factory-config-transform.json
```

The resource path above is relative to the repository root.
