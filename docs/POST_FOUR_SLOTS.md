# POST: four slots per section, add an effect anywhere

Status: implemented on the `claude/post-four-slots` branch, stacked on the
CREATIVE page (`claude/creative-page`). Measured by `ChimeraSignalOrderTests`
on Linux. Not heard through a real instrument yet, and not checked in a DAW.

## Why

The owner's brief for POST: a new effect can be inserted anywhere in the
rack, and more than two of a kind can be stacked. The second slots
(docs/POST_SECOND_SLOTS.md) gave two of each kind. The owner chose "up to four
of each kind" for this step.

## What it is

The POST page has six rack types — dynamics, preamp, EQ, modulation, delay
and reverb. Each has **four slots**. Every slot has its own model, controls,
ON switch and DSP state. Slots 2–4 start off.

The saved order still includes the four [CREATIVE](CREATIVE_PAGE.md) blocks
for a total of **28 positions**. With zero-based indices, block `b` belongs
to section `b % 7` in slot `b / 7`. ROUTING shows this order. CREATIVE
uses its saved position only when its placement is POST rack.

## Adding an effect

- **ROUTING graph:** `+ ADD POST EFFECT` opens a list of the seven kinds, with
  how many of each are in use. Choosing one switches on the next free slot of
  that kind and puts it at the end of the POST chain.
- **Insert anywhere:** right-click a POST block and choose "Insert an effect
  after this block". The new block goes right after it.
- On the POST page, `+ ADD` appends a free instance of one of the six rack
  types and brings its row into view. Add CREATIVE in ROUTING or enable a
  slot on the dedicated CREATIVE page.
- **Remove:** right-click a block of slot 2-4 and choose "Remove this block".
  This switches the slot off. Its settings stay, so adding it again brings
  them back.
- **Limit:** four of each kind. The menu greys out a kind that is full.

Adding is two ordinary edits: one order change (one undo step in the order
history), then the slot's ON switch. The block is placed before it is switched
on, so it never sounds at its old position.

## ROUTING graph

- Slot 1 blocks are always drawn. A block of slot 2-4 is drawn **only while it
  is on**. This is a change from 1.5, where a bypassed "DELAY 2" was drawn.
  The chain now shows what is in use.
- Drag, the placement menu and Alt + arrows work on the drawn blocks. Earlier /
  later step over unused slots, and the menu numbers positions by drawn block.
- Up to 27 blocks in the lower area use nine 108-wide columns, as before. With
  more, the columns get narrower so three rows always hold everything (tested
  with all 28 POST blocks on: no overlap, nothing outside 1140 x 700).

## POST page

Each rack type keeps its first row even when bypassed. Every extra instance
appears as a separate row while in use. For example, DELAY and DELAY 2 can
occupy different positions and both remain editable. Bypassing DELAY 2
hides its row and preserves its settings. There are no numbered slot
buttons on a rack. The four CREATIVE slot tabs live on the CREATIVE page.

Four full 98 px rows fit at once. Use UP, DOWN or the wheel over the
background to scroll through 6–24 rows. GO TO RACK brings a specific row
into view without changing the audio. Drag its left grip to reorder it.
Hold at the top or bottom edge to reach another part of the rack.

## POST routing

SERIAL runs the full order in sequence. PARALLEL sends the same POST input
to two chains. Pick the last rack of chain A in **A ENDS AT**. Chain B
runs the rest of the order. Each chain processes its units in sequence,
then the slider blends their outputs before Final EQ. Double-click the
slider for an even mix.

Version hint 56 appends three global parameters after the version 55 bank.
Older projects open in SERIAL with their order and placements intact.

| Parameter | Default | Automation | Meaning |
|---|---|---|---|
| `postParallel` | Off | No | Off runs SERIAL. On runs PARALLEL. |
| `postSplit` | 4 | No | Number of positions assigned to A in the full saved order, from 1 to 27. |
| `postBlend` | 0.5 | Yes | Fraction of B from 0 to 1. A contributes the remaining fraction. Changes are smoothed over 20 ms. |

