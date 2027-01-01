# 1.8.0-beta.1 candidate

**Not published.** This records the preparation only.

## Owner instructions (Asia/Seoul)

- **2027-01-01:** after [PR 429](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/429) and
  [PR 430](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/430)
  were merged, the owner asked for a pull request that raises the version
  ("다음 버전 번호 올리는 PR 만들어줘").
- **Version:** 1.8.0-beta.1, chosen by the owner.
- **Expiry:** 2027-12-31 23:59 KST (`2027-12-31T14:59:00Z`, Unix
  `1830265140`), approved by the owner for this version.
- **Not decided:** whether and when to publish, acceptance of the validation
  gaps, signing, notarization, AAX, and the homepage update.

Preparation is authorized. Publication is not. It needs the exact-source
qualification and a receipt (`Validation/weekly-publication-policy.json`)
bound to the 1.8.0-beta.1 source; that file still describes the published
1.7.0-beta.1 and is not changed here. The 1.7.0-beta.1 authorization and
receipt do not carry over. No failed or unexecuted check is promoted to PASS.

## Source

- **Preparation branch:** `claude/release-1.8.0-beta.1`, from main `007641b`
  (after PR 429 and PR 430).
- **Product source:** main after this preparation is merged. The SHA is
  recorded here after the exact-source runs.
- **Identity:** `VERSION` 1.8.0, `RELEASE_CHANNEL` beta.1,
  `Validation/beta-lifecycle-policy.json` 1.8.0-beta.1.
- **Release scope:** `Validation/release-policy.json` `release_scope` records
  the preparation authorization (profile `beta_1_3`, the two transpose
  deferrals kept).

## What is in it since 1.7.0-beta.1

| Area | PRs | Appended parameters (version hint) |
| --- | --- | --- |
| Studio layout, ten PRE slots, parallel PRE and POST, mixer, Bass 8×10, CREATIVE presets, SYNTH Easy view, renamed models | [429](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/429) | 1,458 (55), 3 (56), 3 (57), 3 (58), 4 (59) |
| Cabinet file IR level at every sample rate | [422](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/422) | none |
| POST reverb key from MIDI and from the playing | [420](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/420), [421](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/421) | none |
| SYNTH recording buffer lifetime | [419](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/pull/419) | none |

The other merges since 1.7.0-beta.1 change the manual, tests, workflows or
records.

## Statements about existing projects

- Sessions at a rate other than 48 kHz change level where a rig plays a
  cabinet file IR ([record](CAB_IR_RATE_LEVEL.md)).
- Earlier five-slot PRE boards open in series with the same order and
  latency. Two fixture sessions rendered sample-identical in PR 429's checks.
- Opening a project saved in this version in 1.7.0-beta.1 is not supported
  for the new routing. What exactly happens there was not tested.

## Validation gaps

- No real DI listening; no DAW or audio-device acceptance.
- No signing or notarization.
- Installed packages, the version shown in SETTINGS on a real machine, the
  lifecycle P0 checks and tester-code acceptance: not executed.
- A full four-slot POST rack exceeded real time at 96 kHz / 128 samples on
  one shared Linux machine.
- `ChimeraOriginalCabIntegrationTests` failed once in PR 429's CI: its gate
  self-test classified injected sleeps as work. The rerun passed. The cause
  of the extra late callbacks was not established.
- Some manual captures predate the new layout; new German and Korean text has
  no native-speaker review.
- The gaps disclosed for 1.7.0-beta.1 remain.

## Release gate

The result for the exact source is recorded here after the required
workflows have run.
