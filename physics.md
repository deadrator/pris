# BNRL Physics Reference

The complete acoustic physics model for the BinauralPhysicsEngine.
Every formula here is grounded in standard binaural/room-acoustics literature
(Woodworth 1938; Rayleigh sphere scattering; Brungart & Rabinowitz 1999;
Allen & Berkley 1979 image-source method) and is what Phase 1 implements.

---

## 1. Coordinate System & Conventions

- Listener (head center) at origin `(0, 0, 0)`, facing **+Z** (front).
- **+X** = right, **+Y** = up, **+Z** = front. Units: meters.
- Source position: `S = (x, y, z)`.

Conversions from cartesian to spherical (relative to listener):

```
r       = sqrt(x^2 + y^2 + z^2)            // Euclidean distance (m)
theta   = atan2(x, z)                       // azimuth: 0 = front, +90° = right, ±180° = back
phi     = atan2(y, sqrt(x^2 + z^2))         // elevation: +90° = above, −90° = below
```

- Positive azimuth → source is to the **right** → **left ear is delayed** (right ear hears it first).
- `theta` for the formulas below is normalized to `[0, π]` via `|theta|`, then re-applied with sign.

> **Rendering target rule:** This engine renders for ONE listener on standard 2-channel (stereo)
> headphones. Every cue below (ITD, ILD/head shadow, near-field boost, reflections) assumes
> headphone playback — no speaker arrays, no crosstalk cancellation.

## 2. Constants

| Constant | Symbol | Value | Notes |
|---|---|---|---|
| Speed of sound (20 °C) | `c` | 343 m/s | use 340–346 range |
| Head radius | `a` | 0.0875 m (8.75 cm) | anatomical average; 8–9 cm across people |
| Head circumference | — | 2πa ≈ 0.55 m | diffraction threshold wavelength |
| Max ITD | `ITD_max` | ≈ 0.63–0.69 ms | at θ = ±90°; 0.66 ms nominal |
| Sample rate | `fs` | 44100 / 48000 Hz | ITD→samples: `n = ITD * fs` |
| Room reflection threshold | — | 50–80 ms | early reflections only below this |

---

## 3. Stage 1 — Stochastic Micro-Motion (Head Jitter)

**Why:** Perfectly static binaural rendering leaves cues on the "cone of confusion"
(points with identical ITD/ILD → front/back & elevation ambiguity → the sound
locks *inside the head*). Humans constantly micro-move (±1°–5°), and the dynamic
cue drift this creates is what the auditory system uses to externalize sound.
We synthesize that drift.

**Model:** perturb the effective source position per control block:

```
x_j = x + jitter_x(t)      y_j = y + jitter_y(t)      z_j = z + jitter_z(t)
```

- **LFO term** (slow sway, prevents static bias):
  `lfo(t) = A * sin(2π * f_lfo * t)`
- **Gaussian term** (non-periodic randomness):
  `n(t) ~ N(0, sigma)`

Recommended defaults (tunable):

| Parameter | Default | Units |
|---|---|---|
| `A` (LFO amplitude) | 0.002–0.005 | m (2–5 mm) |
| `f_lfo` | 0.5–2.0 | Hz |
| `sigma` (noise std) | 0.002 | m |
| Update rate | control block (e.g. every 64–256 samples) | — |

The jitter feeds stages 2–4: they must recompute from the *jittered* azimuth
and distance (this is what creates natural interaural decorrelation).

---

## 4. Stage 2 — Near-Field Spectral Decay

### 4.1 Spherical divergence (applies at ALL distances)

Point-source pressure falls off with distance:

```
p(r) = A / r            (pressure ∝ 1/r)
I(r) = A² / r²          (intensity ∝ 1/r²  — inverse square law)
```

Implementation: `gain = r_ref / r` (e.g. `r_ref = 1 m` normalization), applied to
both ears equally before any ear-specific processing.

### 4.2 Near-field correction (only when r < 1 m)

Close sources have curved wavefronts and a reactive (non-propagating) pressure
component; the far-field HRTF no longer applies. The near-field correction adds
a term that, relative to far-field, produces:

- **Bass boost of +6 dB/octave** below the transition frequency
  `f_c = c / (2π r)` (i.e. where `kr ≈ 1`).

| Distance r | f_c = c/(2πr) |
|---|---|
| 0.5 m | ≈ 109 Hz |
| 0.25 m | ≈ 218 Hz |
| 0.1 m | ≈ 546 Hz |

