# PRE and POST panels

## Studio board

The 1180 × 780 editor reserves 1180 × 662 for PRE. At 100% the five columns
normally use 200 × 242 cells. A rocker reserves the opposite cell when it
is free. A single wide rocker gets a 310 × 530 bay. More wide rockers
share the available width. The case is fitted proportionally inside the bay.
Older projects with two devices in one column retain both devices.
Use DETAIL to edit narrow faders or small legends. On Red Arc, sweep the bow
treadle or move the unit by its ribbed grip. All 21 interval targets follow
the same geometry as their lights, including in a dense session.

Multi Comp places COMP and GAIN across the top, with SENS and BAL
either side of the MODE switch. The curved blue bands stay below the
controls. Power Wah retains its block lettering and the tiger booster
has a brush-drawn 三參 mark. The remaining 49 PRE faces and 37 POST
faces use 80 vector wordmarks in `Source/EffectLettering.inc`. Six
effects in both sections share their outlines. The selector and knob
legends remain plain text. Each outline is keyed by the display name,
so a rename gets a readable fallback until new lettering is supplied.

## POST rack

Each of the six 1140 × 64 rows has four independent slots. The name,
live meter and primary controls occupy a single metal panel between
two mounting brackets. ALL opens the full control bank. All 39 faces
use the same rack design, including the four recessed mounting screws.
Within each bank the nameplate and mounting locations stay fixed when
switching models. The two bank sizes allow for different control counts.

| Family | Models | In ALL |
| --- | ---: | --- |
| Bus compressor | 6 | Linked channels share a control bank. The first slot also shows the live spectrum. |
| Preamp | 6 | The nameplate, meters and controls sit across a horizontal panel. |
| EQ | 6 | Controls are grouped by band. Separate dials expose the concentric parameters. |
| Modulation | 9 | The rack power switch and the header share the same parameter. |
| Delay | 6 | TIME follows the tempo while SYNC is active. |
| Reverb | 6 | The main panel stays visible above SHAPE, CHARACTER and KEY. Both Hall units have red readouts. Hall 224 has six vertical faders. |

The existing banks determine the DSP, parameter order, ranges and control
count. Unconnected controls remain disabled.

Drag a dial or fader to reveal the value. Double-click it or use F2 for
numeric entry. Clicking a stepped selector opens its existing menu. Input
trim and output level remain accessible beneath all 18 outboard panels.
The needle is a relative indication derived from the live processor meter.
Read the number and units beside it.

The outboard drawings and motion layouts live in `Source/PostOutboardFaces.h`
and `Source/PostMotionFaces.h`. The common chassis is in
`Source/PostRackChassis.h`. The overview is in
`Source/PostRackSurface.h`. Check native callbacks and geometry with
`ChimeraUITests out --post-rack-only`. Run `--pre-studio-only` for the board.

## Archived artwork workflow

The following notes describe the older raster asset set retained in the
repository. Current rack previews and ALL controls use the drawings above.

This draft replaces the 12 procedural PRE pedal bodies and 18 procedural POST rack faces in the approved 1.6 source. The PRE part keeps its existing photographic treatments, 440 × 748 silhouettes, and byte-identical masks. The POST part uses 18 distinct new decorative hardware modules and bespoke front-plate finishes, packed as 1300 × 360 RGBA assets at the existing production filenames. No sound, model IDs, or knob hit targets change.

The older 2290, RE-201 and Memory faces are composition examples only. No existing rack bitmap or hardware crop is read by the POST generator. New modules occupy only the non-stretched left bay (under 36% of image width). Live JUCE meters, labels, knobs and switches remain independent of the images; the compact rack places the meter beside the decorative hardware. The right-hand material is deliberately unoccupied. Treat the artwork contact sheet as asset evidence only, not a native screenshot.

- Regenerate PRE with `Tools/generate_pre_pedal_photo_materials.py`. Regenerate POST with `python Tools/generate_post_photographic_fascias.py --source-art PATH_TO_ORIGINAL_POST_SOURCE`. The source package includes three original atlases and the Polar Press replacement insert. Verify the source and output hashes with the recorded manifest.
- Inspect PRE board and detail views and both POST compact and ALL views. Check the meters on Polar Press / Thrust Bus / Diode Bridge and contrast on Clear Line / Air Band. Verify actual meters with signal separately from static snapshots.