The menu lists racks in display order. The split counts all 28 saved
positions, including unused slots and CREATIVE. For example, choosing DELAY
in the default order leaves CREATIVE and REVERB in B when CREATIVE uses
POST placement. Hiding an extra slot leaves the boundary in place. Moving
a block across that boundary changes its chain.

Mode and active split changes use the same 5 ms fade as reordering. Each
chain receives the other chain's preamp latency as compensation before
mixing, keeping the reported latency equal to SERIAL for the same preamps.

## Parameters and compatibility

- **Version hint 37:** 582 parameters appended at the very end, after the
  CREATIVE page bank (hint 36).
  1. `orderPost15`-`orderPost28`. Not automatable, defaults 14-27.
  2. For slot 3, then slot 4: the same copy of every POST parameter as slot 2,
     with the prefix `slot3_` / `slot4_`, followed by that slot's CREATIVE
     page parameters. 284 parameters per slot.
- The version 37 bank brought the total to 7150 parameters at that stage.
- No released parameter ID was renamed, renumbered or removed.
- **One range change:** `orderPost1`-`orderPost14` (not automatable) accept a
  block number 0-27 instead of 0-13. Stored values keep their meaning. A
  project that places a slot 3 / 4 block among the first 14 positions, opened
  in 1.5, has an invalid order there and loads 1.5's default order.
- **Older projects** have no `slot3_` / `slot4_` values and no
  `orderPost15`-`28`. They load with slots 3 and 4 off, after everything else,
  and sound the same (tested: a 1.5 project with DELAY 2 moved and on is
  bit-identical).
- Slots 3 and 4 start with the Laser on Pitch dive, like any new slot. The
  "older project keeps the filter sweep" rule applies to slots 1 and 2 only,
  because only those existed before the CREATIVE page.

## Audio

- The processor runs four POST racks and four CREATIVE instances, interleaved
  block by block in the 28-block order.
- A slot that is off is skipped: no cost, no latency, signal untouched
  (tested sample-exact with slots 3 / 4 moved and their settings changed).
- **Latency:** each extra preamp adds its own latency only while it runs
  (tested: 42, 48, 54, 60 samples with 0-3 extra preamps at 48 kHz). The
  change happens at the same 5 ms silent switch as an order change.
- A keyed POST dynamics block hears the key delayed by each preamp ahead of
  it in the same chain (0 to 4).
- **CPU:** a slot that is on costs about as much as its slot 1 counterpart,
  so fourteen more blocks all on is a real load. Measured by
  `ChimeraWholeProductTests` on a shared Linux machine whose speed varies
  (one run, Matrix, OVERSAMPLING 4x, every module on with random settings):
  - 48 kHz / 64: about 84 % of one core with all four slots, about 70 % with
    slots 1 and 2 only.
  - 96 kHz / 128: 181-197 % with all four slots, 116-134 % with slots 1 and 2.
  - The suite's CPU gates (real time at 48 kHz, appended modules under three
    quarters of a core at 96 kHz) still apply to slots 1 and 2. The four-slot
    case is printed, not gated: it would not pass the 96 kHz budget.
- **Idle floor:** the released reverbs keep an idle floor near -114 dBFS
  (measured alone in slot 1, unchanged by this work). Several racks of gain
  after a reverb can lift it. The whole-product decay check therefore runs
  with slots 3 and 4 off; with them on it checks finite output under the
  limiter ceiling.
- **Memory and load time:** two more racks are prepared with the plugin. This
  was not measured.

## Not done

- Order presets order the sections; slots 2-4 follow in the same section
  order.
- No factory preset uses slots 3 or 4.
- DE / KO manual text is not written.
- DAW checks remain open for the parameter list, automation and latency
  compensation when extra preamps switch.

## Measurements

From `ChimeraSignalOrderTests` on Linux (x86-64), this branch.

- Bank: 582 parameters at version 37 (14 order slots, 284 per slot), each with
  slot 2's range, default and automation flag.
- Four delays in series (300 / 120 / 200 / 60 ms): each slot adds its own echo.
- Unused slots 3 / 4, moved and re-set: largest sample difference 0.
- 1.5 project: largest sample difference 0 against the untouched project.
- Add: the next free slot, right after the chosen block; a fifth of a kind is
  refused; graph commands skip unused slots.
