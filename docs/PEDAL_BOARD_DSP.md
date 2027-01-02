# Ten-slot PRE board

The PRE board offers 51 models with individual cases and controls plus Empty. Studio
has a fixed grid of five columns and two rows. Both rows are editable without
switching pages. Moving a pedal preserves its control bank, automation and
MIDI assignments.

## Editing the pedals

**FULL EDITOR** starts in Studio with **CAB** selected. Choose **PRE** in the
[eight-stage strip](SIGNAL_PATH_EDITOR.md).

- Click **ADD PEDAL** in an empty slot. To change an occupied pedal, click
  the gold **REPLACE** button under its case. Choose a category and model.
  A check mark identifies the current model. **Cancel** or Esc keeps it.
  The printed pedal name still opens the original selector.
- A greyed-out treadle needs the opposite slot. The menu identifies the
  slot to clear. Use **X** to remove a pedal.
- Drag a knob to adjust it or double-click to enter a number.
- Click the main footswitch to bypass or re-enable the pedal. On models with a
  second switch, its label identifies the independent boost, gate or octave.
- Drag the sliders on Graphic EQ or 7th One vertically. Click a mini toggle
  to cycle its settings.
- The lamps on Clockwork 87 and Falcon 76 and both windows on Variable Mu show the gain reduction the pedal applies.
- Drag the illustration to move the pedal. On Full Circle, drag the serpent around the rim.
- Open the detail view for all controls and per-control MIDI Learn. On narrow
  panels **EDIT** opens this view and **+** copies the pedal.

### Pedals that span both rows

Manual Wah, Power Wah, Q 535 and Red Arc each take a full column. The ten
physical cells fit one treadle and eight ordinary pedals, or two treadles and
six ordinary pedals. Dynamic Wah responds to the input and fits a single cell.

Choose a cell with a free space directly across from it. That space stays
reserved until the treadle is removed or moved. The opposite signal path
passes through unchanged. The badge and jacks identify the connected slot.
In parallel, A is gold and B is blue. Drag the rubber rocker vertically to
change its value. Drag the illustration to move most pedals.

Manual Wah and Q 535 put the bypass switch at the toe. Drag the dotted
grip or exposed case to move the pedal. Manual Wah retains Q on the left
and RANGE on the right. On Q 535 the upper left wheel is boost volume
(VOL), the lower left wheel is Q, the silver wheel on the right selects
one of six ranges and the red heel button toggles BOOST. The position,
gain, switch and bypass parameters keep their existing IDs. Dynamic Wah
uses a hinged bypass pad. Its MODE control remains unavailable.

Power Wah uses a wider column. Drag the chrome chassis or the upper maker
plate to move it. Drag the Cthulhu treadle to sweep it. The left heel switch
toggles BOOST, the right toggles WAH, and the small top toggle bypasses the
entire pedal. LEVEL adjusts the boost. The five columns share the available
width, so adding a second Power Wah or Red Arc scales both decks to fit.

Red Arc matches Power Wah in width and height, including the compact
layout for older sessions with both cells occupied. Sweep the left
rocker with the bow emblem. To move the pedal, drag the ribbed strip
below its name. Select an interval with the rotary control or click
its name or light. The upper toggle switches
CLASSIC and CHORDS. The lower right footswitch bypasses the pedal. The
nine harmony settings form a three-by-three grid. Read right to left,
starting at the bottom, for the stored parameter order. Values and session
order are unchanged.

Other enclosures are fitted to their cells. Physical proportions, control
grouping and switching surfaces follow the reference where possible.
A shared real-world scale is impractical for rack units, mini effects and
stompboxes on the same five-column board. NoAmp DI exposes seven pots
and two shift switches in Studio. The compact layout retains six front controls.
Extra controls and MIDI mapping remain available in the detail view.

A move or copy cannot take a reserved cell. If an older session already
contains another pedal opposite the treadle, the editor shows a compact
rocker and keeps both pedals active according to their saved settings.
Freeing the opposite cell restores the full-size rocker automatically.

Choose **SETTINGS** → **Show compact layout** to see five cards at a time.
Select **1–5** or **6–10** in SERIAL and **A** or **B** in PARALLEL.
Drag the title strip to move a pedal. Choose **SETTINGS** → **Return to
Studio layout** to see both rows again. Switching views keeps the sound
and pedal order.

