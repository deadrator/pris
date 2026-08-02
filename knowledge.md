# Project Knowledge: Next-Gen Binaural Audio Codec (BNRL)

## What This Is
A greenfield project: a free, physics-based, object-oriented 3D audio rendering engine ("binaural codec") in pure C++.
It computes real-time acoustic physics (head jitter, near-field effects, ITD, early reflections) and embeds
spatial metadata (`BNRL` struct) inside standard WAV/FLAC containers so files stay universally playable.
Full spec and phased roadmap live in **`goal.md`** (the source of truth for project scope).

## Repo Layout (currently minimal — code not yet written)
- `project.md` — **entry point**: one-page overview synthesizing mission, physics, code plan, and artist workflow, with pointers to every doc.
- `goal.md` — mission, DSP pipeline spec, tech stack, Phase 1–4 roadmap with checkboxes.
- `physics.md` — full acoustics reference: coordinate conventions, constants, all 5 DSP stages with exact formulas (Woodworth ITD, near-field, head shadow, image-source reflections), implementation notes.
- `tech.md` — C++ module map: build targets (CMake), layered module catalog (math/dsp/physics/io/container/demux/device/player/vst3/bridge/tests), dependency graph, verified external APIs (miniaudio, dr_wav custom chunks, libFLAC APPLICATION), WASM portability notes.
- `artist.md` — artist-facing guide: install the VST3, place sounds in 3D (Ableton/FL Studio), export 4 mono stems, and the exact `bnrl_tool mux` command to embed codec data into FLAC (APPLICATION block) / WAV (`bnrl` chunk).
- `p1q.md` — Phase 1 design questionnaire (8 questions with recommended defaults); answers gate the DSP + engine implementation.
- `knowledge.md` — this file.
- `.freebuff/` — Freebuff workspace state (SQLite); ignore, never edit.
- No source tree, build system, or package manifest exists yet. Phase 1 (DSP prototype) is the current focus.

## Planned Tech Stack (from goal.md)
- **Language:** C++ (spec says "C+"; classes/STL imply C++17). Lightweight, no GUI frameworks.
- **Dependencies (header-only / vendored):** `miniaudio.h` (real-time device I/O), `dr_wav.h` (WAV parse/write), `libFLAC` (FLAC).
- **Dev method:** Vibecoding via Freebuff (DeepSeek / MiMo).
- **Targets:** Native Linux/desktop first; eventual WebAssembly (WASM) browser deployment.

## DSP Pipeline (strict order — the "physics engine")
1. **Stochastic Micro-Motion** — LFO + Gaussian noise injected into X/Y/Z (head jitter, kills inside-the-head error).
2. **Near-Field Spectral Decay** — Euclidean distance; if < 1 m: spherical divergence (bass boost near ear) + head shadowing (treble cut far ear).
3. **Interaural Time Difference (ITD)** — Woodworth's formula → fractional-sample delays per ear from jittered azimuth.
4. **Early Reflections** — Image-Source ray-tracing, 3–5 room bounces (delay + attenuation) from virtual room dims.
5. **Convolution/Routing** — apply delays + EQ to PCM, render stereo frame.

## Commands
- **Build:** none yet — no Makefile/CMake/package.json exists. First code step should establish one (g++/CMake + vendored headers).
- **Test / lint:** none configured yet.
- **Run:** Phase 1 target: `main.cpp` loads mono `vocals.wav` → process at static X/Y/Z → write `test_output.wav`.

## Conventions & Gotchas
- Keep everything dependency-light and header-only where possible; the WASM target constrains what can be linked.
- Phase 2 requires **backward compatibility**: the `bnrl` WAV chunk / FLAC `APPLICATION` block must be ignored gracefully by standard players.
- **Playback target rule:** BNRL renders binaural audio for ONE listener on standard 2-channel (stereo) headphones. All spatial cues (ITD, ILD/head-shadow, near-field, reflections) assume headphone playback — no multi-channel/speaker-array rendering, no crosstalk. Stereo is the render target; engine input is mono audio objects at 3D coordinates.
- No git history yet; `goal.md` checkboxes track phase progress.
