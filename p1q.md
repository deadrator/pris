# BNRL Phase 1 — Design Questions

> Answer these when you have a minute (phone is fine). Each question has a
> **recommended default** — if you don't care, just write "default". Your answers
> gate the DSP + `BinauralPhysicsEngine` implementation.

## How to answer

Edit each **Answer:** line below. Quick format: `default` = use the recommendation.
You can also mix answers, e.g. `48 kHz` + `default` everywhere else.

---

## Q1. Sample rate

- **48 kHz** — better ITD (interaural time delay) resolution; matches all the
  reference tables in `physics.md` (max ITD ≈ 31.7 samples @ 48 kHz). **RECOMMENDED**
- 44.1 kHz — CD standard, slightly coarser time resolution.

**Answer:** ______________________________________________

---

## Q2. Control block size (how often physics is recalculated)

- **256 samples** — matches the `tech.md` miniaudio real-time config; smooth jitter.
  **RECOMMENDED**
- 128 samples — snappier head-jitter response, a bit more CPU.

**Answer:** ______________________________________________

---

## Q3. Test audio input

- **Build the synth tool** — I generate a test tone (`.wav`) so we can run Phase 1
  immediately without waiting for real audio. **RECOMMENDED**
- **You have a real mono `vocals.wav`** — drop it in the project and we'll process it.

**Answer:** ______________________________________________

---

## Q4. Room dimensions (for early reflections)

- **8 × 5 × 3 m** (Width × Height × Depth) — the example used throughout
  `physics.md` and `artist.md`. **RECOMMENDED**
- Anything else? e.g. 6 × 3 × 4.

**Answer:** ______________________________________________

---

## Q5. Number of early reflections

- **4** — good middle ground (goal.md allows 3–5). **RECOMMENDED**
- Exactly 3 (simpler) or 5 (richer but busier).

**Answer:** ______________________________________________

---

## Q6. Head-jitter defaults (micro-motion stage)

Per axis, per `physics.md` §Stage-1:

- **Amplitude A ≈ 3 mm**, **LFO rate f ≈ 1 Hz**, **noise σ ≈ 2 mm** — RECOMMENDED
- Tune if you want more/less motion (bigger amplitude = more "outside-the-head" spread).

**Answer:** ______________________________________________

---

## Q7. Output headroom / loudness

- Normalize final mix to ≈ **−6 dBFS** with soft-clip, per `physics.md` §7.3.
  **RECOMMENDED**
- Louder (−3 dBFS) or quieter (−12 dBFS) if you prefer.

**Answer:** ______________________________________________

---

## Q8. Build flavor

- **MSVC Release via the "Visual Studio 17 2022" CMake generator** — the path we
  already proved works on this machine (`./scripts/build.bat`). **RECOMMENDED**
- Also add a `-G Ninja` fast-iteration option for quicker rebuilds during dev.

**Answer:** ______________________________________________

---

## Notes

- If a question feels too technical, pick the **RECOMMENDED** default — every one
  was chosen to match `physics.md` / `goal.md` and nothing is hard to change later.
- All answers are config values, not architecture — we can flip any of them after
  Phase 1 runs.
