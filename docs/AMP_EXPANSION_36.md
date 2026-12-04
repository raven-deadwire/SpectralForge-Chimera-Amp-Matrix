# Six appended amp heads (models 31–36)

Status: implemented on `claude/amp-expansion-36`, after 1.6.0-beta.1 (that
release does not have them). Checked by `ChimeraAmpExpansionTests` and the
existing catalog, native-amp, head and state tests on Linux. Nobody has
listened to them: every result below is a number from a generated tone.

Owner's decisions (2026-12-03):
- two heads each for clean, crunch and lead, from brands not yet in the catalog;
- the catalog grows from 30 to 36 active amp models (132 to 138 models in all),
  and the release-gate strings that state those counts change with it;
- the head pictures are newly made to sit beside the photographic shells;
- the six references below, as recommended.

## Models

Appended after Northlight as stable models 31–36. No earlier index moves.

| Model | Chimera name | Role | Reference | Channels | Panel controls | Panel review |
|---|---|---|---|---|---|---|
| 31 | Twinstone | Clean | Two-Rock Classic Reverb Signature | single | FET (switch), FET Gain, Bright, Mid, Deep, EQ 1/2, Gain Structure (3-way), Bypass, Treble, Middle, Bass, Gain, Master, Reverb Send, Reverb Return, Contour, Power High/Low | reviewed |
| 32 | Sovereign 20 | Clean | Tone King Imperial MkII | RHYTHM / LEAD | Rhythm: Volume, Treble, Bass. Lead: Volume, Tone, Mid-Bite. Shared: Reverb, Speed, Depth, Attenuation, HF Comp, Rhythm Bypass | partial |
| 33 | Railspike | Crunch | Trainwreck Express | single | Volume, Treble, Middle, Bass, Presence | partial |
| 34 | Skybolt | Crunch | Supro Thunderbolt Plus | single | Volume, Tone, Power (35 / 45 / 60 W) | partial |
| 35 | Atelier 100 | Lead | Custom Audio Amplifiers OD-100 | CHANNEL 1 / CHANNEL 2 | Per channel: Bright, Gain, Bass, Middle, Treble, Level. Channel 2 adds Boost. Shared: Presence | pending |
| 36 | Weald 50 | Lead | Cornford MK50 II | single | Gain, Overdrive, Bass, Middle, Treble, Volume, Master 1, Master 2, Master select, Presence, Resonance | pending |

Each panel follows the controls its reference publishes, as far as a source
was read. Each DSP is an original Chimera design on the shared native engine:
no circuit was measured and no capture was used. The reference names stay in
the preparation data and in this document; the public documents use the
Chimera names (`Validation/public-presentation-policy.json` forbids the
brand names there).

### Sources and what was not confirmed

- **Twinstone:** the manufacturer's manual was read and the front panel
  checked against it. The effects loop, footswitch jacks and impedance
  selector are left out. Reverb Send and Return act on Chimera's spring
  algorithm, not a tank model.
- **Sovereign 20:** the manual of the amp itself was not read; the panel
  comes from the manufacturer's preamp manual and search summaries. The
  hardware attenuator is stepped and its step values were not confirmed, so
  Attenuation is a continuous control down to −36 dB.
- **Railspike:** no manufacturer document was read; the panel comes from an
  encyclopedia article and search summaries. Some sources describe a bright
  switch; it is left out until a primary source is read.
- **Skybolt:** no manufacturer document was read; the panel comes from retail
  listings. The second input jack is left out because which jack is hotter
  was not confirmed.
- **Atelier 100:** no manufacturer document was read. The panel rests on the
  public layout of a later design and on search summaries. Whether channel 1
  has its own boost and which rear controls exist is open.
- **Weald 50:** no manufacturer document was read. The reference's clean
  channel is left out; only the overdrive channel is modelled.

The exact URLs are in `Preparation/amp_controls.py`.

## Signal design

All coefficients are authored.

- **Twinstone:** a wide-headroom two-stage clean. FET adds up to +12 dB ahead
  of the first stage (FET Gain does nothing with FET off). EQ 2 is about
  +6 dB hotter than EQ 1. Gain Structure: middle +4 dB, down −3.6 dB with a
  scoop near 480 Hz. Bypass removes the tone stack (+6 dB; Bright, Mid and
  Deep stay). Reverb level is Send × Return. Contour tilts ±6 dB around noon.
  Power Low lowers the output and softens the supply.
- **Sovereign 20:** Rhythm is a scooped two-stage clean; Lead has three
  stages, one Tone control and Mid-Bite (more gain and a rise near 800 Hz).
  Reverb and tremolo are shared. Attenuation lowers the output by up to
  36 dB; Rhythm Bypass takes the Rhythm channel out of the attenuator;
  HF Comp returns up to 6 dB of top end in proportion to the attenuation.
- **Railspike:** three stages and no master: Volume is the drive. Built to
  clean up when the guitar is played softly or turned down.
- **Skybolt:** Volume and one Tone control (a low-pass from 1.5 to 12 kHz).
  Power changes output level, supply sag and bias.
- **Atelier 100:** channel 1 is clean to light crunch, channel 2 a smooth
  lead with Boost. Bright fades out as Gain rises. Presence is shared.