## Routing and editing

- **SERIAL** is the default. In Studio the signal runs right to left, as
  on a real pedalboard: IN is at the top right, 1–5 cross the top row, then 5
  returns to 6 on the right and 6–10 cross the bottom row to RIG. The compact
  layout lists the slots left to right.
  Moving a pedal inserts it at the destination and shifts the intervening pedals.
- **PARALLEL** sends the same PRE input to two fixed chains. A runs through 1–5
  and B through 6–10. Dragging within a row inserts the pedal at the destination.
  Dragging between rows swaps only the two selected positions.
- **A / B** mixes the aligned paths before the rigs. For blend value `b`, the
  output is `(1 − b) × A + b × B`. Left solos A, right solos B. Double-click
  to restore the 50/50 default. Both paths keep running, even at the endpoints.
  Live blend changes use a 20 ms linear ramp. An empty path carries dry input.
- **Auto Set** skips automatic boost placement in parallel mode because there
  is no shared pedal slot after the merge. Choose a path manually. In serial
  mode the boost step checks position 5 if the extension is untouched and
  position 10 otherwise. It requires an empty, unreserved target and the usual boost checks.

In PARALLEL, a change of model, order or routing fades the board out over
5 ms, waits for the new delays to fill and fades back in. The gap is the board
latency plus 10 ms. Stop playback before changing models, order, routing or the LOW tap when possible.
Smoothing continuous controls and bypass does not guarantee click-free structural
edits. Buffers, delay storage and all ten DSP owners are prepared in advance.

## Matrix LOW and latency

| LOW TAP | SERIAL | PARALLEL |
|---|---|---|
| 0 | PRE input | PRE input |
| 1–5 | After the selected position | After the selected position in A |
| 6–9 | After the selected position | After the selected position in B |
| 10 | After position 10 | After the aligned A/B mix |

A tap follows a position. Moving distortion before that position feeds it to LOW.
Each tap is delayed to match the board output, accounting only for the processing
it has already passed through. A branch tap is independent of the A/B blend.

The original five owners retain their fixed transport delay even when empty.
An empty extension owner adds no delay. Bypass preserves the selected model’s
delay, including the Spectral Octaver frame of 2048 samples at 44.1/48 kHz or
4096 at 96 kHz. SERIAL reports the sum of the delays. PARALLEL delays the faster
path by the difference and reports the longer path’s delay. The clean gate
detector follows the same total.

## State and compatibility

Five-slot projects recall SERIAL with positions 6–10 empty, preserving the
original sound, order and latency. Projects without board state retain Legacy
PRE (`boardEnabled=0`) and the original raw parameters until the board is
activated or edited. The two engines keep separate banks.

The host layout appends new parameters at version 55. The original five order
parameters still describe the original permutation. Each later order parameter
inserts one new owner at its stored rank. `boardLowTap` retains its 0–5 range.
At 5, `boardLowTapExtra` adds 0–5 to reach positions 5–10. Board enable, model,
order, tap and `boardParallel` are structural and non-automatable. The normalized
`boardBlend` parameter is automatable.

Model selectors reserve 0–255 and unknown values resolve to Empty. Each owner
has separate control and bypass banks per model, with IDs such as
`board0_m26_drive`. Reusing an owner with the same model can reconnect previous
host automation for that combination.

## Sound and controls

All hardware-reference controls use **new experimental DSP curves**, with values
stored separately from legacy raw parameters. They are not measured hardware
tapers, capture interpolation, original-circuit validation, or A2 calibration.
The panel inventory is generated from `Preparation/pedal_controls.py`; reviewed
control names do not establish sound equivalence.

