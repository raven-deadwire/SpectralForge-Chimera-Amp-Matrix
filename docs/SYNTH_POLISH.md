# SYNTH: undo for a preset load, the reported tail, A/B and the preset name

Status: implemented on the `claude/synth-polish` branch, stacked on
`claude/synth-preset-tables`. Measured by `ChimeraSynthTests` on Linux. Not
tried in a DAW (the tail report in particular is only read back from the
plugin, not watched in a host), and not on Windows or macOS.

## Why

Three things the earlier steps listed under "Not done".

## UNDO LOAD

- Loading a preset replaced the settings, and since presets carry imported
  wavetables it can replace an oscillator's table too, with no way back.
- The preset browser now has **UNDO LOAD** beside OPEN FOLDER. It returns to
  what was there just before the last preset was loaded:
  - every setting a preset holds;
  - each oscillator's imported table (an oscillator that had none has none
    again);
  - the name of the preset that was loaded then, with its `*` if it had been
    edited.
- It is one step. After it, or before any load, the button is dimmed.
- Previous / next and the factory presets count as loads too: UNDO LOAD goes
  back one of them.
- Each setting that changes is one host gesture, as with a load.
- It is not the host's undo and is not saved with the project: closing the
  plugin window forgets it.

## The tail the host is told

- The plugin now adds the synth's own ring-out to the tail length it
  reports, while SYNTH is on:
  - the amp envelope's release;
  - the delay, when on: its time multiplied by the repeats it takes to fall
    60 dB at the feedback set, at most 60 s. In time with the tempo, the last
    tempo the host gave is used (120 BPM before any);
  - the reverb, when on: its DECAY.
- With SYNTH off nothing is added.
- A host that stops calling the plugin once its input is silent should now
  wait for these. Whether a given host does was not tried.

## The preset name and A/B

- The loaded preset's name is part of each A/B slot. This was built in the
  preset step but not tested. It is tested now: A keeps its preset and B its
  own across switches, and a slot that was not edited shows no `*`.
- No code changed for this.

## Parameters and compatibility

- No parameter was added or changed.
- A project sounds as before. Only the tail length reported to the host
  changes, and only while SYNTH is on.

## Not done

- UNDO LOAD is one step, with no redo.
- No warning before a preset replaces an imported table (UNDO LOAD is the
  way back).
- Dropping a wavetable file on an oscillator still loads it as a sample.
- The reported tail does not follow the reverb or delay of the POST rack any
  differently than before.
- DE / KO manual text is not written.

## Measurements

From `ChimeraSynthTests` on Linux (x86-64), this branch.

- Reported tail, added by the synth: on with a 0.3 s release 0.300 s; delay
  500 ms at 50 % feedback 4.983 s (ten repeats to -60 dB); 1/8 at 120 BPM
  2.491 s; 2 s at 95 % 60 s (held there); reverb at 3 s 3.000 s. Synth off
  with delay and reverb on: 0.
- UNDO LOAD on the page: a five-frame table in oscillator B, the cutoff at
  1111 Hz and an edited preset; a preset with a three-frame table loaded;
  UNDO LOAD: the same five-frame table object back, 1111 Hz, the delay on,
  the oscillator's switch on, the earlier preset's name with its `*`. Two
  gesture messages per parameter changed. A second UNDO LOAD changed
  nothing. From an oscillator without a table: none afterwards.
- A/B: "My Bass" loaded in A; B first shows "My Bass" (it starts as a copy);
  "Seidr Dynamic" loaded in B; back in A "My Bass", not edited; back in B
  "Seidr Dynamic".
