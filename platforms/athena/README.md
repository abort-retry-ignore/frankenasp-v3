# Echo Show 8 (2nd generation) — Athena

FrankenASP V3 implementation for **Echo Show 8 (2nd generation)** (`athena`).

## Supported firmware

| Fire OS | Amazon build |
| --- | --- |
| **7574.1** | **PS75741-7080** |
| **7574.1** | **PS75741-7081** |
| **7574.1** | **PS75741-7082** |

The build IDs above use the exact normalized form accepted by the `--firmware` CLI (Amazon build labels may use `/` instead of `-`).

These are the currently documented firmware builds for the Athena native TECHO5 External ASP helper. Only **PS75741-7080** has been tested with live audio on a physical device; the remaining listed builds have been verified against extracted factory files.

### Additional factory-library validation (not a hardware support claim)

| Fire OS | Amazon build | Evidence |
| --- | --- | --- |
| 7575.1 | PS75751-7806 | Verified Cache V2 inventory; matching extracted ASP ELF/library fingerprint |
| 7575.1 | PS75751-7809 | Verified Cache V2 inventory; matching extracted ASP ELF/library fingerprint |

These additional factory caches have identical selected ASP libraries to the 7574.1 builds, but their firmware metadata and other resources differ. They are **not** yet listed as hardware-validated native helper firmware. Matching library fingerprints alone do not prove runtime compatibility. Other firmware builds have not been verified.

## Installation

Use the Athena package from [GitHub Releases](https://github.com/dmit2k/frankenasp-v3/releases/latest) and a compatible TECHO5 build with External ASP V3 support.

Follow the [desktop extraction and deployment guide](../../docs/ASP-EXTRACTOR.md) (recommended) or the [on-device installation guide](../../docs/ASP-INSTALL.md). Supply compatible factory files from an owner-provided full OTA, supported backup or verified extraction cache. Factory firmware is not distributed with FrankenASP.

## Audio processing

The helper processes the native microphone and playback-reference streams through the original factory ASP and returns mono PCM to TECHO5. Athena uses a hardware stereo playback reference; its platform-owned channel map allows microphone and reference routing to be configured independently.

## Testing status

- Host tests, ASAN and UBSAN: **passed**.
- Physical Echo Show 8: startup and live audio processing **verified** with **PS75741-7080**.
- Controlled acoustic comparison: **completed** on the tested device; see the [acoustic comparison report](../../docs/athena-acoustic-comparison-20261025.md).
- Builds **PS75741-7081** and **PS75741-7082**: verified from factory firmware files but not separately tested on physical devices.

For source builds and tests, see the [developer and release guide](../../docs/RELEASING.md#native-platform-builds-and-tests).