| Path | Actual processing | Limit |
|---|---|---|
| Existing five drive voices | Existing 4× nonlinear DSP with per-model controls; BDDI independent blend/EQ/shift; B3K pre-drive GRUNT shaping, wet level/blend and mid EQ | Synthetic curves and filters; no claimed v2 circuit/capture matching |
| M87 / Dyna / Diamond / Cali / Mu references | Existing detector/character DSP with input/output, model-specific timing/ratio and actual GR; Diamond tilt/hi-cut; Cali additive dry | M87/FET timing retains the shared detector architecture; no measured hardware transient match |
| Mu | Linked stereo with left-bank threshold/attack/recovery/output/mode | SEP and right-bank controls visibly disabled |
| Envelope references | Envelope detector plus LP/BP/HP/mixed filter routing, sweep/range, independent M82 dry/FX; M82 DECAY changes stop frequency | AW-3 only the UP-like path; MODE is disabled, HUMAN/TEMPO not implemented |
| Fuzz references | Existing oversampled fuzz voices; dedicated level/fuzz/sustain, gated PINCH and experimental Factory bias/compression shaping | Pickup impedance and Factory self-oscillation/stability behavior are not simulated |
| Boost references | Existing five voices, dedicated panel controls, RC separate gain/output and EQ, EP DIP controls | No measured hardware tapers or circuit calibration |
| SD-1 / OCD v2 / M104 references | Independent oversampled asymmetric/soft/hard clipping algorithms and dedicated controls; OCD peak switch changes the algorithm | Original experiments, not captured or circuit-verified models; M104 is not a renamed old RAT/DOD algorithm |
| JB-2 reference | Two distinct nonlinear/filter state paths; both solo modes, switch selection, both serial orders and parallel sum inside one owner | Original approximations; controls and topology work, actual BOSS/JHS circuit correspondence unverified |
| Manual Wah | Smoothed position, range and resonance on a swept band-pass filter | Original design; no 535Q hardware certification |
| PRE EQ | Ten independent peak bands plus input/output gain | 16 kHz is Nyquist-limited at low sample rates; filter response is original DSP |
| PRE modulation | Separate per-owner modulation instance, independent of existing POST modulation | The same original modulation voices as POST, not a newly verified Phase 90 |
| Mono octaver | Independent hysteresis detector and /2, /4 tracking dividers, envelope-following sub voices, Dry/Down1/Down2 | Single notes only; no added frame delay but tracking/filter settling remains; not an OC-2 circuit clone |
| Spectral octaver | Independent STFT -12/+12 resynthesis and equally delayed Dry/Down/Up; separate from Transpose | Experimental, 42.7–46.4 ms at 44.1/48/96 kHz; transient smearing and limited low/dense-chord separation; not a Micro POG replica |
| Para EQ (1.4 PRE Expansion A) | Three overlapping RBJ peaking bands (35–500 Hz, 250–5000 Hz, 1–20 kHz, ±15 dB, Q 0.6/1.4/4.0) and a 0–30 dB clean boost; smoothed, no added latency | Laid out after the published ParaEQ MKII controls; Q values are Chimera's; not a measured hardware model. See `PRE_EXPANSION_A_1_4.md` |
| Multi Comp (1.4 PRE Expansion A) | Linked peak compressor, COMP 1:1–5:1, GAIN 0–15 dB, SENS −25 to +6 dB, 4 ms attack; Normal, Multiband (250 Hz LR4 split, independent bands, BALANCE) and TubeSim | Laid out after the published EBS MultiComp controls; crossover, release, knee and TubeSim curve are Chimera's; not a measured hardware model |
| XXXIII (1.4 PRE Expansion A) | One knob 0–22 dB; low cut 60→220 Hz and 1 kHz bell up to +4 dB as it rises; soft-knee saturation at 4× (drive-stage latency) | Laid out after the published Fortin 33 behaviour; curves and clipping are Chimera's; not a measured hardware model |
| Power Wah (1.4 PRE Expansion A) | Band-pass wah (Q 4, 350 Hz–2.2 kHz, 25 ms treadle lag) and 0–40 dB clean boost with separate switches, wah then boost | Laid out after the published Power Wah Boost controls; sweep, Q and lag are Chimera's; not a measured hardware model |
| Bass Synth (1.4 PRE Expansion A) | Monophonic zero-crossing tracker (30–1000 Hz, octave-error rejection), triangle/saw/square + sub + VOICE oscillators, envelope/LFO-swept resonant low-pass, input-following level and gate | Published MXR Bass Synth control set only; everything else is Chimera's; single notes, not a model of the pedal |
| Dreadful Peril (1.4 PRE Expansion A) | Input gate (threshold, hysteresis, hold), WEIGHT pre-HP 300→30 Hz, 1–3 clipping stages at 4× (LITE/HEAVY/HEAVIER), LOW/MID (200 Hz–2.5 kHz)/HIGH, 35 Hz–17 kHz band limits | Laid out after the published Heavy Menace controls; stages, ranges and gate timing are Chimera's; not a measured hardware model |
| 7th One (1.5 PRE Expansion B) | Seven bands 100 Hz–6.4 kHz ±15 dB (six peaking Q 1.4, 6.4 kHz high shelf) and LEVEL ±15 dB | Laid out after the published BOSS GE-7; Q and shelf slope are Chimera's; not a measured hardware model. See `PRE_EXPANSION_B_1_5.md` |
| Q 535 (1.5 PRE Expansion B) | Band-pass wah over six published 535Q ranges, Q 2–10 with 6–15 dB peak gain, 0–16 dB boost | Published ranges, filter gain and boost; Q span and gain law are Chimera's; not a measured hardware model |
| Octave Fuzz (1.5 PRE Expansion B) | Flip-flop sub octave low-passed at 149 Hz, full-wave octave up with 20 dB GAIN and TONE trims, asymmetric soft-clip fuzz over a 40 dB range with TONE, SUB INTO FUZZ, all at 4x | Published SF01 controls, routing and ranges; divider, clipping, rectifier and tone curves are Chimera's; not a measured hardware model |
| Violet Rage (1.5 PRE Expansion B) | 90 Hz tight high-pass, two soft-clip stages at 4x (6–40 dB GAIN), BASS/MIDDLE/TREBLE ±12 dB, AGGRESSION off/red/blue adding gain and volume | Published G3 controls; amounts, clipping and filter shapes are Chimera's; not a measured hardware model |
| Fire Drake (1.5 PRE Expansion B) | Active BASS/MIDS/TREBLE ±12 dB before two soft-clip stages at 4x (12–48 dB GAIN); OPEN/TIGHT changes the pre-cut and second-stage compression | Published Dracarys controls and mode description; ranges, clipping and shapes are Chimera's; not a measured hardware model |
| Red Arc (1.5 PRE Expansion B) | Treadle pitch shifter: 10 Whammy, 9 Harmony, 2 Detune settings, CLASSIC/CHORDS windows (25/60 ms); two crossfaded taps, phase-locked to the tracked period on single notes | Published layout and controls; interval labels checked against the fifth-generation owner’s manual; algorithm and amounts are Chimera's; shifted signal lags up to one window (not reported) |

