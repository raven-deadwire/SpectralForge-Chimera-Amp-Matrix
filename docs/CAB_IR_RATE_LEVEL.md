# Cabinet file IRs: the same level at every session rate

## What was wrong

The same rig played about 3 dB louder in a 96 kHz session and about 0.6 dB
quieter in a 44.1 kHz session than at 48 kHz (first noted in
`AUTO_SET_PHASE50.md`). The stage was not known then. It is the cabinet, and
only when it plays a file IR: the two factory IRs (V30 / SM57, Jensen / SM57)
and any IR the user loads. With the amplifier alone, the cabinet off, or the
cabinet's "filters only" source, the level was already the same at every rate.

The cause: a file IR is level-normalised so that IRs recorded at different
levels play alike. `juce::dsp::Convolution` did that (`Normalise::yes`) on the
IR after resampling it to the session's rate, as `0.125 / sqrt(sum of
squares)`. A resampled IR has more samples of the same height at a higher
rate, so its sum of squares grows with the rate while the convolution's output
grows with the number of samples: the result is `sqrt(rate)` too loud.
Doubling the rate gives `10 log10(2) = 3.01 dB`.

## What changed

`Source/CabIRLevel.h`. The IR's level is now set once, from the IR as it is at
**48 kHz**, and is the same at every session rate:

    scale = 0.125 / sqrt(energy of the IR resampled to 48 kHz) * 48000 / IR rate

The cabinet (`Cab::Kernel`, `Source/Cabinet.h`) multiplies the IR's own samples
by this and loads it with `Normalise::no`; the convolution then applies its own
`IR rate / session rate` when it resamples. The 48 kHz form is resampled the
way the convolution does it, so a 48 kHz session's output is the same as
before to rounding.

Auto Set's model of a lane's factory IR (`laneIRLoaded`,
`Source/AutoSetLaneIR.h`) uses the same scale.

Not changed: the modelled cabinets and a cabinet response exported by the
plug-in (`CAB_IR_EXPORT.md`), which were never normalised and already kept
their level across rates.

## What a user hears

| Session rate | Level of a rig with a file IR, against before |
|---|---|
| 48 kHz | unchanged |
| 44.1 kHz | about 0.5 to 0.6 dB louder (up to 1 dB with some loaded IRs) |
| 88.2 kHz | about 2.6 dB quieter |
| 96 kHz | about 3.0 dB quieter |
| 192 kHz | about 6.0 dB quieter |

**An existing session at a rate other than 48 kHz changes level by this
amount when it is opened with this version.** Nothing in the saved state
changes; OUTPUT LEVEL or the cabinet's mic level restores the earlier
loudness. Whatever follows the cabinet (POST effects with a threshold) is
driven by the new level. A session moved between rates now keeps its level.

Release note text for the next public beta is drafted in
`OPEN_BETA_NEXT_RELEASE_NOTES_DRAFT.md`; 1.7.0-beta.1 was published before
this change and its notes are not edited.

## Measured

`Tests/CabIRLevelTests.cpp` (`ChimeraCabIRLevelTests`): five steady tones
(110 Hz to 5 kHz) through `Cab::Kernel` at 44.1, 48, 88.2, 96 and 192 kHz, for
both factory IRs and two synthetic loaded IRs (stereo, recorded at 96 kHz and
at 44.1 kHz). Level against the same IR at 48 kHz, on Linux:

| IR | 44.1 kHz | 88.2 kHz | 96 kHz | 192 kHz |
|---|---|---|---|---|
| Factory V30 / SM57 | +0.13 dB (before -0.46) | +0.05 (+2.65) | +0.01 (+3.05) | +0.02 (+6.07) |
| Factory Jensen / SM57 | +0.07 (-0.53) | +0.02 (+2.61) | +0.00 (+3.03) | +0.01 (+6.04) |
| Loaded, recorded at 96 kHz | -0.02 (-0.18) | -0.01 (+2.61) | -0.00 (+2.61) | -0.01 (+5.93) |
| Loaded, recorded at 44.1 kHz | +0.04 (-1.02) | -0.07 (+2.50) | -0.08 (+3.00) | -0.11 (+6.00) |

The test requires 0.15 dB. At 48 kHz the output differs from the earlier rule
by less than 3e-7 of its peak (required: 1e-4). An exported cabinet response's
output is identical, sample for sample. A silent IR and a one-sample IR are
not divided by zero.

The remaining 0.1 dB is the resampler: the convolution resamples by linear
interpolation, which lowers the top of the band by an amount that depends on
the rate, and the level is taken from the 48 kHz form.

## Not validated

- No listening test and no real host session opened at two rates.
- Not measured above 5 kHz: the tone response still differs slightly between
  rates (the linear resampling above, and the stages `AUTO_SET_PHASE50.md`
  notes as a little brighter at 96 kHz). Only the level is addressed here.
- 176.4 and 384 kHz were not run.
