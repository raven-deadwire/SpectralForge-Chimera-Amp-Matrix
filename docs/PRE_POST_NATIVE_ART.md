# PRE / POST artwork review

The approved 1.6 product source had 12 explicitly procedural PRE pedal bodies and 18 procedural POST rack faceplates. This change replaces those assets only, drawing on existing photographic material in the project's own artwork. Preserve the per-model colors, production image names, PRE 440 × 748 silhouettes and byte-identical original masks, and POST 1300 × 360 RGBA faces. Live labels, knobs, switches and meters still come from JUCE. No sound, control geometry, or UI interaction changed.

- Regenerate PRE with `Tools/generate_pre_pedal_photo_materials.py` and POST with `Tools/generate_post_photographic_fascias.py`; the older flat drawing scripts are not the source for these assets.
- Check PRE on the actual board and enlarged/detail view, especially bright Para EQ and Seven EQ and the treadles. Check POST compact strips and ALL detail headers, especially the meters on Polar Press / Thrust Bus / Diode Bridge and contrast on Clear Line / Air Band. Keep the non-stretched left head and right rack-ear areas in review.
- Source images and geometry have been inspected. Candidate photographs/textures are not native UI screenshots and do not constitute real host or release validation.


The POST revision follows Chimera's existing 2290, RE-201 and Memory rack grammar: a dense offset-left photographed hardware module, with a calm right-hand finish for live controls. Meter housings, reel windows and recessed discs are derived from the project's own established fascia artwork. These physical motifs remain stationary; the actual level is drawn just beside the left bay on the new models. The old oversized right-hand recess was removed. PRE is unchanged by this revision. The native Linux capture workflow selects six of these models and verifies the corresponding assembled rack, not a mock-up or a release build.
