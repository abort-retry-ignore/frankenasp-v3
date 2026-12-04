# Echo Show 8 (1st generation) — Crown

**Experimental FrankenASP V3 integration** for **Echo Show 8 (1st generation)** (`crown`, C7H6N3, factory model AEOCW, MT8163).

## Supported firmware

| Fire OS | Amazon build | `libasp.so` SHA-256 |
| --- | --- | --- |
| **6.5.7.3** (NS6573/7595) | **0013054618500** | `37c9248416873022ad210c50638525edb8f0a77ee942ced30f957bd74b881d18` |

Use the full [Amazon OTA for NS6573/7595](https://ftvdb.com/echo/firmware/com.amazon.crown.android.os/1a4052cd175c41b7d76cb360cbef1ddc-13054618500-fire-os-6-5-7-3-ns6573-7595-2026-07-03/). Its SHA-256 is `fd82b72df84469ad9e2d0621b60cba740dfd20c93a4478fce33cb5920850d4f0`. The universal extractor reads the OTA and prepares the matched system/vendor cache locally. Release assets contain project code and the configuration rule.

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
- ARM32/Bionic QEMU testing uses the matched Amazon runtime and synthetic input, with the real Speaker and ASR pipelines. Hardware checks for software reference, latency under load, mute/reopen and recovery are pending for this package.
- The PR author previously measured AEC and wake word on Crown using the development helper. See [PR #4](https://github.com/dmit2k/frankenasp-v3/pull/4).

## Hardware test

1. Download both archives and `SHA256SUMS` from the [Crown pre-release](https://github.com/dmit2k/frankenasp-v3/releases/tag/crown/v3.6-test1). Run `sha256sum -c SHA256SUMS` and unpack the Linux amd64 extractor. Use TECHO5 v1.6.63 or a later compatible build with Crown software reference.
2. On Linux amd64, download the matched full OTA above. Extract it and transfer the private cache plus the Crown installer. Use the archive's actual filename for `RELEASE` and your device's SSH host for `ECHO_HOST`.

   ```sh
   "$EX" extract --platform crown --ota "$OTA"
   "$EX" verify --platform crown --firmware 13054618500
   "$EX" deploy-all --host "root@$ECHO_HOST" --asp-release "$RELEASE" --firmware 13054618500
   ```

3. Disable External ASP in TECHO5. In a root shell on the Echo, use `update` in place of `install` if an existing managed runtime is present.

   ```sh
   cd /data/techo5-linux/asp-installer-v3
   ./asp-installer status
   ./asp-installer install --firmware 13054618500 --yes
   ./asp-installer check --firmware 13054618500
   ```

4. Enable External ASP and confirm it becomes active after a cold start. Compare wake word and STT in quiet and during the same music playback before and after switching between Built-in and External. Keep playback volume, speech position, wake-word model and STT settings fixed. Include stop/resume and mute/unmute.
5. Keep music playing while loading the dashboard. Record time spent in Built-in and External, XRUN count, and maximum and p95/p99 IPC latency for two- and three-quantum exchanges if available. If you reproduce a fallback, record the reason, how long it stays in Built-in, and whether External returns without intervention.
6. Disable External ASP again and repeat `update --firmware 13054618500 --yes` followed by `check --firmware 13054618500`. A matching update should leave the generation in place. If `status` shows an existing prior generation, exercise `rollback --generation NAME --yes`, confirm the restored generation in `status`, then update to Crown again if continuing the test.
7. Report the package version, TECHO5 version, kernel, selected and active audio modes, four miccal slot IDs, the startup and switching logs, and the short result matrix. Keep factory files, calibration bytes and private audio local.

See [desktop extraction](../../docs/ASP-EXTRACTOR.md) and [installer commands](../../docs/ASP-INSTALL.md) for parameters and rollback details.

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
