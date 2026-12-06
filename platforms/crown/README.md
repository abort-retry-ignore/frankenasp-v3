# Echo Show 8 (1st generation) — Crown

**FrankenASP V3 platform** for **Echo Show 8 (1st generation)** (`crown`, C7H6N3, factory model AEOCW, MT8163).

## Supported firmware

| Fire OS | Amazon build | `libasp.so` SHA-256 |
| --- | --- | --- |
| **6.5.7.3** (NS6573/7595) | **0013054618500** | `37c9248416873022ad210c50638525edb8f0a77ee942ced30f957bd74b881d18` |

Use a local copy of the full Amazon OTA for NS6573/7595. Its SHA-256 is `fd82b72df84469ad9e2d0621b60cba740dfd20c93a4478fce33cb5920850d4f0`. The universal extractor reads the OTA and prepares the matched system/vendor cache locally. Release assets contain project code and the configuration rule.

## How it works

Crown uses the ASP V2 public API of `libasp.so`, without binder, the DSP or IPC:

- `asp_parameterized_init({0, 0, "/vendor/etc/audio-algorithms/asp.cfg"})`.
- A Speaker pipeline (`asp_create_pipeline(3, pcm16, 2, 48000, pcm16, 2, 48000)` and `asp_set_device(2)`), as the Fire OS audio HAL creates for playback. It fills the factory echo-reference buffer.
- An ASR pipeline (`asp_create_pipeline(0, pcm24 packed, 6, 16000, pcm16, 1, 16000)`) fed with TECHO5's native capture: 6 × S24_3LE at 16 kHz, microphones on channels 0–3 and the playback loopback on channels 4–5.
- `asp_set_ext_ref_sync_status(asr, 2)`.

The factory ASR aligns its echo reference by searching for an exact match between the loopback channels and the 48 kHz reference decimated by 3. The helper therefore:

- upsamples channels 4–5 by 3 (linear, with every third sample equal to the original) and feeds them to the Speaker pipeline;
- delays capture sent to ASR by two 8 ms quanta to give the Speaker reference a 16 ms lead;
- uses `Pipelines.Speaker.Passthrough=true` to preserve the waveform required by the factory synchronizer. The universal installer changes this single boolean in its deployment copy. It checks the original and result hashes and preserves the verified factory cache.

The helper sends factory ASR samples unchanged. The launcher retains the original priority requirement (nice −10), which needs sufficient scheduling privileges in the TECHO5 service.

Before loading the factory library, the child checks the hashes of `libasp.so` and the deployed `asp.cfg`. It fails before READY if `asp_set_device()` or `asp_set_ext_ref_sync_status()` returns an error. Every Speaker call must consume and produce 384 frames and every ASR call 128 frames; any other count ends the session with the counts in the diagnostic.

## Validation

- Crown mock tests cover descriptor decoding, packetization, interpolation, timestamps, frame counts, and cleanup under native execution, ASAN and UBSAN. A Linux test exercises the procfs descriptor fallback with an inherited FD above the lowered soft limit.
- ARM32/Bionic QEMU testing uses the matched Amazon runtime and synthetic input, with the real Speaker and ASR pipelines. The integrated test1 release was validated by the contributor on a physical Crown running TECHO5 v1.6.64: installation from a verified backup cache, update/check/rollback, wake word and STT during music, display load, playback stop/resume, mute/unmute and automatic fallback recovery. The test window was about one hour; XRUN counts and IPC latency percentiles were not available. See [the hardware report in PR #4](https://github.com/dmit2k/frankenasp-v3/pull/4).
- Crown support was contributed by [njoythegame](https://github.com/njoythegame), who developed the helper, measured AEC and wake word, and validated the integrated package on hardware. See [PR #4](https://github.com/dmit2k/frankenasp-v3/pull/4).

## Installation

Use the matching Crown release package and the corresponding universal installer/extractor. Follow the [desktop extraction and deployment guide](../../docs/ASP-EXTRACTOR.md) or the [on-device installation guide](../../docs/ASP-INSTALL.md). Use a TECHO5 build with Crown software reference support (v1.6.63 or a later compatible version). The integrated test1 package was hardware-qualified on TECHO5 v1.6.64; the 3.7 release uses the same native helper sources.

## Building

Run from `platforms/crown/`, with output directories outside the source checkout:

```sh
OUT_DIR=/path/to/child-build BIONIC_ROOT=/path/to/factory-runtime ./build_bionic.sh
OUT_DIR=/path/to/launcher-build ./build_launcher.sh
```

`build_bionic.sh` defaults to `arm-linux-gnueabihf-gcc`/`ld` and links against the owner-supplied `libc.so` and `libdl.so`. `BIONIC_ROOT` is the extracted factory runtime with `system/` and `vendor/`.

Use the [universal V4 packager](../../docs/RELEASING.md) with `release-contract.json` and the public resource
`--data assets/factory-config-transform.json=lib/rootfs/factory/factory-config-transform.json:platforms/crown/factory-config-transform.json`
when invoking it from the repository root.

`tools/logshim.c` is an optional QEMU diagnostic shim that prints Android logs to stderr.
