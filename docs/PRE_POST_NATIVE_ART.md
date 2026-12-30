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

The POST window displays four complete 1140 × 98 rows at a time. Dynamics,
preamp, EQ, modulation, delay and reverb each have a permanent first row.
Each additional instance in use has its own row in signal order, giving
6–24 rows without numbered slot buttons. UP and DOWN scroll by one row.
GO TO RACK jumps to a unit. The header also controls [serial and parallel
routing](POST_FOUR_SLOTS.md#post-routing). CREATIVE has its own page and
remains available in ROUTING.

All 39 POST units share a horizontal chassis with four recessed fasteners per side.
Console VCA, Discrete Lift and Console Four print the former plate colour
directly on the panel in both the main rack and ALL.
The nameplate, control groups and live meter change position with the model.
The compact row follows the instrument layout so the primary controls
remain easy to find when moving to ALL. Where the original device has
two concentric pots or several rows, the overview separates the controls
horizontally. The 18 outboard units and 21 modulation, delay and reverb
units use two enclosure sizes in ALL.

FET Limiter places its input and output dials to the left of a wide,
illuminated gauge. Optical Level puts the meter between the controls.
Blue Channel has separate mic and instrument sections, a needle and a
level ladder. Orbit 201 uses a moving coil, while Vector 229 combines
a delay readout and a digital level display. Switching models preserves
the parameter IDs and the saved values in each bank.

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
The meters use the existing signal for each row's own instance. The outboard banks
can display gain reduction, input or output, according to the selected
mode. Numeric captions identify the units. A needle, LED strip or pair of
signal and peak lamps can represent that same signal. Modulation, delay
and reverb use the module level in dBFS. Readouts for delay time and
reverb decay follow their controls, including tempo sync and SIZE mode.
The instruments are visual references without physical calibration.

The main rows share `Source/PostStripLayout.h`, `Source/PostStripMeter.h`
and `Source/PostRackSurface.h`. The mounting geometry lives in
`Source/PostRackChassis.h`. The expanded layouts and meter graphics are
in `Source/PostOutboardFaces.h`, `Source/PostOutboardMeters.h` and the
`Source/PostMotion*.h` headers. Run `ChimeraUITests out --post-rack-only`
to check the rack geometry, meter response and native callbacks.

## Archived artwork workflow

The following notes describe the older raster asset set retained in the
repository. Current rack previews and ALL controls use the drawings above.

This draft replaces the 12 procedural PRE pedal bodies and 18 procedural POST rack faces in the approved 1.6 source. The PRE part keeps its existing photographic treatments, 440 × 748 silhouettes, and byte-identical masks. The POST part uses 18 distinct new decorative hardware modules and bespoke front-plate finishes, packed as 1300 × 360 RGBA assets at the existing production filenames. No sound, model IDs, or knob hit targets change.

The older 2290, RE-201 and Memory faces are composition examples only. No existing rack bitmap or hardware crop is read by the POST generator. New modules occupy only the non-stretched left bay (under 36% of image width). Live JUCE meters, labels, knobs and switches remain independent of the images; the compact rack places the meter beside the decorative hardware. The right-hand material is deliberately unoccupied. Treat the artwork contact sheet as asset evidence only, not a native screenshot.

- Regenerate PRE with `Tools/generate_pre_pedal_photo_materials.py`. Regenerate POST with `python Tools/generate_post_photographic_fascias.py --source-art PATH_TO_ORIGINAL_POST_SOURCE`. The source package includes three original atlases and the Polar Press replacement insert. Verify the source and output hashes with the recorded manifest.
- Inspect PRE board and detail views and both POST compact and ALL views. Check the meters on Polar Press / Thrust Bus / Diode Bridge and contrast on Clear Line / Air Band. Verify actual meters with signal separately from static snapshots.
