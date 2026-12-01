# POST reverb drawn shape

The tempo shape of every POST slot's reverb can be drawn: sixteen levels
through one pass, set in the shape display. With the switch off, the
default, the reverb renders as it did.

## The controls

| Parameter | ID (slot 1) | Range | Default | What it does |
|---|---|---|---|---|
| Reverb shape drawn | `reverbshapedrawn` | off / on | off | The drawn steps stand in for the chosen shape. |
| Reverb shape step 1 to 16 | `reverbshapestep1` to `reverbshapestep16` | 0 to 1 | 1 | The reverb's level through that sixteenth of the pass. |

Slots 2 to 4 have the same seventeen under `slot2_`, `slot3_` and `slot4_`.

- A step's level is held through its sixteenth. There is no slope between
  steps; a change of level is followed over 3 ms, as for the other shapes.
- While the shape is drawn, TYPE is not read: the drawn shape runs with TYPE
  at Off as well.
- DEPTH, CURVE and MORPH, the length in bars or seconds and the lock to the
  host's position act on a drawn shape as on a chosen one.

**Why parameters.** The steps are host parameters so that saving, A/B,
undo and automation carry them by the paths every other control uses. That
adds 68 parameters.

## Compatibility

- **Parameters.** 68 parameters appended after every earlier one, at version
  hint 51, slot 1 first. No released parameter moves.
- **Sound.** With the switch off the steps are not read.
- **Projects.** A project saved before this change opens with the switch off
  and every step at full.

## The ALL window

*Where these controls sit has since changed: see `POST_REVERB_TABS.md`.*

- **DRAW**, a switch in the top line of the shape display, turns the drawn
  shape on. TYPE is greyed while it is on.
- While it is on, a click or a drag in the display sets the step under the
  pointer to the level at its height. Each step touched in one drag is one
  gesture for the host.
- The display shows the steps as bars as they are set, and over them the
  level they give once DEPTH and CURVE have acted.
- The display's top line now reads the tempo, DRAW and the length; the
  shape's name is in the TYPE menu beside it.

## Verification (Linux)

- **`ChimeraReverbControlsDSPTests --drawn`** (new): each step is held
  through its sixteenth and repeats; in five models eight full steps and
  eight empty ones are the Chop, sample for sample, whatever TYPE says; a
  staircase of 1, 0.5, 0.25 and 0.125 gives the reverb 0.0, -6.0, -12.0 and
  -18.1 dB; DEPTH scales it; with the switch off the render is unchanged,
  sample for sample; drawn at full on every step leaves the reverb as it is.
- **`ChimeraSignalOrderTests`** (one new case): the bank of 68 parameters at
  version 51; eight steps on and eight off are the Chop through the
  processor, sample for sample; the steps do nothing with the switch off or
  in a switched-off slot; saving, loading and an older project.
- **`ChimeraUITests`**: DRAW is inside the display, switches the drawn shape
  on and off and greys TYPE; a point in the display sets the step under it,
  and does nothing while DRAW is off; the display shows the drawn steps as
  the level.

## Not in this change

- Slopes and curves between steps, more or fewer than sixteen steps, and
  shapes kept as presets.
- Setting the steps from the keyboard: they are reachable as host
  parameters, not through the display.
- Auto Set does not set these controls. Factory presets do not use them.

## Not yet validated

No listening test. Drawing was tested by handing the display points, not
with a real mouse or touch. A drag that moves fast can skip a step, which
then keeps its level. Not run in a host: how hosts show sixteen gestures
from one drag was not checked. Not run on macOS or Windows yet.
