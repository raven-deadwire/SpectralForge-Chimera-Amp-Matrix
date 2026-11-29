# SYNTH: the order of the effect rack

Status: implemented on the `claude/synth-fx-order` branch. Measured by
`ChimeraSynthTests` on Linux. Not heard, not tried in a DAW, and not on
Windows or macOS.

## Why

The synth's five effects ran in one fixed order: Chorus, Phaser, Delay,
Reverb, EQ. Some sounds need another one, for example the EQ before the
delay's repeats are added, or the phaser after the delay. This step lets the
order be changed.

## What it does

- Each effect panel has two arrows in its header: one place **earlier**, one
  place **later**. The panels stand in the rack's order, left to right.
- The first effect's earlier arrow and the last effect's later arrow are
  dimmed.
- The order is one host parameter, `synthFxOrder`, with 120 values: every
  order of the five effects, named like "Phaser > Chorus > Delay > Reverb >
  EQ". Any value is a whole order, so automation cannot leave an effect out
  or in twice.
- A preset holds the order. Init and every factory preset use the first
  order.
- The order is saved with the project and is part of each A/B slot.

## Changing the order while sound plays

- With two or more effects sounding, the synth's output dips to silence and
  back over about 10 ms (5 ms down, the switch, 5 ms up), so the change does
  not click. The guitar is not touched.
- With one effect or none sounding the order cannot be heard, and it is
  taken at once without a dip.
- An effect keeps what it holds (a delay's repeats, a reverb's tail) through
  a change of order.

## Parameters and compatibility

- One parameter appended at version hint 50, after the POST reverb key
  bank (the last one): `synthFxOrder`, default "Chorus > Phaser > Delay > Reverb > EQ".
  Automatable.
- At the default the rack is as it was: the tests that compare it sample for
  sample still pass.
- No earlier parameter changed. A project from before this change opens in
  the first order.
- `postReverbAfterShapeParameterCount` in `PostReverbControls.h` now counts
  this parameter too: it is the number of parameters after the reverb shape
  bank, which the tests use to find earlier banks.

## Not done

- No dragging of the panels; the arrows move one place at a time.
- Still one of each effect.
- No effect is a target in the modulation matrix.
- The order as host automation is a list of 120 names, which is awkward to
  draw by hand in a host.
- A dip of about 10 ms on every change of order with two or more effects on:
  the order is not meant to be automated in time with the music.
- DE / KO manual text is not written.

## Measurements

From `ChimeraSynthTests` on Linux (x86-64), 48 kHz, this branch.

- The 120 orders are 120 different whole orders; index 0 is the rack as it
  was; an index out of range is held at the nearest end.
- A held note through the delay and the EQ, either way round: largest
  difference 6e-8 after 2.5 s. (Both treat every sample alike, so their
  order must not matter. While an effect fades in over its first 20 ms the
  order does matter, and the delay repeats that; the comparison starts after
  those repeats have died away.)
- Phaser before or after a ping-pong delay: the outputs differ by -32.9 dBFS
  RMS. Chorus before or after it: by -8.4 dBFS RMS.
- Order changed inside a held 110 Hz note with the phaser and the EQ on:
  largest step between samples 0.01139, the note's own 0.01132; the level
  falls to 12 % in the lowest 1 ms window and returns to within 10 % of the
  unchanged note. With only the EQ on: difference from the unchanged note 0.
  With no effect on: 0.
- Page at 1140 x 438: LATER on the chorus gives Phaser, Chorus, Delay,
  Reverb, EQ as one host gesture; EARLIER twice on the EQ moves it two
  places; no arrow overlaps another control; Init returns to the first
  order.
- A preset now carries 188 parameters.
- CPU was not measured (the rack runs the same five effects).

Screenshot: `docs/evidence/synth-effect-order-20261128/synth-page-effect-order.png`.