Implementation options:
1. **Simple:** a one-pole low-shelf on the *near* ear, +6 dB/oct below `f_c` (or equivalently a first-order high-pass relative to far-field response, inverted).
2. **Brungart & Rabinowitz (1999):** multiply far-field HRTF by the near-field
   correction factor `H_near(r,θ,φ,ω) = H_far(θ,φ,ω) * f(r, k, a)` where the radial
   factor contains both `1/r` and `1/r²` (spherical Hankel) terms. Full rigor;
   overkill for Phase 1 — option 1 is sufficient.

### 4.3 Head shadowing (far ear, frequency-dependent)

The head is an acoustic obstacle. ILD behavior:

- **f ≲ 1.5 kHz** (`λ ≫ head circumference`): waves diffract around the head →
  ILD ≈ 0 dB (head is acoustically transparent).
- **f ≳ 1.5–3 kHz** (`λ ≪ head circumference`): shadow on the **far** ear,
  up to **~20 dB** attenuation at ±90°.

Implementation (per-ear EQ, the standard cheap model):

```
far ear  : lowpass (or low-shelf) filter, cutoff scaled by azimuth:
           f_cut = f_base * |cos(theta)|      // f_base ≈ 2.0–2.5 kHz
           clamp: 300 Hz ≤ f_cut ≤ f_base
near ear : no shadow filter (flat)
```

Plus an optional broadband level tilt: `ILD_db ≈ 6–8 dB * |sin(theta)|`
(saturating ~10–20 dB at ±90°) — cheap directional level cue.

---

## 5. Stage 3 — Interaural Time Difference (ITD)

**Woodworth's formula** (rigid-sphere, plane-wave far-field model), azimuth `θ`
in radians, `0 ≤ θ ≤ π`:

```
ITD(θ) = (a/c) * (sin θ + θ)                 for 0 ≤ θ ≤ π/2   (front/lateral)
ITD(θ) = (a/c) * (sin θ + π − θ)             for π/2 < θ ≤ π   (behind)
```

Key values:

| Azimuth θ | ITD |
|---|---|
| 0° (front) | 0 ms |
| 30° | ≈ 0.23 ms |
| 60° | ≈ 0.47 ms |
| 90° (side) | ≈ 0.66 ms (max) |
| 135° | ≈ 0.47 ms |
| 180° (back) | 0 ms |

Sign convention: for source at azimuth `θ`, the **contralateral (far) ear is
delayed** by `ITD(|θ|)`. The delay in samples is fractional:

```
delay_samples = ITD * fs          // e.g. 0.66 ms @ 48 kHz ≈ 31.7 samples
```

**Critical:** the delay is fractional — use interpolation (see §7), never
integer rounding, or localization will be wrong at low azimuths.

Woodworth's model assumes the far-field plane wave. For near-field sources
(r < 1 m) the true ITD is slightly larger; correcting for this is optional and
Phase 1 can ignore it (use a small empirical multiplier `1 + a/r` if desired).

---

## 6. Stage 4 — Early Reflections (Image-Source Method)

**Allen & Berkley (1979):** mirror the source across the room walls; each mirror
image corresponds to one specular reflection path. For a shoebox room
`0 ≤ x ≤ W, 0 ≤ y ≤ H, 0 ≤ z ≤ D` and source `(x_s, y_s, z_s)`, image positions
are generated per axis:

```
x_i = i*W + (  x_s    if i even )
             ( W − x_s if i odd  )      // same for y (H), z (D)
```

The `i, j, k` triple is the "bounce order" per axis; total bounces = |i|+|j|+|k|.

For each image source at `I = (x_i, y_j, z_k)`:

```
d      = |I − listener| = sqrt(x_i² + y_j² + z_k²)     // listener at origin
delay  = d / c                                          // seconds
gain   = (1/d) * Π R_m                                  // over all N wall bounces
R_m    = sqrt(1 − α_m)                                  // pressure reflection coeff
```

Where `α_m` is the wall's absorption coefficient:

| Surface | α (mid-freq) |
|---|---|
| Concrete / brick / glass | 0.01–0.05 |
| Drywall / wood panel | 0.05–0.15 |
| Carpet | 0.15–0.40 |
| Acoustic foam / heavy curtains | 0.40–0.90 |

