# POST reverb key found from the playing

The reverb of every POST slot can find the key of what is played into it,
and ring in that key in place of the one set with ROOT and SCALE. With the
switch off, the default, the reverb renders as it did. On top of
`docs/POST_REVERB_KEY.md` and `docs/POST_REVERB_KEY_MIDI.md`.

## The control

| Parameter | ID (slot 1) | Range | Default | What it does |
|---|---|---|---|---|
| Reverb key auto | `reverbkeyauto` | off / on | off | The key heard stands in for ROOT and SCALE once one is found. |

Slots 2 to 4 have the same one under `slot2_`, `slot3_` and `slot4_`.

- The key found is a major or a minor key. The other three scales are set
  by hand only.
- Until a key is found, and after the switch goes off, ROOT and SCALE are
  in use.
- With FROM MIDI on and notes played, those notes are the key and the key
  found is not used. It is still found and shown.
- AMOUNT, TUNE and RING act as before. At no AMOUNT the key does nothing,
  found or not.

## How it works

What the slot's reverb hears is brought down to about 11 kHz and passed
through 60 resonators, one for each semitone from A0 (27.5 Hz) to G sharp 5.
The lowest octave, A0 to G sharp 1, is there for a bass: its low E, a
five-string's low B and a low A are heard by their fundamentals. Their
energies are summed by note name and fall off over four seconds, so the last
few seconds of playing count most.

Four times a second the twelve energies are compared with the profiles of
the 24 major and minor keys (Krumhansl and Kessler's), and the best match is
taken. The key changes only when:

- at least a second of playing has been heard,
- the same key has come out best three times running, and
- once a key is held, the new one leads the next best by a margin.

Silence teaches it nothing: below about -90 dB the energies are left as they
are, so the key found stays through a pause.

The finder runs only while the switch and the slot are on. Switching it off
forgets what was heard. The plugin's latency does not change.

## Compatibility

- **Parameters.** 4 parameters appended after every earlier one, at version
  hint 53, slot 1 first. No released parameter moves.
- **Sound.** With the switch off the finder is not run and the reverb takes
  the path it took before.
- **Projects.** A project saved before this change opens with the switch
  off. The key found is not saved: it is found again from the playing.

## The ALL window

In the KEY tab, **AUTO** follows FROM MIDI. Under the row a line reads
`AUTO: listening for the key` until a key is found, then the key, as
`AUTO: A minor`. ROOT and SCALE are greyed once a key is found, and their
tooltip names it.

## Verification (Linux)

- **`ChimeraReverbControlsDSPTests --key-auto`** (new): the finder names all
  24 major and minor progressions of synthetic notes; it finds nothing in
  silence, in half a second of playing or in equal energy on every note; it
  keeps its key through silence and follows a change of key; on the reverb,
  the key found is the one that rings.
- **`ChimeraSignalOrderTests`** (one new case): the bank of 4 parameters at
  version 53; no key is found at the start; A major is found through the
  processor from notes played into it, and only with AUTO on; the output
  stays finite; saving, loading and an older project.
- **`ChimeraUITests`**: AUTO is in the KEY tab and writes its parameter; the
  line is empty with AUTO off and says it is listening with AUTO on and no
  key found, with ROOT still in use; the tab shows its seven controls
  without overlap.

The line showing a found key, and ROOT and SCALE greyed by it, were not
reached in the UI test: its processor is not played long enough to find one.

## Not in this change

- Scales other than major and minor, and keys in a tuning other than A at
  440 Hz: TUNE moves the reverb's notes, not what the finder listens for.
- A way to hold the key found, or to write it into ROOT and SCALE.
- Auto Set does not set this control. Factory presets do not use it.

## Not yet validated

No listening test, and no test on a recording of an instrument: every check
is on synthetic notes. A key and its relative (C major and A minor) share
their notes, and which of the two is found depends on which notes are played
most; that was not judged by ear. How it follows a real change of key in a
song was not checked. The cost of the 60 resonators was not measured. Not
run on macOS or Windows yet.
