# 1.7.0-beta.1 candidate

> **Published** on 2026-12-05 at 21:31 UTC (2026-12-06 06:31 KST). The
> sections before "After publication" are the state at preparation.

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

Published on 2026-12-05 at 21:31 UTC (2026-12-06 06:31 KST) as a prerelease:
<https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/releases/tag/v1.7.0-beta.1>.
The tag `v1.7.0-beta.1` points at the product source
`6cc51ec2fc415d9a4349d0a6a2161414a0221826` (main after #395, #400 and #401).

Required workflows on the product source, all passed on the first attempt:

| Workflow | Run |
| --- | --- |
| build | 47548999371 |
| update-candidate | 47549002163 |
| cab-panel | 47549003749 |
| cab-realtime | 47549005804 |
| amp-head-controls | 47549008574 |
| signal-path | 47549010948 |
| graphical-eq | 47549012709 |

- **Strict report** (build run 47548999371, read from the
  `consolidate-release-gate` job log): 21 PASS / 107 BLOCKED / 0
  NOT_APPLICABLE; hard gates 21 / 63 PASS. The 107 blocked checks were not
  run and are not counted as passed.
- **Receipt:** PR #402, merged as `905e8846a52bc1916c3762789b467cbd49b37f81`
  without waiting for its own build, as the owner chose. It changes only
  `Validation/weekly-publication-policy.json`
  (`OWNER_ACCEPTED_BETA_WITH_VALIDATION_GAPS`).
- **Publisher** (`publish-beta131.yml`, run from main `905e884`): review run
  47571056372 passed. Publication run 47571161471: the release gate passed;
  on the first attempt the publish job uploaded and verified the 30 assets
  and made the release public, then stopped in the unauthenticated public
  check with "HTTP Error 403: rate limit exceeded" and was marked failed.
  The publish job was run again (attempt 2): it found the published release
  matching exactly, changed nothing, and the public check passed
  ("unauthenticated release, assets, channel discovery, and downloaded
  update manifests").
- **Release assets:** the five packages (Windows Setup.exe and zip, macOS
  universal pkg, Linux deb and tar.gz), `MANUAL.html`, `SHA256SUMS.txt`,
  `update-beta.json` and the evidence and notice files. No OBS packages.
- **Homepage:** raven-deadwire.github.io commit
  `f472758f258c7e27fbc6e61a72c9985a7b4afedd`: version, the five download
  links, the manual and release-notes links, and the model count line
  (138 models, 36 amps) in the English, Korean and German pages and the
  front page. The license date was already 2027-08-31 23:59 KST. The OBS
  links stay on the 1.4.1-beta.1 packages. The screenshots are unchanged in
  that commit; the owner asked for them to be replaced with captures of the
  new artwork after publication, which is separate work.
- **Download checks from the publishing session:** the release page answered
  200 without credentials, and each of the six asset links on the homepage
  answered with GitHub's redirect (302) without credentials. The files
  behind the redirect were not fetched from that session, so the downloads
  themselves were checked only by the publisher run.
- **Not done:** no installer was run and nothing was listened to after
  publication. Signing, notarization and AAX are not part of this release.