Default normalized positions are UI seeds, not hardware factory settings. The new
board does not convert or overwrite the previous raw PRE bank. Controls known to
be unsupported are disabled in the production panel, not simulated by changing
their labels.

`StudioModules.h` adds a default-on legacy FET parallel option. Existing calls
retain the 12% dry equation. The new board explicitly requests wet-only FET
compression before adding the Cali DRY control, avoiding a hidden fixed dry path.

## Verification

`Tests/PedalBoardTests.cpp` exercises the model catalog, repeated instances,
order changes, LOW membership, latency and bypass alignment. The routing tests
cover all eleven tap boundaries, A/B endpoints, intermediate blends, live
smoothing, an empty branch and unequal spectral delays.

`Tests/PedalOctaverTests.cpp` separately checks mono /2 and /4 and spectral
octaves at 55/110/220/440 Hz, a 220/277/330 Hz three-note chord, dry impulse
latency, zero-level mute, 111/256-sample block invariance and stereo isolation at
44.1/48/96 kHz. A separate low-register chord probe found that the down-octave
fundamental of an 82.4/103.8/123.5 Hz chord was weakened and shifted: this is a
documented limitation, not a passed low-bass chord validation. The independent
octaver callback allocation probe observed zero allocator/free calls over 1920
callbacks. The host-state test also verifies delay reporting for poly selection,
bypass, deletion and replacement with the mono divider.

The Linux `Tests/PedalBoardAllocationTests.cpp` harness intercepts allocator
calls during board callbacks at 44.1/48/96 kHz, mono/stereo and 64/256/1024
samples. It covers both routing modes and changes to the blend, model, order,
tap and bypass. It cannot detect every third-party allocator mechanism.

These synthetic checks do not establish Windows host automation correctness,
real DAW shutdown behavior, musical DI quality, hardware matching, or exhaustive
response of every control interaction. Production UI/host state tests, complete
plugin callback allocation checks and actual Windows/DAW checks are separate
evidence.
