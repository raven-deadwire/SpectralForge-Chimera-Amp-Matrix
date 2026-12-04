# Complete amplifier head artwork

`head-shell-00.png` through `head-shell-25.png` are AI-created **production source
art**, generated with the built-in ImageGen tool. They are not native UI captures
or evidence of host operation. The set covers all 26 stable catalog indices,
including the legacy, recall-only Iron Compact at index 16.

This full-object redraw supersedes the composition at
`9995669df7a0058497f214d7380534cd80ebadcb` in
[Draft PR #44](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/44).
That composition passed automated checks but was rejected in visual review:
upper corner volumes were missing and some bass heads had unnatural rear
extensions. The new artwork incorporates the roof, side walls, corners, original
handle arrangement and feet into one complete enclosure.

Each production PNG is a byte-identical copy of its final generated output, with
no post-generation cropping, resizing, repainting or alpha processing. Some final
generations used earlier generated variants as ImageGen edit references. Live
knobs, readable labels and channel state remain JUCE-rendered controls over the
blank control plates. Náströnd and Niflheimr retain their authored branding,
ornament and channel-window hardware.

The renderer applies **one uniform transform** to the complete PNG. It must not
split the roof from the front, stretch individual surfaces or synthesize extra
handles, feet or rear panels. `Source/AmpHeadShellMetadata.h` is authoritative for
the control coordinate frame, support baseline and channel-window landmarks;
the control frame is not a measurement of the physical front surface.

`provenance.json` records each model's identity reference, final output basename,
SHA-256, byte length, dimensions and measured alpha bounds. It preserves 22 final
prompts verbatim. Instructions for indices 6, 17, 24 and 25 are explicitly marked
as normalized specifications, not verbatim prompts. Requested dimensions in a
prompt are generation targets; measured output dimensions are recorded separately.

Source-art review alone does not establish native UI or Studio One acceptance.
Actual JUCE screenshots must be presented separately with their exact source
commit and CI run, including platform and capture context.

## Reference heads 26-30 (1.6)

`head-shell-26.png` through `head-shell-30.png` are **photographic artwork supplied by the product owner** on 2026-11-18. They replace the earlier procedural drawings.
- Each is the supplied 1672×941 RGBA WebP, decoded and written unchanged as PNG.
- They show original Chimera enclosures with a blank control plate and no manufacturer logo or trade dress. Northlight is a handle-less desktop unit.
- `provenance.json` records the hashes and alpha bounds. `Source/AmpHeadShellMetadata.h` holds the control frames and baselines, and `Tests/CabHeadAppearanceTests.h` holds the reviewed plates.

## Appended heads 31-36

`head-shell-31.png` through `head-shell-36.png` are **recoloured from the owner-supplied photographic shells 26-29** by `Tools/generate_expansion_head_shells.py`. They are not new photographs and not AI-generated images.
- Covering, grille cloth, control plate and piping take new colours; light, shadow, texture and the silhouette are the donor photograph's. Railspike's wood grain is drawn over the photograph's light.
- Donors: 31 from 29, 32 from 27, 33 from 28, 34 from 26, 35 from 28, 36 from 27. Each uses its donor's control frame, plate and baseline.
- The script is deterministic. `provenance.json` records each as `photographic_material_derivation` with its donor's hash.
- They await the owner's review; supplied photographs may replace them as for models 26-30.
