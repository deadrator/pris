# BNRL Artist Guide — 3D Music on Any Headphones

You're an artist. You want your song to play as **true 3D binaural audio** — sounds
placed in a virtual room around the listener's head — but the file must be a plain
FLAC or WAV that plays everywhere (SoundCloud, VLC, your phone, a boombox). No
special hardware, no Dolby license.

This guide walks you through the whole pipeline in 5 streamlined steps:

```
 1. Get the plugin         2. Place sounds in 3D         3. Export 4 stems
                                                                 │
 4. ONE command embeds the 3D data into the FLAC/WAV  ◄─────────┘
 5. Listen on headphones — done. Share the file — everyone hears normal stereo.
```

> **The golden rule (from goal.md):** BNRL renders for ONE listener on **standard
> 2-channel headphones**. Design your mix to sound good on headphones — that's the
> whole point. No surround rigs, no special decoders.

---

## 1. Get the plugin

The BNRL plugin is a normal VST3 file. Build it once (a dev can do this for you),
then install:

**Build (one command):**
```bash
cmake -B build -DBUILD_VST3=ON && cmake --build build --target bnrl_vst3
```

**Install — put the `.vst3` file here:**

| OS | Folder |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` (user) or `/Library/Audio/Plug-Ins/VST3` (system) |
| Linux | `~/.vst3` |

Then rescan plugins in your DAW (see §2).

---

## 2. Place sounds in 3D (in your DAW)

Put one BNRL instance on **each instrument track** you want to position. The
plugin has 4 knobs:

| Knob | Range | What it does |
|---|---|---|
| **X** | −5 … +5 m | left (−) / right (+) |
| **Y** | −5 … +5 m | up (+) / down (−) |
| **Z** | −5 … +5 m | front (+) / back (−) |
| **Room W/H/D** | 1–20 m | virtual room size (affects reflections) |

**Recommended starting points (from physics.md):**

- Lead vocals → `X 0, Y 0.1, Z 1.0` (close, slightly ahead, ear level)
- Guitar L → `X −1.5, Y 0, Z 0.8`
- Guitar R → `X 1.5, Y 0, Z 0.8`
- Drums → `X 0, Y 0.4, Z 2.5` (bigger distance = more reverb-ish space)
- Room → `8 × 5 × 3` m, slightly absorbent walls

**Automate freely:** draw X/Y/Z automation curves (e.g. a vocal that circles the
head). The plugin streams those positions live to the BNRL system, so whatever
you draw is exactly what lands in the file.

### Ableton Live
1. **Options → Preferences → Plug-Ins** → tick **Use VST3 Plug-In Folder** → **Rescan**.
2. Drag `BNRL` onto each track.
3. Set the 4 knobs; open **Automation** (Key A) and draw X/Y/Z lanes.
4. Bypass/remove the plugin after exporting — stems must be **clean mono** (§3).

### FL Studio
1. **Options → Manage Plugins** → **Find more plugins** / rescan → enable `BNRL`.
2. Add it on the mixer insert of each channel.
3. Right-click a knob → **Create automation clip** → draw.
4. Freeze or render the track clean after positioning.

---

## 3. Export the stems

You need **4 isolated mono stems** — one per instrument — plus the position data.

1. Set each track's pan to center, then **bounce/render the track** WITHOUT the
   BNRL plugin (the plugin's job is just to record positions).
2. Export each stem as **mono WAV 44.1/48 kHz**, named clearly:

```
vocals.wav   drums.wav   bass.wav   lead.wav
```

3. If your DAW can't export the position data directly, jot the 4 values per
   stem — the muxer takes them as command-line input anyway.

---

## 4. Embed the codec data into FLAC or WAV (the Muxer)

This is the "Trojan Horse" step: the `bnrl_tool` takes your 4 stems + positions,
muxes them into **one file**, and hides the 3D data inside it:

- **WAV** → a custom `bnrl` RIFF chunk
- **FLAC** → an `APPLICATION` metadata block

**The file stays 100% normal** — every standard player ignores the hidden chunk
and plays plain stereo.

### FLAC (recommended)
```bash
bnrl_tool mux vocals.wav drums.wav bass.wav lead.wav \
  --out "my_song.flac" \
  --xyz 0 0.1 1.0   --xyz -1.5 0 0.8  --xyz 1.5 0 0.8   --xyz 0 0.4 2.5 \
  --room 8 5 3
```

### WAV
```bash
bnrl_tool mux vocals.wav drums.wav bass.wav lead.wav \
  --out "my_song.wav" \
  --xyz 0 0.1 1.0   --xyz -1.5 0 0.8  --xyz 1.5 0 0.8   --xyz 0 0.4 2.5 \
  --room 8 5 3
```

**Rules:**
- Exactly **4 mono stems**, same sample rate, same length (pad the short ones).
- One `--xyz` per stem, in the same order as the files.
- `--room W H D` in meters — optional, default `8 5 3`.
- The output is standard stereo; the stems get mixed inside by the codec.

**Verify it's safe:** open the output in VLC / your phone / a web player — it
must play like a normal song.

---

## 5. Listen and share

- **Check your mix:** play the file with the BNRL player (or the web demo) on
  headphones. You should hear the vocal dead-center, guitars wide, drums in the
  back — with real room reflections.
- **Share:** upload the same file anywhere. Headphone listeners get the full 3D
  version *if their player understands BNRL*; everyone else hears clean stereo.
  No one hears silence, hiss, or glitches — the codec data is invisible to them.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| Plugin doesn't appear in DAW | Rebuild, copy to the exact folder in §1, rescan plugins |
| Stems drift / phasey | Make sure stems are truly mono and same length |
| Sounds "inside the head" | Check you're on **headphones**, not speakers; nudge Z > 0.5 m |
| Too much bass up close | Keep stems ≥ 0.3 m from the head — near-field boost kicks in under 1 m (physics.md §4.2) |
| Muxer complains about count | You need exactly 4 stems; merge or drop a track |
| File doesn't play somewhere | WAV is the most universal — prefer it if in doubt |

---

## What's in the hidden payload

Artist-level answer: the file carries **which instrument is where** (X/Y/Z per
stem) and **the room size**. The listener's BNRL player re-renders those positions
live using the physics engine — ITD, head shadow, near-field, and reflections —
so the sound is *recomputed*, not just pre-baked. Same file, real physics, on
any headphones.
