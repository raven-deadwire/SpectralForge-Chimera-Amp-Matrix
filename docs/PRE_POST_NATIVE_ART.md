# PRE / POST artwork review

The approved 1.6 product source had 12 explicitly procedural PRE pedal bodies and 18 procedural POST rack faceplates. This change replaces those assets only, drawing on existing photographic material in the project's own artwork. Preserve the per-model colors, production image names, PRE 440 × 748 silhouettes and byte-identical original masks, and POST 1300 × 360 RGBA faces. Live labels, knobs, switches and meters still come from JUCE. No sound, control geometry, or UI interaction changed.

- Regenerate PRE with `Tools/generate_pre_pedal_photo_materials.py` and POST with `Tools/generate_post_photographic_fascias.py`; the older flat drawing scripts are not the source for these assets.
- Check PRE on the actual board and enlarged/detail view, especially bright Para EQ and Seven EQ and the treadles. Check POST compact strips and ALL detail headers, especially the meters on Polar Press / Thrust Bus / Diode Bridge and contrast on Clear Line / Air Band. Keep the non-stretched left head and right rack-ear areas in review.
- Source images and geometry have been inspected. Candidate photographs/textures are not native UI screenshots and do not constitute real host or release validation.

The revised POST finish has a machined faceplate with mounting rails, a recessed carrier for controls and a distinct nameplate on each model. The real live meter uses a native size-aware bezel over the raster; no meter scale, values, LEDs, knobs or switches are embedded in the surface. The draft Linux capture workflow selects six representative effects and captures the real native rack. Review the actual capture before treating fit and legibility as verified.
