# Echo Spot (1st generation) — Rook

FrankenASP V3 implementation for **Echo Spot (1st generation)** (`rook`).

## Supported firmware

| Fire OS | Amazon build |
| --- | --- |
| **5.5.6.9** | **690918120** |

Only this factory firmware version is supported. Other versions have not been verified.

## Installation

Use the Rook package from [GitHub Releases](https://github.com/dmit2k/frankenasp-v3/releases/latest) and a compatible TECHO5 build with External ASP V3 support.

Follow the [desktop extraction and deployment guide](../../docs/ASP-EXTRACTOR.md) (recommended) or the [on-device installation guide](../../docs/ASP-INSTALL.md). Supply compatible factory files from an owner-provided full OTA, supported backup or verified extraction cache. Factory firmware is not distributed with FrankenASP.

## Audio processing

The helper processes the native microphone and playback-reference streams through the original factory ASP and returns mono PCM to TECHO5. Rook uses the device's original microphone calibration and a bundled factory runtime.

## Testing status

- Host tests, ASAN and UBSAN: **passed**.
- Factory-runtime validation: **passed**.
- Physical Echo Spot: startup and live audio processing **verified**.
- Controlled acoustic evaluation: **pending**. Full equivalence to the original factory processing has not been established.

For source builds and tests, see the [developer and release guide](../../docs/RELEASING.md#native-platform-builds-and-tests).
