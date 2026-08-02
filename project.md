# Project: Next-Gen Binaural Audio Codec (BNRL)

> **One-page overview.** This file is the entry point that ties together the whole
> project: the mission (`goal.md`), the math (`physics.md`), the code plan
> (`tech.md`), and the artist workflow (`artist.md`). Read them in that order.

## What We're Building

A **free, physics-based, object-oriented 3D audio rendering engine** in pure C++
that makes any song play as true binaural audio on **standard 2-channel
headphones**. Unlike Dolby Atmos — which places audio in a sterile void and
requires proprietary hardware decoders — BNRL computes **real-time acoustic
physics** (head jitter, near-field effects, ITD, early reflections) and embeds
spatial metadata inside **standard, universally playable containers** (FLAC/WAV).

**The core promise:** the file plays everywhere as normal stereo, and on
headphones with a BNRL-capable player it renders as physics-accurate 3D sound.

## The Golden Rule (Playback Target)

BNRL renders for **ONE listener on standard 2-channel (stereo) headphones**.
Every binaural cue (ITD, ILD/head-shadowing, near-field bass boost, room
reflections) is computed for headphone playback — **no multi-channel speaker
arrays, no crosstalk handling**. Output is always stereo; engine input is mono
audio objects at 3D coordinates.

## The Physics Pipeline (strict order — the engine)

1. **Stochastic Micro-Motion** — LFO + Gaussian noise injected into X/Y/Z to
   simulate head jitter and kill the "inside-the-head" localization error.
2. **Near-Field Spectral Decay** — Euclidean distance; if < 1 m: spherical
   divergence (bass boost on near ear) + head shadowing (treble cut on far ear).
3. **Interaural Time Difference (ITD)** — Woodworth's formula → fractional-sample
   delays per ear from the jittered azimuth.
4. **Early Reflections** — Image-Source method, 3–5 room bounces (delay +
   attenuation) from virtual room dimensions.
5. **Convolution/Routing** — apply delays + EQ to raw PCM, render stereo frame.

**Key numbers** (full reference in `physics.md`): speed of sound 343 m/s, head
radius 8.75 cm, max ITD ≈ 0.66 ms (≈31.7 samples @48 kHz), near-field boost
+6 dB/oct below `c/(2πr)`, head-shadow lowpass cutoff ≈ 2.5 kHz·|cos θ|,
early reflections within 80 ms.

## Tech Stack & Workflow

- **Language:** C++17 (spec says "C+"; classes/STL imply C++). Lightweight, no GUI frameworks.
- **Dependencies:** `miniaudio.h` (real-time device I/O), `dr_wav.h` (WAV parse/write + custom `bnrl` chunk), `libFLAC` (FLAC + `APPLICATION` blocks), VST3 SDK (Phase 4 only).
- **Dev method:** Vibecoding via Freebuff (DeepSeek / MiMo).
- **Targets:** Native Linux/desktop first; eventual WebAssembly (WASM) browser deployment.
- **Build:** CMake ≥ 3.16, C++17. Targets: `bnrl_core` (lib), `bnrl_codec` (lib), `bnrl_tool` (CLI), `bnrl_player`, `bnrl_vst3`, `bnrl_tests`. Full map in `tech.md`.

## Where We Are (Roadmap)

- **Phase 1 — DSP Prototype (current focus):** `BinauralPhysicsEngine` class,
  5-stage pipeline math, `main.cpp` loads mono `vocals.wav`, renders at a static
  XYZ, writes `test_output.wav`.
- **Phase 2 — Container Injection ("Trojan Horse"):** `BNRL` struct (XYZ + room
  size), mux 4 stems into one file, inject into a WAV `bnrl` chunk or FLAC
  `APPLICATION` block, keep files backward-compatible.
- **Phase 3 — Real-Time Playback:** miniaudio integration, demuxer strips BNRL
  and isolates stems, stream through the engine live to the soundcard.
- **Phase 4 — Studio Integration:** VST3 panning plugin for DAWs; stream XYZ
  automation to the standalone muxer.

**Status:** documentation complete (this file + `goal.md`, `physics.md`,
`tech.md`, `artist.md`); no source code written yet — Phase 1 is next.

## The Artist Workflow (from `artist.md`)

```
1. Get the plugin (VST3) → 2. Place sounds in 3D (X/Y/Z + room) → 3. Export 4 mono stems
→ 4. ONE command embeds the 3D data into the FLAC/WAV → 5. Listen on headphones; share anywhere
```

The muxer step — how codec data gets into the file:

```bash
bnrl_tool mux vocals.wav drums.wav bass.wav lead.wav \
  --out "my_song.flac" \
  --xyz 0 0.1 1.0 --xyz -1.5 0 0.8 --xyz 1.5 0 0.8 --xyz 0 0.4 2.5 \
  --room 8 5 3
```

- **WAV** → hidden custom `bnrl` RIFF chunk; **FLAC** → `APPLICATION` metadata block.
- Standard players ignore the hidden data and play plain stereo (backward compatibility).

## Key Conventions & Gotchas

- Keep everything dependency-light and header-only where possible; the WASM target constrains linking.
- Audio callback must be **lock-free and allocation-free** — pure math on float buffers.
- `physics/` and below must never depend on `device/`, `vst3/`, or `bridge/` (testability + WASM port).
- Control-rate physics (recompute per block, smooth params, τ ≈ 10–20 ms).
- Fractional delay needs interpolation (4-pt cubic recommended) — never integer rounding.
- Headroom: near-field +6 dB/oct boost can clip bass; gain-stage before the shelf.
- No git history yet; `goal.md` checkboxes track phase progress.

## Document Map

| File | Purpose |
|---|---|
| `goal.md` | Mission, DSP pipeline spec, tech stack, Phase 1–4 roadmap (source of truth for scope) |
| `physics.md` | Full acoustics reference: coordinates, constants, all 5 stages with exact formulas, implementation notes |
| `tech.md` | C++ module map: build targets, layered module catalog, dependency graph, verified external APIs, WASM notes |
| `artist.md` | Artist-facing guide: plugin install, DAW usage, stem export, mux commands |
| `project.md` | This overview — the entry point |
| `knowledge.md` | Dev-side working knowledge: repo layout, conventions, gotchas |
