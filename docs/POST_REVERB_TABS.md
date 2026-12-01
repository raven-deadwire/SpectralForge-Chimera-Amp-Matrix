# POST reverb ALL window — tabs

The reverb's ALL window had grown to five rows, 740 by 926, with the shape
display squeezed to 200 pixels beside two of them. It is now 740 by 776 and
its lower part is tabbed. Only the window changes: no parameter, no sound
and nothing in a saved project.

## The layout

Always shown:

1. DECAY, SIZE, DAMPING, MIX
2. PRE-DELAY, LOW CUT, TONE, WIDTH, FREEZE

Under them a line of three tabs, and the chosen tab's controls:

| Tab | Controls |
|---|---|
| SHAPE | the shape display across the window, with DRAW in its top line; under it TYPE, UNIT, LENGTH, SECONDS, DEPTH, CURVE, MORPH |
| CHARACTER | CONVERTER, DIRT, DRIFT, and the shimmer's AMOUNT and INTERVAL |
| KEY | AMOUNT, ROOT, SCALE, TUNE, RING |

- **The display** is about 700 pixels wide: a drawn step is 43 pixels
  across, where it was 11.
- **A mark beside a tab's name** shows that its controls are acting on the
  sound, whichever tab is open: SHAPE when a shape is chosen or drawn,
  CHARACTER when the converter, DIRT, DRIFT or the shimmer is on, KEY when
  its amount is above 0.
- **The tab last chosen** for each slot's reverb is kept while the plugin is
  loaded. It is a view of the window: it is not a parameter and is not saved
  with the project. A new instance opens on SHAPE.
- The window's height does not change with the tab. CHARACTER and KEY have
  one row and leave the space under it empty.

The small line over each control still names its group (REVERB, SHAPE,
CHARACTER, SHIMMER, KEY). The chorus and delay windows are unchanged.

This replaces the placing of the controls described under "The ALL window"
in `POST_REVERB_SHAPE_MORE.md`, `POST_REVERB_CHARACTER.md`,
`POST_REVERB_SHIMMER.md`, `POST_REVERB_KEY.md` and `POST_REVERB_DRAW.md`.

## Verification (Linux)

**`ChimeraUITests`**, on the reverb's window:
- on every tab the nine controls of the two rows are shown, the tab's own
  controls are shown and no other tab's are, the display is shown on SHAPE
  only, and nothing shown overlaps anything else shown;
- a tab shows itself as chosen;
- the KEY tab is marked while the key's amount is above 0 and not otherwise;
- every control is still reached and writes its parameter, each on its tab;
- the window shows the whole panel without scrolling.

## Not in this change

- Anything for the empty space of the CHARACTER and KEY tabs (a picture of
  the notes that ring, for one).
- Tabs from the keyboard beyond what a button gives.

## Not yet validated

Not tried by hand: the tests click the tabs and read what is shown. The
mark is a dot after the name; whether it is seen at a glance was not
judged. Not run on macOS or Windows yet.
