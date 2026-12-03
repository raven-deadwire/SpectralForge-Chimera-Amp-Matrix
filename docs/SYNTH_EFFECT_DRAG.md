# SYNTH: dragging an effect to its place in the rack

Status: implemented on the `claude/synth-fx-drag` branch, after
1.6.0-beta.1 (that release does not have it). Checked by `ChimeraSynthTests`
on Linux and by one screenshot. Nobody has dragged a panel with a mouse in a
DAW, and it was not tried on Windows or macOS.

## Why

The rack's order could be changed one place at a time with the two arrows in
each panel's header (docs/SYNTH_EFFECT_ORDER.md). Moving an effect from one
end to the other took four clicks and four dips of the synth's output. A drag
does it in one move.

## What it does

- Each effect panel has a dotted grip in its header, between the effect's
  switch and the arrows.
- Press the grip and drag sideways:
  - the dragged panel is tinted;
  - the panel under the pointer is outlined, with a bar on the side where the
    dragged effect will stand (left when it moves earlier, right when later).
- Release over a panel: the effect takes that place, and the effects between
  shift by one. The other effects keep their order.
- Release on the effect's own place, or more than 24 pixels away from the
  rack: nothing changes.
- Leaving the rack view (FX off, PRESETS) during a drag ends it without a
  change.
- The arrows work as before.

## Parameters and compatibility

- No new parameter. A drop writes `synthFxOrder` once, as one host gesture
  (one undo step in a host that records gestures). A drop that changes
  nothing writes nothing.
- The sound of a change of order is as before: one dip of about 10 ms when
  two or more effects are sounding.
- Presets, projects and A/B slots hold the order as before.

## Not done

- The panels do not slide while dragging; only the marker shows the place.
- No Escape key to cancel; release away from the rack instead.
- No keyboard way to drag; the arrows are the keyboard and screen-reader way.
- No dragging by touch was tried.
- Still one of each effect, and no effect is a modulation target.

## Checks

From `ChimeraSynthTests` on Linux (x86-64), this branch.

- Every panel has a grip of at least 12 by 8 pixels that overlaps no other
  control in its header.
- A point in a panel names that panel's place; a point above the rack or far
  to its left names none.
- Chorus dragged from the second place to the last: order {Phaser, EQ,
  Delay, Reverb, Chorus}; two gesture calls and one value change at the
  host; the panels and the arrows follow. Dragging over panels before the
  release changes nothing.
- Reverb dragged from the fourth place to the first: it leads, the others
  keep their order.
- A release on the same place, and one outside the rack: no gesture and no
  change.
- A drag ends when the rack view is left, and none starts while it is hidden.
- Mouse events sent to the grip component itself (press, drag, release) move
  the phaser to the last place.

Screenshot (chorus held over the reverb's place, 150 %):
`docs/evidence/synth-effect-drag-20261201/synth-rack-drag.png`.
