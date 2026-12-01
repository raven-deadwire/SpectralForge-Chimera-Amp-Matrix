# 1.6.0-beta.1 candidate

> **Not published.** This record is the state at preparation. It is completed
> after publication.

## Owner instructions (Asia/Seoul)

- **2026-11-30 / 12-01:** after the SYNTH work was merged, the owner wrote
  "홈페이지에도 배포해". Told that the public 1.5.0-beta.1 build does not
  contain that work and offered three meanings (describe it as in
  development, publish a new beta, update the manual only), the owner chose
  **a new beta release** ("새 베타 릴리스로 공개").
- **Version:** 1.6.0-beta.1 (chosen over 1.5.1-beta.1).
- **Expiry:** offered "keep 2027-05-31" or another date, the owner chose
  another date, and then "날짜는 니가 추천한 날짜로": **2027-08-31 23:59 KST**,
  the date that had been given as the example.
- **Scope:** main plus the factory preset loudness change (#384). While the
  preparation waited for CI, the owner's account merged #382 (more of the
  POST reverb) into main on 2026-12-01 01:20 UTC. A release is published
  only from main, so #382 is in the release; the notes were extended for
  it before this preparation was merged. Dragging
  the effect rack and capturing the guitar input are left for a later
  release.
- **Conditions:** the same as 1.5.0-beta.1 ("1.5.0과 동일"): publication with
  the validation gaps disclosed and accepted by the owner; no signing,
  notarization or AAX; the receipt PR merged without waiting for its own
  build; the homepage updated for version, download links and expiry only.

Preparation is authorized. Publication needs the exact-source qualification
and the receipt (`Validation/weekly-publication-policy.json`,
`OWNER_ACCEPTED_BETA_WITH_VALIDATION_GAPS`) bound to the 1.6.0-beta.1 source.
The 1.5.0-beta.1 authorization and receipt do not carry over. No failed or
unexecuted check is promoted to PASS.

**License period:** 2027-08-31 23:59 KST (`2027-08-31T14:59:00Z`, Unix
`1819724340`). A verified tester code lifts the expiry with no end date; the
tester secret is unchanged.

## Source

- **Preparation branch:** `claude/release-1.6.0-beta.1`, from main `cbd955f`
  (after #381), with main `da41922` (#384, #382) merged in.
- **Product source:** main after this preparation and #384 are merged. The
  SHA is recorded here after the exact-source runs.
- **Identity:** `VERSION` 1.6.0, `RELEASE_CHANNEL` beta.1,
  `Validation/beta-lifecycle-policy.json` 1.6.0-beta.1.
- **Release scope:** `Validation/release-policy.json` `release_scope` records
  the 1.6.0-beta.1 preparation authorization (profile `beta_1_3`, the two
  transpose deferrals kept).

## What is in it since 1.5.0-beta.1

Product changes (main `95a215e`..`da41922`):

| Area | PRs | Appended parameters (version hint) |
| --- | --- | --- |
| CREATIVE page | #360 | 44 (36) |
| POST four slots | #361 | 582 (37) |
| SYNTH | #362–#367, #376–#380, #384 | 9 (38), 13 (39), 48 (40), 22 (41), 3 (42), 1 (50) |
| POST reverb | #369, #373, #375, #382 | 20 (43), 12 (44), 4 (45), 16 (46), 12 (47), 8 (48), 20 (49), 68 (51), 4 (52), 4 (53) |
| Opt-in AAX installer flavour | #357 | none; not built for this release |

Tests, documents and records only: #354, #355, #356, #368, #370, #371, #372,
#374, #381.

By the documents' counts the plugin has 7414 parameters (7150 after #361,
plus 96 SYNTH and 168 reverb); no test states this number.

The selectable model counts are unchanged (30 amp, 51 PRE, 39 POST,
9 CREATIVE, 3 SYNTH). Zap Sweep is renamed Laser Zap.

## Statements about existing projects

- A tempo-synced Gate Slicer under a playing host takes its phase from the
  song position (docs/CREATIVE_PAGE.md).
- A project that places a slot 3 or 4 block among the first 14 POST
  positions opens in 1.5 with 1.5's default order (docs/POST_FOUR_SLOTS.md).
- `orderPost1`–`14` have the range 0–27 (was 0–13).
- Every other document states that an older project sounds the same.

## Release gate

- The E1 totals required by `Validation/ci-check-map.json` are unchanged from
  1.5.0-beta.1: a local Linux run of main with this scope printed 455 amp
  controls, 204 routes, 477 isolated controls, 136 channel cases, 2410
  visibility cases and the same legacy contract (3686 entries). The map and
  `CI_CHECK_MAP_SHA256` are therefore not changed, and no new fixture is
  added.
- The gate result for the exact source is recorded here after the seven
  required workflows have run.

## Validation gaps to be disclosed

- No real DI listening; no DAW or audio-device acceptance.
- No signing, notarization or AAX.
- The new SYNTH functions, the CREATIVE page, POST slots 3 and 4 and the new
  reverb controls: automated tests only, mostly measured on Linux.
- The seventeen new SYNTH factory presets: nobody has listened to them.
- No wavetable file written by another product was tried.
- The reverb shape's host position lock was tested with a test-supplied
  position only.
- The manual covers the SYNTH additions only.
- Lifecycle P0 checks, the version shown in SETTINGS, installed packages and
  tester-code acceptance on real machines: not executed.

## After publication

To be filled in: product source SHA, the seven run IDs, the receipt PR, the
publisher runs, the release URL and time, the homepage commit and the
download checks.
