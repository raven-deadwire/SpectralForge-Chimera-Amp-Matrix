# SYNTH: recording the plugin's input into a sample oscillator

Status: implemented on the `claude/synth-guitar-capture` branch, after
1.6.0-beta.1 (that release does not have it). Checked by `ChimeraSynthTests`
on Linux with generated tones and by two screenshots. Nobody has recorded a
guitar with it, and it was not tried in a DAW or on Windows or macOS.

## Why

A sample oscillator played a file only. The plugin already receives the
guitar, so a note or a phrase can be recorded straight into an oscillator and
played back by the synth, without leaving the plugin.

## What it does

- In Sample mode each oscillator's display has a **REC** button in its lower
  right corner.
- REC starts recording the plugin's input: the signal as the host sends it,
  before INPUT GAIN, the gate, the pedals, the amp and every other stage. The
  synth's own sound is not in it.
- While it records, the display shows the time recorded out of 20 s, the
  input's peak and a level bar, and the button reads **STOP**. The other
  oscillators' REC buttons are dimmed: one recording at a time.
- STOP ends it. It also ends by itself at 20 s (the longest sample an
  oscillator holds).
- The recording then becomes the oscillator's sample, exactly as a loaded
  file does: the oscillator is switched on, to Sample mode, and ROOT is set to
  the pitch found in it. The sample is named "Capture" with the time of day.
- Before that, the recording is prepared:
  - silence before the first sample above -50 dBFS is cut, keeping 10 ms
    before it;
  - the level is raised (or lowered) so that the peak is at -1 dBFS;
  - when both input channels carried the same signal the sample is mono,
    otherwise stereo with the balance between the sides kept.
- No sample is made, the oscillator keeps what it had, and the display says
  why, when the input stayed below -50 dBFS or less than 50 ms remain after
  the cut.
- The input is recorded while the plugin is bypassed too.
- Closing the plugin window, or a change of the audio settings (sample rate,
  block size), ends a recording without making a sample.

## Parameters and compatibility

- No new parameter and no new state: a recorded sample is saved with the
  project like a loaded one (tested), and a preset does not hold it, like a
  loaded one.
- Starting and stopping are not host parameters; they cannot be automated.
- Finishing writes the oscillator's On, Mode and Root as loading a file does.

## Audio thread

- The recording's memory (20 s, two channels: 7.3 MB at 48 kHz, 14.6 MB at
  96 kHz) is taken when REC is pressed, on the message thread, and released
  when the recording ends.
- The audio callback copies its input into that memory and updates three
  atomics. It takes no lock and allocates nothing.
- STOP asks the audio callback to end the recording at its next block. When
  no callback runs (the host has stopped the audio), the page ends it itself
  250 ms later.
- The 250 ms only decide when the page tries. The callback marks itself while
  it is inside the recorder, and the page ends, finishes, discards or restarts
  a recording only after the state has left "recording" and that mark is
  clear. A callback that is late or caught mid-copy therefore keeps its memory;
  the page tries again on its next timer tick.
- A sample rate that is not a finite number between 8 kHz and 768 kHz does not
  start a recording.

## Not done

- No recording into a wavetable: a played note is not cut into equal cycles,
  which the wavetable import needs.
- No threshold start, no count-in, no pre-roll and no punch-in by MIDI or
  host transport.
- No choice of source: it is always the main input, never the sidechain or
  the processed sound.
- No trimming of the end, no loop points found, no undo of a recording (the
  replaced sample is gone).
- No choice of the level: always -1 dBFS peak.
- The longest recording is 20 s.

## Measurements

From `ChimeraSynthTests` on Linux (x86-64), 48 kHz, this branch, generated
tones.

- 0.5 s of silence then 1.004 s of 196 Hz at 0.1, both sides alike: 1.014 s
  kept, peak -1.00 dBFS, 196 Hz found, mono; the first 8 ms of the sample are
  silent and the tone is there at 30 ms.
- One side at half the other's level: a stereo sample with that balance.
- Silence only, and a 5 ms burst: no sample; the recorder is free again.
- 21 s fed: the recording ends by itself with 20.0 s.
- Values that are not numbers are recorded as silence.
- In the processor, 110 Hz at -26 dBFS with INPUT GAIN at -18 dB: 1.067 s,
  peak -1.00 dBFS, 110 Hz found, ROOT 45 (A2), oscillator on and in Sample
  mode. While it records, the recorder's peak reads 0.05 (-26 dBFS): the
  input as sent, not lowered by the 18 dB.
- Bypassed: the input is recorded.
- A cancelled recording and one cut off by new audio settings change nothing.
- The recorded sample comes back from the saved project with its length and
  name.
- On the page: REC only in Sample mode, inside the display, overlapping no
  other control; REC starts, shows STOP and dims the other RECs; STOP makes
  the sample; a silent take keeps the old sample and shows the reason; without
  audio callbacks a stopped recording still ends after 250 ms.
- CPU was not measured.

Screenshot (left: recording; right: the result):
`docs/evidence/synth-input-capture-20261203/recording-and-result.png`.
