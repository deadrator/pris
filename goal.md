# Project: Next-Gen Binaural Audio Codec (BNRL)

## The Mission
Build a free, physics-based, object-oriented 3D audio rendering engine in pure C+.
Unlike Dolby Atmos, which places audio in a sterile void and requires proprietary hardware decoders, this codec will calculate real-time acoustic physics and embed spatial metadata inside standard, universally playable container formats (FLAC/WAV).

**Rendering rule:** BNRL targets a single listener wearing standard 2-channel (stereo) headphones. Every binaural cue (ITD, ILD/head-shadowing, near-field bass boost, room reflections) is computed for headphone playback — no multi-channel speaker arrays, no crosstalk handling.

## Core DSP Architecture (The Physics Engine)
The engine must process audio objects in this strict sequence:
1. **Stochastic Micro-Motion:** Inject LFO and Gaussian noise into X/Y/Z coordinates to simulate head jitter and destroy the "inside-the-head" localization error.
2. **Near-Field Spectral Decay:** Calculate Euclidean distance. If < 1m, apply spherical divergence (bass boost on near ear) and head-shadowing (treble cut on far ear).
3. **Interaural Time Difference (ITD):** Use Woodworth's formula to calculate exact fractional sample delays for left/right ears based on the jittered azimuth.
4. **Early Reflections (Ray-Tracing):** Use the Image-Source method to calculate 3-5 precise room bounces (delay and attenuation) based on virtual room dimensions.
5. **Convolution/Routing:** Apply the delays and EQ shifts to the raw PCM buffer and output a rendered stereo frame.

## The Tech Stack & Workflow
* **Core Language:** C+ (Lightweight, fast, no heavy external GUI frameworks).
* **Audio I/O Library:** `miniaudio.h` (for hardware routing) and `dr_wav.h` / `libFLAC` (for file parsing).
* **Development Method:** Vibecoding via Freebuff (DeepSeek / MiMo).
* **Target Platforms:** Native Linux/Desktop executables, eventually compiling to WebAssembly (WASM) for universal browser deployment.

## Phase 1: The DSP Prototype (Current Focus)
- [ ] Define the `BinauralPhysicsEngine` class.
- [ ] Implement the 4-step DSP pipeline math.
- [ ] Write a `main.cpp` that loads a mono `vocals.wav` file.
- [ ] Process the file through the engine at a static X, Y, Z coordinate.
- [ ] Output a `test_output.wav` file and verify the 3D physics sound accurate.

## Phase 2: Container Injection (The Trojan Horse)
- [ ] Design the `BNRL` C+ struct to hold XYZ coordinates and Room Size data.
- [ ] Write a script to multiplex (mux) 4 isolated audio stems and the `BNRL` struct into a single file.
- [ ] Inject the data into a custom WAV chunk (`bnrl`) or FLAC `APPLICATION` block.
- [ ] Ensure the resulting file still plays normally in standard media players (backward compatibility).

## Phase 3: Real-Time Playback
- [ ] Integrate `miniaudio.h`.
- [ ] Build the Demuxer: Read the FLAC/WAV, strip the `BNRL` data, and isolate the stems.
- [ ] Stream the stems through the `BinauralPhysicsEngine` in real-time.
- [ ] Route the live stereo output directly to the system soundcard.

## Phase 4: Studio Integration
- [ ] Develop a basic VST3 panning plugin for DAWs (Ableton/FL Studio).
- [ ] Stream XYZ automation data from the VST3 plugin to the standalone BNRL muxer.
