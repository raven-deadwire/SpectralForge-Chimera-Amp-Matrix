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

## POST rack

The six 1140 × 64 rows have four independent slots each. The miniature
identifies the device. Use the controls to its right or open ALL. Changes
to the visible order of the controls leave the parameter order intact.

| Family | Models | In ALL |
| --- | ---: | --- |
| Bus compressor | 6 | One control bank for linked channels. The first slot also shows the live spectrum. |
| Preamp | 6 | Narrow modules, half-rack units and horizontal chassis. |
| EQ | 6 | Vertical channel controls or horizontal band groups. Concentric controls are separated for editing. |
| Modulation | 9 | Pedals, cabinet and rack controls. The switch on the unit and the header share the same parameter. |
| Delay | 6 | TIME follows the tempo while SYNC is active. |
| Reverb | 6 | The main panel stays visible above SHAPE, CHARACTER and KEY. Hall 224 has six vertical faders. |

The drawings use model-specific proportions scaled to the available area.
They are visual references. The DSP, parameter ranges and number of controls
continue to come from the existing banks. Extra controls without a matching
physical position use a separate strip. Unconnected hardware controls remain
disabled. Jack sockets, ventilation and printed keys without a matching
parameter are decorative. No additional routing or processing is implied.

Drag a dial or fader to reveal the value. Double-click it or use F2 for
numeric entry. Clicking a stepped selector opens its existing menu. Input
trim and output level remain accessible beneath all 18 outboard panels.
The needle is a relative indication derived from the live processor meter.
Read the number and units beside it. The miniature carries no live meter.

The outboard drawings and motion layouts live in `Source/PostOutboardFaces.h`
and `Source/PostMotionFaces.h`. The shared overview is in
`Source/PostRackSurface.h`. Check native callbacks and geometry with
`ChimeraUITests out --post-rack-only`. Run `--pre-studio-only` for the board.

## Archived artwork workflow

The following notes describe the older raster asset set retained in the
repository. Current rack previews and ALL controls use the drawings above.

This draft replaces the 12 procedural PRE pedal bodies and 18 procedural POST rack faces in the approved 1.6 source. The PRE part keeps its existing photographic treatments, 440 × 748 silhouettes, and byte-identical masks. The POST part uses 18 distinct new decorative hardware modules and bespoke front-plate finishes, packed as 1300 × 360 RGBA assets at the existing production filenames. No sound, model IDs, or knob hit targets change.

The older 2290, RE-201 and Memory faces are composition examples only. No existing rack bitmap or hardware crop is read by the POST generator. New modules occupy only the non-stretched left bay (under 36% of image width). Live JUCE meters, labels, knobs and switches remain independent of the images; the compact rack places the meter beside the decorative hardware. The right-hand material is deliberately unoccupied. Treat the artwork contact sheet as asset evidence only, not a native screenshot.

- Regenerate PRE with `Tools/generate_pre_pedal_photo_materials.py`. Regenerate POST with `python Tools/generate_post_photographic_fascias.py --source-art PATH_TO_ORIGINAL_POST_SOURCE`. The source package includes three original atlases and the Polar Press replacement insert. Verify the source and output hashes with the recorded manifest.
- Inspect PRE board and detail views and both POST compact and ALL views. Check the meters on Polar Press / Thrust Bus / Diode Bridge and contrast on Clear Line / Air Band. Verify actual meters with signal separately from static snapshots.
