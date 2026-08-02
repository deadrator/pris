# BNRL Technical Module Map (C++)

The complete module breakdown for the BNRL binaural audio codec. Every module,
its files, and its responsibility — mapped to the phases in `goal.md` and the
math in `physics.md`. Dependencies are verified against the real library APIs.

---

## 1. Build System & Targets

**Build tool:** CMake (≥ 3.16) + a C++17 compiler (GCC/Clang native, Emscripten for WASM).

| Target | Type | Contains | Phase |
|---|---|---|---|
| `bnrl_core` | static library | Layers 0–2 (math, DSP, physics engine) | 1 |
| `bnrl_codec` | static library | Layers 3–4 (file I/O, container mux/demux) | 2 |
| `bnrl_tool` | CLI executable | `main.cpp` — load vocals.wav → render → `test_output.wav`; later the mux CLI | 1, 2 |
| `bnrl_player` | CLI executable | Layer 5 (real-time playback via miniaudio) | 3 |
| `bnrl_vst3` | shared library (.vst3) | Layer 6 (studio plugin) | 4 |
| `bnrl_tests` | test executable | Layer 7 (self-tests) | all |

Suggested directory layout:

```
src/
  math/       dsp/        physics/    io/
  container/  demux/      device/     player/
  vst3/       bridge/     tools/      tests/
third_party/  (vendored headers: miniaudio.h, dr_wav.h)
```

---

## 2. Dependency Strategy

| Library | Type | Used by | Notes |
|---|---|---|---|
| `miniaudio.h` | header-only, vendored | `device/` | real-time soundcard I/O |
| `dr_wav.h` | header-only, vendored | `io/`, `container/` | WAV read/write **and custom `bnrl` chunk I/O** |
| `libFLAC` | external system lib | `io/`, `container/` | FLAC encode/decode + `APPLICATION` block |
| VST3 SDK | external (Steinberg) | `vst3/` | Phase 4 only; keep isolated so core never links it |
| `libc++` STL | built-in | everywhere | use only WASM-safe parts (see §6) |

**Rule:** no GUI frameworks, no heavy math libs. Vector math and DSP primitives
are hand-rolled — they're small, WASM-clean, and dependency-free.

**Playback target rule:** output is ALWAYS 2-channel stereo for a single headphone
listener — never multi-channel. `device/` hard-codes `channels = 2` (see §5), and
all engine stages assume headphone playback.

---

## 3. Module Catalog

### Layer 0 — Foundations

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| Vector math | `math/vec3.hpp` | `Vec3` type: add/sub/scale/dot/cross, length, normalize, `atan2`-based azimuth/elevation | 1 |
| Audio buffers | `math/audio_buffer.hpp` | `MonoBuffer`, `StereoFrame`, deinterleaved float32 buffers, copy/mix helpers | 1 |
| RNG + LFO | `dsp/rng.hpp` | xorshift PRNG, Box–Muller Gaussian `N(0,σ)`, sine LFO — feeds micro-motion | 1 |
| Logging | `util/log.hpp` | Leveled logging to stdout/file, assert-style debug helpers | 1 |

### Layer 1 — DSP Primitives

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| One-pole filter | `dsp/one_pole.hpp` | lowpass + low/high-shelf variants, `setCutoff(fs)` — head-shadow filter | 1 |
| Biquad | `dsp/biquad.hpp` | RBJ low-shelf (near-field bass boost, −3 dB point at `c/2πr`), stable coeff recompute | 1 |
| Fractional delay | `dsp/fractional_delay.hpp` | ring buffer + 4-pt cubic interpolation; `writeSample`, `readSample(delayFrames)`; sized from `ITD_max + 80 ms` | 1 |
| Param smoother | `dsp/param_smoother.hpp` | one-pole slew (τ ≈ 10–20 ms) for control-rate → audio-rate params (anti-zipper) | 1 |

