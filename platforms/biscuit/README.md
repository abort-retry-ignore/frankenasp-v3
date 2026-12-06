# Echo Dot (2nd generation) — Biscuit

**Experimental FrankenASP V3 platform** for the **Echo Dot (2nd generation)** (`biscuit`, model RS03QR, MT8163) running TECHO5 Dot. Derived from the Crown platform: same helper structure, launcher and release packaging, with the Dot's nine-channel capture.

Offline only so far: everything below was run on a PC (qemu-arm, the factory libraries from the owner's OTA, the unit's own microphone calibration). **Not yet run on a Dot under TECHO5.**

## Supported firmware

| Fire OS | Amazon build | `libasp.so` SHA-256 |
| --- | --- | --- |
| **6.5.7.4.1** (NS65741/8146) | **0013222531716** | `2c31941370319730f97f808b220f94e91184c014e59abd409f1e7c8a2677f090` |

The full OTA is `update-kindle-biscuit_puffin-NS65741_user_8146_0013222531716.bin` (MD5 `8ca06ee4ef2806c974d2944b7fadd543`). `asp-extractor extract` reads it as is (85 files).

## How it works

TECHO5 Dot captures one interleaved stream: 9 × S24_3LE at 16 kHz, microphones on channels 0–6 and the hardware playback loopback (left, right) on channels 7–8. Its External ASP descriptor is 116 bytes (one buffer, 320 frames, stride 27; checked against TECHO5 v1.6.64's encoder).

The helper drives the factory library as Crown's does:

- `asp_parameterized_init({0, 0, "/vendor/etc/audio-algorithms/asp.cfg"})`.
- A Speaker pipeline (`asp_create_pipeline(3, pcm16, 2, 48000, pcm16, 2, 48000)`, `asp_set_device(2)`), fed with the loopback channels upsampled by 3. It fills the factory echo-reference buffer.
- An ASR pipeline (`asp_create_pipeline(0, pcm24 packed, 9, 16000, pcm16, 1, 16000)`) fed with the whole capture, delayed by two 8 ms quanta so the reference leads.
- `asp_set_ext_ref_sync_status(asr, 2)`.
- `Pipelines.Speaker.Passthrough=true` in the deployed `asp.cfg` (`factory-config-transform.json`), as on Crown. Biscuit's `asp.cfg` says `"ERB settings": {"Matching type": "none"}`, but the factory echo canceller still needs the passthrough: without it the reference has no effect (below).

Two differences from Crown:

- **Binder.** Biscuit's `libasp.so` pulls in `libshm.so` (through `liblipc` / `libace_osal`), whose constructor calls `ProcessState::self()`. Bionic's libbinder terminates the process when it cannot open the driver, and the launcher's private `/dev` has none. (TECHO5 Dot's kernel does have `/dev/binder`, but nothing serves it.) `src/nobinder.c` is preloaded into the child (`LD_PRELOAD=/factory/nobinder.so`, set by the launcher). It hands the library `/dev/zero` for the binder nodes, answers `BINDER_VERSION` with 7 and refuses every transaction, using raw system calls. Without it the child aborts under qemu at load.
- **Seven calibration nodes.** The Dot's device tree has `idme/miccal.0` … `.6` (the same values as `/proc/idme/miccal.N`), so the installer's discovery finds seven, and the launcher requires all seven.

The ASR path itself uses four of the seven microphones (`AFE.cfg` "ASR MicChannelMapper": channels 1, 2, 4, 5).

The helper sends factory ASR samples unchanged, low-bit metadata included. Before loading the factory library, the child checks the hashes of `libasp.so` and of the deployed (transformed) `asp.cfg`; with the original `asp.cfg` it fails before READY.

## Validation (offline, 2026-12-06)