- **Weald 50:** Gain feeds Overdrive in series; with Overdrive at zero the
  stage is closed, as a gain pot is. Two masters, one selected at a time.

## Parameters and compatibility

- A new parameter bank, version hint 54, is appended **after every released
  parameter**: 444 parameters ((62 controls + 12 channel and route entries)
  × 6 contexts). The 1.6 reference bank still ends at model 30 with its 318
  parameters, so no existing parameter changes its index or ID.
- Native control count 455 → 517. Amp models 31 serialized / 30 active →
  37 / 36. Catalog 132 → 138 (139 serialized).
- Projects and presets saved before these heads load as before (covered by
  the existing state tests; not tried in a DAW).
- EASY mode: GAIN maps to Gain on Twinstone and Weald 50 and to Volume on
  Railspike and Skybolt.

## Measurements

From `Tests/AmpExpansionTests.cpp`, Linux x86-64, 48 kHz, generated tones.

- **Twinstone:** 440 Hz at 0.1, THD −36.2 dB. FET at full FET Gain +12.0 dB;
  FET Gain with FET off 0 dB. Bass span at 90 Hz 11.0 dB. Bypass: Bass and
  Treble 0 dB, level +6.0 dB; Deep +3.2 dB, Mid +3.0 dB, Bright +4.5 dB
  still work. Gain Structure re up: middle +4.0 dB, down −3.6 dB. EQ 2 re
  EQ 1 +5.8 dB. Contour ±6.0 dB at 8 kHz, opposite at 60 Hz. Reverb tail
  −34.8 dB with Send and Return at maximum, silent with either at zero.
  Driven output: High −1.7 dBFS, Low −4.9 dBFS.
- **Sovereign 20:** 220 Hz at 0.1, THD Rhythm −43.2 dB, Lead −16.9 dB.
  Mid-Bite +17.0 dB at 800 Hz. Lead Tone span 19.4 dB at 6 kHz. Attenuation
  −36 dB at full, −18 dB at half; Rhythm Bypass 0 dB on Rhythm, no effect on
  Lead. HF Comp +5.9 dB at 10 kHz at full attenuation, 0 dB with none.
  Tremolo swing 13.6 dB at full Depth. Reverb tail −44.3 dB at maximum.
- **Railspike:** 220 Hz THD −37.8 dB at Volume 0.15, −9.3 dB at maximum. At
  the default Volume: −33.8 dB played at 0.01, −9.4 dB at 0.3. Spans: Bass
  13.8 dB, Middle 20.0 dB, Treble 18.3 dB, Presence 17.5 dB.
- **Skybolt:** Tone minimum re maximum −21.5 dB at 5 kHz, 0.0 dB at 200 Hz.
  110 Hz THD −55.0 dB at Volume 0.15, −10.6 dB at maximum. Driven output:
  35 W −5.9 dBFS, 45 W −4.7 dBFS, 60 W −3.4 dBFS.
- **Atelier 100:** 220 Hz at 0.05, THD channel 1 −38.4 dB, channel 2
  −10.7 dB. Boost +10.0 dB at 900 Hz. Presence span 17.7 dB. Channel 1
  Bright +4.8 dB at Gain 0.2, 0 dB at full Gain.
- **Weald 50:** 220 Hz at 0.02, THD −25.3 dB at Gain and Overdrive 0.3,
  −11.8 dB at full Gain, −13.2 dB at full Overdrive. Master 2 (0.8) re
  Master 1 (0.3) +17.0 dB; Master 2 moved while Master 1 is selected 0 dB.
  Presence span 17.7 dB, Resonance span 18.0 dB at 85 Hz.

CPU was not measured separately for these heads.

## Artwork

`head-shell-31.png` to `head-shell-36.png` and the six fascias are written by
`Tools/generate_expansion_head_shells.py`, with the method of
`Tools/generate_pre_pedal_photo_materials.py`: each is one of the
owner-supplied photographic shells of models 26–29 with its covering, grille
cloth, control plate and piping given a new colour. Light, shadow and surface
texture are the photograph's; the silhouette is the donor's, unchanged, so
each uses its donor's control frame, plate and baseline.

| Model | Donor | Covering | Grille | Plate |
|---|---|---|---|---|
| 31 Twinstone | 29 | black (kept) | charcoal | black |
| 32 Sovereign 20 | 27 | seafoam | cream | ivory |
| 33 Railspike | 28 | stained wood (grain drawn over the photograph's light) | black (kept) | black |
| 34 Skybolt | 26 | slate blue | pale blue | silver (kept) |
| 35 Atelier 100 | 28 | black (kept) | black (kept) | steel |
| 36 Weald 50 | 27 | oxblood | tan | ivory |

They are not new photographs: two pairs share a silhouette (33 and 35, 32 and
36), and Railspike's wood grain is drawn, not photographed. They show no
manufacturer logo or trade dress. An earlier drawn version was rejected by the
owner as looking flat (2026-12-03). The owner has not yet reviewed this
version; supplied photographs may replace it as for models 26–30.

## Not done, not verified

- No listening test, no comparison with the reference amplifiers, no player
  feedback.
- The Atelier 100 and Weald 50 panels are pending review; Sovereign 20,
  Railspike and Skybolt are partial.
- No factory preset uses the new heads.
- Not tried in a DAW, on Windows or on macOS.
- The German manual text was not reviewed by a native speaker.
