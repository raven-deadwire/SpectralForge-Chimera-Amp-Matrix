# SYNTH: one loudness for the factory presets

Status: implemented on the `claude/synth-preset-levels` branch. Measured by
`ChimeraSynthTests` on Linux. **Still nobody has listened to these presets.**
Loudness here is a measurement, not a judgement by ear.

## Why

Stepping through presets should compare sounds, not volume. The seventeen
newer factory presets were only held below full scale; their loudness was
spread over 12.4 LU (-10.99 to -23.39 LUFS).

## What changed

- Fourteen of the seventeen are now within 0.2 LU of **-16.5 LUFS**.
- Only the levels inside each preset moved: its oscillator, sub and noise
  levels, all by the same factor. A preset cannot hold the synth's LEVEL
  (it leaves LEVEL alone), so there is no other gain to use.
- Where a preset has a distortion, a different level into it changes the
  tone a little as well as the loudness. This was not listened to.
- Two presets got a wider setting so that they could come up: Step Sweep's
  cutoff 1200 to 2200 Hz; Bit Pluck's cutoff 1200 to 1800 Hz and decay 400
  to 600 ms.

## The measure

- One note held for 2 s at the default LEVEL (-6 dB), MIDI source: A2 for a
  bass, A3 for the others.
- K-weighting as in ITU-R BS.1770 (a high shelf and a high-pass), then the
  loudest 400 ms: momentary loudness, in LUFS.
- The headroom rules of the factory preset step still hold and come first:
  a bass or a lead keeps one note below -3 dBFS; the others keep a four-note
  chord below full scale.

## Not matched

- **Bell Pluck** (-19.0) and **Bit Pluck** (-21.1): short sounds. Raising
  them to -16.5 LUFS would put their four-note chord over full scale.
- **Step Sweep** (-19.8): its oscillator is at 100 %; there is nothing left
  to raise.
- **Init and the three engine patches** are unchanged, as before: Dvergr
  Analog and Seidr Dynamic are louder than the rest, Mimir Impact quieter.
- A bass's four-note chord can still pass full scale (Growl Bass +1.0,
  Step Bass +0.2 dBFS before the safety stage).
- User presets are not touched or measured.
- Measured at one note and one velocity. A preset whose brightness follows
  velocity or the note will differ elsewhere.

## Measurements

LUFS momentary; peaks in dBFS. "Before" is the same measure on main.

| Preset | Type | Before | Now | A3 peak | Chord peak |
|---|---|---|---|---|---|
| Iron Sub | Bass | -10.99 | -16.41 | -10.4 | -0.5 |
| Growl Bass | Bass | -14.57 | -16.38 | -9.2 | 1.0 |
| Step Bass | Bass | -11.49 | -16.40 | -11.4 | 0.1 |
| Fold Bass | Bass | -13.40 | -16.57 | -10.2 | -1.3 |
| Sync Lead | Lead | -18.06 | -16.65 | -8.5 | -0.7 |
| Vowel Lead | Lead | -14.63 | -16.44 | -9.4 | -4.5 |
| Razor Lead | Lead | -14.18 | -16.52 | -11.2 | -2.3 |
| Frost Pad | Pad | -16.47 | -16.47 | -9.8 | -3.7 |
| Comb Pad | Pad | -13.91 | -16.61 | -10.4 | -3.3 |
| Drift Pad | Pad | -18.66 | -16.49 | -8.7 | -0.8 |
| Bell Pluck | Pluck | -20.34 | -19.01 | -9.2 | -0.5 |
| Bit Pluck | Pluck | -23.39 | -21.14 | -9.7 | -0.4 |
| Comb Pluck | Pluck | -16.36 | -16.36 | -10.5 | -1.0 |
| Drawbar Keys | Keys | -18.22 | -16.55 | -9.2 | -2.9 |
| Soft Keys | Keys | -19.82 | -16.52 | -9.1 | -1.3 |
| Step Sweep | FX | -21.79 | -19.83 | -13.1 | -4.6 |
| Storm Drone | FX | -16.49 | -16.49 | -9.3 | -1.8 |

The test holds each of the fourteen to within 0.5 LU of -16.5 LUFS, and the
three exceptions to between -21.5 and -16.5.