### Layer 2 — Physics Engine (Phase 1)

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| Audio object | `physics/audio_object.hpp` | source struct: `position (x,y,z)`, `velocity`, `gain`, stem id | 1 |
| Micro-motion | `physics/micro_motion.hpp` | jitter: `A·sin(2π f_lfo t) + N(0,σ)` per axis; outputs jittered position | 1 |
| Near-field | `physics/near_field.hpp` | `1/r` divergence gain; near-ear bass shelf if `r < 1 m`; far-ear shadow lowpass `f_cut = 2.5 kHz·|cos θ|` | 1 |
| ITD | `physics/itd.hpp` | Woodworth formula both hemispheres → fractional sample delays | 1 |
| Image-source | `physics/image_source.hpp` | room model `(W,H,D)` + absorption `α` per wall; generates 3–5 taps (delay + gain) within 80 ms | 1 |
| **Engine** | `physics/binaural_engine.hpp/.cpp` | `BinauralPhysicsEngine`: runs the 5-stage pipeline per control block, owns all stage instances, renders `StereoFrame` | 1 |
| Config | `physics/render_config.hpp` | `RenderConfig` struct: sample rate, block size, tunable defaults from `physics.md` §3/§8 | 1 |

### Layer 3 — File I/O (Phases 1–2)

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| WAV I/O | `io/wav_io.hpp/.cpp` | `dr_wav.h` wrapper: `loadMonoF32(path)`, `saveStereoF32(path, frames, fs)` | 1 |
| FLAC I/O | `io/flac_io.hpp/.cpp` | `libFLAC` wrapper: encode/decode float32 PCM; attach/read `APPLICATION` block | 2 |

### Layer 4 — Container Injection ("Trojan Horse", Phase 2)

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| BNRL struct | `container/bnrl_struct.hpp` | `BnrlHeader`: magic `"BNRL"`, version, count of stems, XYZ coords + room size per object | 2 |
| Serializer | `container/bnrl_serializer.hpp/.cpp` | struct ↔ bytes, endian-safe, versioned; used by both muxer and demuxer | 2 |
| WAV muxer | `container/wav_muxer.hpp/.cpp` | mux 4 stems + header into one WAV; inject `bnrl` chunk via `drwav` chunk callbacks (see §5) | 2 |
| FLAC muxer | `container/flac_muxer.hpp/.cpp` | same payload as an `APPLICATION` metadata block (`FLAC__metadata_object_application_new`) | 2 |
| Mux CLI | `container/mux_main.cpp` | tool: `bnrl_tool mux in1.wav in2.wav … --out scene.bnrl --xyz …` | 2 |

### Layer 5 — Demuxer & Real-Time Playback (Phase 3)

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| Demuxer | `demux/demuxer.hpp/.cpp` | open WAV/FLAC, detect `bnrl` payload, strip it, expose stems + metadata as `AudioObject`s | 3 |
| Device | `device/audio_device.hpp/.cpp` | `miniaudio.h` wrapper: `ma_device_config_init` (f32, 2ch), `ma_device_init`, `data_callback` fills `pOutput` | 3 |
| Player | `player/player.hpp/.cpp` | transport (play/stop/loop), decode-ahead buffer, per-block engine render → device callback | 3 |
| Player CLI | `player/player_main.cpp` | `bnrl_player scene.bnrl` — stream stems through engine to soundcard | 3 |

### Layer 6 — Studio Integration (Phase 4)

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| VST3 entry | `vst3/plugin_entry.cpp` | `GetPluginFactory` / `InitDll` — the VST3 SDK factory entry points | 4 |
| Audio processor | `vst3/pan_processor.cpp` | `IPlugProcessor`-style class: per-parameter XYZ, passes automation to bridge | 4 |
| Edit controller | `vst3/pan_controller.cpp` | GUI/parameter model, `IPlugView` (basic) | 4 |
| Bridge | `bridge/bnrl_bridge.hpp/.cpp` | host↔muxer transport for XYZ automation (loopback UDP or shared memory; isolated behind an interface) | 4 |

### Layer 7 — Tools & Tests

| Module | Files | Responsibility | Phase |
|---|---|---|---|
| Synth tool | `tools/synth_wav.cpp` | generate a synthetic mono `vocals.wav` (sine + noise) so the pipeline has input | 1 |
| ITD test | `tests/test_itd.cpp` | render a click at θ = 0/30/60/90/180°, assert measured delay vs `physics.md` §5 table | 1 |
| Reflection test | `tests/test_reflections.cpp` | known room dims → assert tap delays/gains match image-source math | 1 |
| Mux roundtrip test | `tests/test_mux_roundtrip.cpp` | mux 4 stems → demux → assert PCM + metadata identity, and that a standard player ignores the chunk | 2 |

