# 1.7.0-beta.1 candidate

> **Not published.** This record is the state at preparation. It is completed
> after publication.

## Owner instructions (Asia/Seoul)

- **2026-12-05:** the owner reported that build 8aa58d5292 (the head of
  #397, the Windows test candidate with the new panel artwork) passed
  testing in a real Windows environment, and wrote "현재 작업들 통과되면
  머지 해서 배포". Told that v1.6.0-beta.1 is already published and cannot
  be published again, the owner chose a new version.
- **Version:** 1.7.0-beta.1.
- **Conditions:** the same as 1.6.0-beta.1 ("1.6.0-beta.1과 동일"):
  publication with the validation gaps disclosed and accepted by the owner;
  no signing, notarization or AAX; expiry 2027-08-31 23:59 KST; the receipt
  PR merged without waiting for its own build; the homepage updated for
  version, download links and expiry only.
- **Scope:** main plus #397 and #395 ("#397과 #395"), and then #400
  ("#400도 CI 통과하면 머지해서 1.7.0-beta.1에 포함해").

Preparation is authorized. Publication needs the exact-source qualification
and the receipt (`Validation/weekly-publication-policy.json`,
`OWNER_ACCEPTED_BETA_WITH_VALIDATION_GAPS`) bound to the 1.7.0-beta.1 source.
The 1.6.0-beta.1 authorization and receipt do not carry over. No failed or
unexecuted check is promoted to PASS.

**License period:** 2027-08-31 23:59 KST (`2027-08-31T14:59:00Z`, Unix
`1819724340`). A verified tester code lifts the expiry with no end date; the
tester secret is unchanged.

## Source

- **Preparation branch:** `claude/release-1.7.0-beta.1`, from main `05cc8b6`
  (after #397).
- **Product source:** main after this preparation, #395 and #400 are merged.
  The SHA is recorded here after the exact-source runs.
- **Identity:** `VERSION` 1.7.0, `RELEASE_CHANNEL` beta.1,
  `Validation/beta-lifecycle-policy.json` 1.7.0-beta.1.
- **Release scope:** `Validation/release-policy.json` `release_scope` records
  the 1.7.0-beta.1 preparation authorization (profile `beta_1_3`, the two
  transpose deferrals kept).

## What is in it since 1.6.0-beta.1

First-parent commits on main after `e444389` (the published 1.6.0-beta.1
source):

| Area | PRs / commits | Appended parameters (version hint) |
| --- | --- | --- |
| Six amp heads, models 31–36 | #394 | 444 (54) |
| SYNTH effect drag | #388, #393 | none |
| SYNTH input recording (REC) | #392 | none |
| PRE, POST, CREATIVE and SYNTH panel artwork | #397 | none |
| Illustrated manual | `ea4a7ca`, #396 | none |

Tests, workflows and records only: #386, #387, #398, #399, and #395 and #400
when merged.

Selectable models: 36 amp, 51 PRE, 39 POST, 9 CREATIVE, 3 SYNTH (138; was
132 with 30 amps).

## Statements about existing projects

- The six heads are appended after model 30 and their parameter bank after
  every released parameter; projects saved before them load as before
  (existing state tests; not tried in a DAW).
- #388, #392 and #397 add no parameter and no saved state.
- #397 states that it keeps the audio processing, the parameter IDs and the
  REC behaviour.
- Opening a project that uses models 31–36 in 1.6.0-beta.1 was not tested.

## Release gate

- The E1 totals required by `Validation/ci-check-map.json` changed with #394
  (owner decision of 2026-12-03): 37 / 36 amp models, 517 controls,
  228 routes, 496 isolated inactive controls, 148 oversampling paths,
  37 panels, 152 channel cases, 2586 visibility cases. The map, its log
  fixture and the pinned map digest were changed in #394. The 1.6.0-beta.1
  receipt names the earlier map digest, so the 1.7.0-beta.1 receipt must
  name the new one.
- This preparation does not change the map.
- The gate result for the exact source is recorded here after the seven
  required workflows have run.

## Validation gaps to be disclosed

- No real DI listening; no DAW or audio-device acceptance.
- No signing, notarization or AAX.
- The six new amp heads: nobody has listened to them; no comparison with
  the reference amplifiers; panel review complete for Twinstone only; CPU
  not measured; the head pictures not reviewed by the owner.
- SYNTH REC: nobody recorded a guitar with it; CPU not measured.
- SYNTH effect drag: not dragged with a mouse in a DAW.
- Panel artwork: the owner reported that Windows test build 8aa58d52 passed
  on a real Windows machine. What was tested and how is not recorded here.
  The published packages come from a later commit and were not installed on
  a real machine. macOS and Linux: CI only.
- The manual's captures predate the new artwork; new German and Korean text
  has no native-speaker review.
- The CAB timing gate now measures a failed route once more (#400, when
  merged), so a cost that exceeds the block period only sometimes is less
  likely to be caught by one run. On `macos-15` the gate failed
  intermittently before the change; the cause was not established.
- An OBS shutdown crash was observed once on macOS (exit -11, #395); its
  cause was not established.
- Lifecycle P0 checks, the version shown in SETTINGS, installed packages and
  tester-code acceptance on real machines: not executed.
- The gaps disclosed for 1.6.0-beta.1 remain.

## After publication

To be filled in: product source SHA, the seven run IDs, the receipt PR, the
publisher runs, the release URL and time, the homepage commit and the
download checks.