**Selection rule for 3–5 reflections (per goal.md):**
1. Generate images up to a max bounce order (e.g. |i|+|j|+|k| ≤ 2 → covers 1–2 bounce images; extend to 3 for 6-wall orders).
2. Keep only images with `delay ≤ 80 ms` (early-reflection window).
3. Sort by delay, keep the **3–5 nearest/first** (skip order-0 → that's the direct path, handled by stages 2–3).
4. Skip orders that duplicate: the source image behind the listener wall (`i=0,j=0,k=-1` etc.) is valid — keep both front/back walls per axis.

**Rendering reflections binaurally:** the delay line per reflection is shared
(far-ear delay + reflection delay); direction of each image source feeds the
ITD/head-shadow stages just like the direct path (this is what makes reflections
feel *directional*). Reflections beyond 80 ms are late reverb — out of scope
for Phase 1.

---

## 7. Stage 5 — Convolution / Routing

Apply all per-ear delays and EQ to the PCM buffer, then mix:

```
frame_out = near_ear  + far_ear
left  = (θ > 0 ? far  : near)     // sign convention from §1
right = (θ > 0 ? near : far)
```

### 7.1 Fractional delay (ITD + reflection delays)

Delay lines per ear (max delay ≈ (ITD_max + refl_delay_max) * fs ≈ 80 ms worth).
Fractional part needs interpolation:

| Method | Cost | Quality | Use |
|---|---|---|---|
| Linear interp | 1 mult | adequate at low θ, audible distortion at HF | minimum viable |
| 4-pt cubic / Catmull-Rom | 4 mult | good | recommended default |
| Windowed-sinc (8–16 taps) | 8–16 mult | best | for final quality |

Recommended: 4-point cubic interpolation delay line per ear.

### 7.2 EQ stages (order matters)

Apply in this order per ear:
1. Spherical-divergence gain (`1/r`, both ears).
2. Near-field low-shelf bass boost (near ear only, `r < 1 m`).
3. Head-shadow lowpass (far ear only, cutoff per §4.3).
4. Delay: ITD (far ear) + each early reflection (both ears, direction-dependent).

### 7.3 Mixing

- Direct path: gain `1/d_direct`, binaural as above.
- Reflections: `1/d_i * ΠR` each, delayed and panned by their image direction.
- Soft-clip / headroom: sum direct + reflections, normalize to ~−6 dBFS before
  output; keep headroom for the jitter-driven level wobble.

---

## 8. Implementation Notes

- **Control-rate physics:** recompute azimuth/distance/delays once per control
  block (64–256 samples), not per sample. Jitter updates per block → free,
  cheap head-motion feel. Smooth parameters across blocks (one-pole smoothing,
  τ ≈ 10–20 ms) to avoid zipper noise.
- **Delay-line budget @48 kHz:** max ITD ≈ 32 samples; early reflections ≤ 80 ms
  ≈ 3840 samples. Use a ring buffer per ear sized `4096 + headroom`.
- **Jitter must feed ALL downstream stages** (ITD from jittered θ, shadow from
  jittered θ, distance from jittered r) or the decorrelation effect is lost.
- **Headroom:** near-field +6 dB/oct boost can clip bass; gain-stage before the
  shelf, not after.
- **Testing hook:** log the per-block parameter values (θ, r, ITD, reflection
  delays/gains) to a CSV — verify against the reference tables above
  (e.g. θ=90° ⇒ ITD ≈ 0.66 ms ⇒ 31.7 samples @48 kHz).

## 9. Quick Reference

```
ITD(θ)     = (a/c)(sin θ + θ)          θ ≤ π/2
ITD(θ)     = (a/c)(sin θ + π − θ)      θ > π/2        [θ in rad, a=0.0875, c=343]
ITD_max    = 0.66 ms  (≈31.7 samples @48 kHz)
gain(r)    = 1/r                                     [spherical divergence]
near boost = +6 dB/oct below f_c = c/(2πr)           [r < 1 m]
shadow     = lowpass far ear, f_cut ≈ 2.5 kHz·|cos θ|, clamp ≥ 300 Hz
refl gain  = (1/d_i)·Π√(1−α_m),  delay = d_i/c,  keep d_i/c ≤ 80 ms, 3–5 taps
jitter     = A·sin(2π f_lfo t) + N(0, σ),  A≈3 mm, f_lfo≈1 Hz, σ≈2 mm
```