---

## 4. Dependency Graph

```
bnrl_tool ─┬─ container/ (bnrl_struct, serializer, wav/flac muxer)
           ├─ io/        (wav_io, flac_io)
           └─ bnrl_core ── physics/ (engine → micro_motion, near_field, itd, image_source)
                          ├── dsp/  (one_pole, biquad, fractional_delay, param_smoother, rng)
                          └── math/ (vec3, audio_buffer)

bnrl_player ── device/ (miniaudio) ── demux/ ── io/ ── bnrl_core
bnrl_vst3    ── vst3/ ── bridge/            (never links bnrl_core directly)
bnrl_tests   ── tests/ ── bnrl_core ── container/ ── io/
```

Rule: `physics/` and below must never depend on `device/`, `vst3/`, or `bridge/`
— keeps the engine testable and WASM-portable.

## 5. Key External APIs (verified)

**miniaudio (device/):**
```c
ma_device_config config = ma_device_config_init(ma_device_type_playback);
config.playback.format = ma_format_f32;  config.playback.channels = 2;
config.sampleRate = 48000;  config.dataCallback = data_callback;
config.periodSizeInFrames = 256;            // control block
ma_device device; ma_device_init(NULL, &config, &device); ma_device_start(&device);
// callback: void data_callback(ma_device* d, void* pOutput, const void* pInput, ma_uint32 frameCount);
```
Streaming playback is native — the callback is driven by the audio thread.

**dr_wav (io/, container/):**
- Read all: `drwav_open_file_and_read_pcm_frames_f32(path, &ch, &fs, &frames, NULL)` → `float*`.
- Write: `drwav_init_file_write(&wav, path, &format, NULL, NULL, NULL)` + `drwav_write_pcm_frames_f32`.
- **Custom `bnrl` chunk:** supported via the low-level read/write callbacks
  (`drwav_pfn_chunk` on read to intercept unknown chunks; raw RIFF writing on
  write). This is how we inject/strip the payload while keeping files standard-playable.

**libFLAC (io/, container/):**
- Metadata: `FLAC__metadata_object_application_new()` → set `.data.application.id` (4 bytes, e.g. `"BNRL"`) + payload → `FLAC__stream_encoder_set_metadata(encoder, metadata)`.
- Read-back: `FLAC__stream_decoder_init_file(..., metadata_callback, ...)` → check `metadata->type == FLAC__METADATA_TYPE_APPLICATION`.

## 6. WASM Portability Notes

- Keep the audio callback **lock-free, allocation-free, no iostream/threads** — engine must be pure math on float buffers.
- Avoid `std::filesystem`, `std::thread`, exceptions in hot paths; use `-fexceptions=off` friendly code.
- Vendored headers compile clean under Emscripten (both miniaudio and dr_wav are used in browser builds today).
- `libFLAC` has an Emscripten port; `vst3/` and `bridge/` are desktop-only and excluded from the WASM target.

## 7. Module → goal.md Checklist

| goal.md checkbox | Module(s) |
|---|---|
| Define `BinauralPhysicsEngine` class | `physics/binaural_engine.*` |
| Implement 4-step DSP pipeline math | `physics/{micro_motion,near_field,itd,image_source}.*` + `dsp/*` |
| `main.cpp` loads mono `vocals.wav` | `main.cpp` + `io/wav_io.*` |
| Output `test_output.wav` | `io/wav_io.*` |
| Design `BNRL` struct | `container/bnrl_struct.hpp` |
| Mux 4 stems + struct into one file | `container/{wav_muxer,flac_muxer}.*` |
| Inject into `bnrl` chunk / FLAC `APPLICATION` | `container/*` + §5 APIs |
| Backward compatibility | mux roundtrip test (`tests/test_mux_roundtrip.cpp`) |
| Integrate miniaudio | `device/audio_device.*` |
| Demuxer: strip BNRL, isolate stems | `demux/demuxer.*` |
| Stream through engine real-time | `player/player.*` |
| Route to soundcard | `device/audio_device.*` |
| VST3 panning plugin | `vst3/*` |
| Stream XYZ automation to muxer | `bridge/bnrl_bridge.*` |