- Host tests (`make test`, `make sanitize`): packetization, capture delay, reference interpolation, geometry, setup and frame-count faults, cleanup. All pass under ASAN and UBSAN.
- The bionic child, the shim and the static launcher build with `arm-linux-gnueabihf-gcc` 15.2 against the OTA's own `libc.so`/`libdl.so`.
- Under qemu-arm, with the factory files from the 8146 OTA and the unit's calibration:
  - **Without a playback reference** (`BISCUIT_ASP_NO_SPEAKER_REF=1`), the child's output equals a plain harness that calls `asp_process` directly. The top 15 bits of every sample match on real TECHO5 Dot raw dumps; the low bit carries Amazon's metadata, which includes a clock. The latency is the runtime's 64-sample start.
  - **Own playback.** On synthetic scenes of the Dot playing music while people say "Alexa" over it, the factory echo canceller works only with the Speaker passthrough. On a real TECHO5 Dot dump with a short chime from the Dot itself, the reference without passthrough left the echo where it was with no reference at all (echo share −10.0 dB). With passthrough the echo share was −14.5 dB, against −13.0 dB for TECHO5's own built-in canceller.

### Wake words (Pryon, en-US ALEXA, at real time on the output)

**Game audio from a TV** (a real multichannel recording on the Dot; "Alexa"s said in the same room, cut from the
Dot's own recordings and mixed in at five levels, sample exact; 46 a level), words Pryon accepted:

| Level | TECHO5 Built-in | Factory ASR, restarted every 60 s | Factory ASR, one stream |
| --- | --- | --- | --- |
| +3 dB | 34 | 32 | 37 |
| 0 dB | 24 | 27 | 31 |
| −3 dB | 17 | 19 | 25 |
| −6 dB | 11 | 17 | 21 |
| −9 dB | 7 | 13 | 15 |
| all 230 | 93 | 108 | **129** |

**The Dot's own loud music** (synthetic: generated music through the Dot's measured speaker-to-microphone path, a
modelled speaker distortion, synthetic voices at 1–4 m in a simulated room; 23 a scene), words Pryon accepted:

| Music on the loopback, speaker | TECHO5 Built-in (its echo canceller on) | Factory, Speaker reference + passthrough |
| --- | --- | --- |
| −22 dBFS, mild distortion | 12 | 11 |
| −16 dBFS, mild | 1 | 7 |
| −22 dBFS, harsh | 3 | 8 |
| −16 dBFS, harsh | 0 | 7 |
| all 92 | 16 | **33** |

No false accepts in any of these. A faster screen of the same scenes (more variants, the reference without
passthrough) agreed: the reference without passthrough did no better than no reference at all.

**Replay the factory ASP over the whole stream.** Restarting it for every 60 s chunk of a recording (as a simple
offline harness does) cost it many words on the Dot 2, because its adaptation starts over each time; on Cronos it made
no difference. The "one stream" column is how it runs on a device.

**Metadata.** Pryon's decisions do not depend on the low-bit metadata: with the low bit of the factory output cleared,
or randomised, Pryon kept every accept (96 on Cronos and Dot 2 audio) at the same moment; scores moved by about one bit
of quiet audio.

Still to do on hardware: installation with the universal installer, activation and fallback, CPU load (the Speaker pipeline roughly doubles the work under qemu), wake words and STT during playback, mute/unmute.

## Building

As Crown. Run from `platforms/biscuit/`, with output directories outside the source checkout:

```sh
OUT_DIR=/path/to/child-build BIONIC_ROOT=/path/to/factory-runtime ./build_bionic.sh   # asp1-child, nobinder.so
OUT_DIR=/path/to/launcher-build ./build_launcher.sh
```

`BIONIC_ROOT` is the extracted factory runtime with `system/` and `vendor/`. The packager must declare `nobinder.so` as a data asset installed to `lib/rootfs/factory/nobinder.so`, next to `factory-config-transform.json`.

The Echo (2nd generation) `radar` has the same converters, seven microphones and two loopback channels (TECHO5's `device_dot.go`), so this helper may serve it with radar's own factory files and hashes. Untested.
