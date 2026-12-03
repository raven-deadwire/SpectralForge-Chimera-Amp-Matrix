# PRE / POST artwork review

This draft replaces the 12 procedural PRE pedal bodies and 18 procedural POST rack faces in the approved 1.6 source. The PRE part keeps its existing photographic treatments, 440 × 748 silhouettes, and byte-identical masks. The POST part uses 18 distinct new decorative hardware modules and bespoke front-plate finishes, packed as 1300 × 360 RGBA assets at the existing production filenames. No sound, model IDs, or knob hit targets change.

The older 2290, RE-201 and Memory faces are composition examples only. No existing rack bitmap or hardware crop is read by the POST generator. New modules occupy only the non-stretched left bay (under 36% of image width). Live JUCE meters, labels, knobs and switches remain independent of the images; the compact rack places the meter beside the decorative hardware. The right-hand material is deliberately unoccupied. Treat the artwork contact sheet as asset evidence only, not a native screenshot.

- Regenerate PRE with `Tools/generate_pre_pedal_photo_materials.py`. Regenerate POST with `python Tools/generate_post_photographic_fascias.py --source-art PATH_TO_ORIGINAL_POST_SOURCE`. The source package includes three original atlases and the Polar Press replacement insert. Verify the source and output hashes with the recorded manifest.
- Inspect PRE board and detail views and both POST compact and ALL views. Check the meters on Polar Press / Thrust Bus / Diode Bridge and contrast on Clear Line / Air Band. Verify actual meters with signal separately from static snapshots.
- The native Linux capture workflow exercises six compact rack selections. It is not a real-host or release validation.
