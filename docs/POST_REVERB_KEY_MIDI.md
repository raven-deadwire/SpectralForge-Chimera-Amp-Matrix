# POST reverb key from MIDI

The notes played on the plugin's MIDI input can give the reverb's key, in
place of ROOT and SCALE. Off, the default, the key is its root and scale as
in `docs/POST_REVERB_KEY.md`.

## The control

| Parameter | ID (slot 1) | Range | Default | What it does |
|---|---|---|---|---|
| Reverb key from MIDI | `reverbkeymidi` | off / on | off | The notes last played ring, in place of the root and scale. |

Slots 2 to 4 have the same under `slot2_`, `slot3_` and `slot4_`.

## Which notes

The plugin keeps the notes last played as twelve pitch classes; the octave
a note is played in does not matter.

- A note played with none held starts the set again.
- Notes added while one is held join it, so a chord can be played one note
  at a time.
- When all are let go the set stays.
- Until a note has been played, the key is its root and scale.

The set is one for the plugin: every slot whose switch is on follows it. It
is taken at the start of each block, as the SYNTH's notes are. It is not
saved with the project: after loading, the key is its root and scale until
a note is played.

AMOUNT, TUNE and RING act as before. The level is kept for any number of
notes, from one to twelve: the allowance for overlapping resonators now goes
by how many notes there are to the octave (`Source/ReverbControls.h`). For
scales of seven and of five it is what it was.

## Compatibility

- **Parameters.** 4 parameters appended after every earlier one, at version
  hint 52, slot 1 first. No released parameter moves.
- **Sound.** With the switch off the notes are not read, and the key for a
  root and scale is computed as before.
- **Projects.** A project saved before this change opens with the switch off.

## The ALL window

FROM MIDI is a switch at the end of the KEY tab. Once it is on and a note
has been played, ROOT and SCALE are greyed and their tooltip names the notes
that ring.

## Verification (Linux)

- **`ChimeraReverbControlsDSPTests --key-midi`** (new): the note set as
  described above; the overlap allowance unchanged for seven and five notes,
  falling with RING and growing with the notes; in five models A, C sharp
  and E played ring at least 12 dB over B and A sharp, which were not; the
  root and scale are not read then, sample for sample; before a note, and
  with the switch off, the render is the root and scale's, sample for
  sample; the level stays within 7 dB for one note, three and twelve; the
  notes changing under loud noise stays finite and bounded in every model.
- **`ChimeraSignalOrderTests`** (one new case): the bank of 4 switches at
  version 52; MIDI notes sent to the processor are kept as described and
  reach the reverb; off, before a note, and in a switched-off slot nothing
  changes, bit for bit; saving, loading and an older project.
- **`ChimeraUITests`**: FROM MIDI writes its parameter; ROOT and SCALE are
  greyed, and name the notes, only once it is on and a note has been played.

Measured on the module with noise (A, C sharp and E played, RING 0.8,
against the plain reverb):

| Model | Played | Not played | Level: one note / three / twelve |
|---|---|---|---|
| Room | +15.3 dB | -7.8 dB | -4.3 / -2.6 / -3.2 dB |
| Hall | +15.1 dB | -11.7 dB | -1.7 / -0.1 / -0.3 dB |
| Spring | +15.0 dB | -15.2 dB | +0.5 / +0.7 / +1.8 dB |
| Hall Prime | +15.6 dB | -15.5 dB | +1.4 / +3.3 / +3.1 dB |
| Void Space | +15.3 dB | -16.0 dB | +4.3 / +4.4 / +6.7 dB |

## Not in this change

- Finding the key from the playing itself.
- A MIDI channel filter: notes on every channel count, and they also play
  the SYNTH when it is on. Each channel holds its own notes: the same note
  on two channels is held until both let it go, and all-notes-off or
  all-sound-off on one channel lets go that channel's notes only.
- A picture of the notes that ring.

## Not yet validated

No listening test. Not run in a host: how a host routes MIDI to an effect
differs from host to host and was not tried. The resonators are retuned at
once when the set changes, checked to stay bounded and not to be free of
clicks. In the darkest model twelve notes raise the reverb by 6.7 dB. Not
run on macOS or Windows yet.
