# SYNTH and CREATIVE artwork review

This is a native VST UI artwork change, not a homepage illustration. The compact SYNTH strips still exist for narrow surfaces; each engine now also uses its own 1180 × 650 art across the whole editable panel. Dvergr is copper, Seidr is blue steel, and Mimir is graphite violet. CREATIVE retains nine distinct finish families. JUCE still draws the real controls, wave displays, sequencers, and layouts. The raster artwork contains no live control values.

Use `python3 Tools/generate_synth_creative_fascias.py` to regenerate the checked-in art from Northlight's own finish luminance, without inheriting its hue. Font requirements and output geometry are in the generator. Do not run the old flat generator to regenerate these model surfaces.

## Native editor captures

- Build `ChimeraSynthTests`, `ChimeraCreativeTests` and `ChimeraAmpMatrix_VST3` from the candidate source. For CI, use the non-public qualification build configuration.
- Set `SYNTH_PAGE_SNAPSHOT` and `CHIMERA_CREATIVE_SNAPSHOTS` to an absolute output directory and `SYNTH_PAGE_ENGINE_VARIANTS=1`. On headless Linux use a virtual X display, an isolated configuration directory and a window manager.
- Require both test binaries to pass. Compare a point below the header across the three SYNTH captures and read the actual oscillator, filter and modulation controls at 100%. Confirm four CREATIVE slot tabs and verify the selected Slicer pattern, or Laser display as appropriate.
- For the manual, use a labelled native UI example from the same reviewed build. Record source commit, OS, fixture and hashes. These are not DAW screenshots and must not be presented as an earlier shipped build. Use the manual's separate basic waveform reference for the five oscillator shapes, not the art etched into the chassis.
