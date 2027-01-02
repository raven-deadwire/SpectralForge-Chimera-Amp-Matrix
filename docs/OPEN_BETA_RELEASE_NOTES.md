# SpectralForge Chimera 1.8.0-beta.1 (open beta)

**1.8.0-beta.1** collects what was integrated on main after the public
1.7.0-beta.1. The catalogue keeps its 138 models; every new parameter is
appended, so released parameter IDs, order and defaults are unchanged. This
beta expires on **2027-12-31 23:59 KST**.

**Changes the level of some saved projects:** a rig that plays a cabinet
file IR (the two factory IRs, or an IR you loaded) now plays at the same
level at every session sample rate. Until 1.7.0-beta.1 it was about 3 dB
louder at 96 kHz and about 0.5 dB quieter at 44.1 kHz than at 48 kHz. A
48 kHz session is unchanged. A session at another rate changes level when
opened with this version: about -3.0 dB at 96 kHz, -2.6 dB at 88.2 kHz,
-6.0 dB at 192 kHz, and +0.5 to +0.6 dB at 44.1 kHz (up to 1 dB with some
loaded IRs). Saved values are not changed; OUTPUT LEVEL or the cabinet's
mic level restores the earlier loudness. Modelled cabinets, "Filters
only" and re-loaded cabinet exports are not affected. Measured with
generated tones up to 5 kHz; not checked by ear or in a DAW.

**New Studio layout:** eight tabs cover PRE, HEAD, CAB, DYNAMICS, POST,
FINAL EQ, CREATIVE and SYNTH. PRE has ten slots, in series or as two
parallel paths of five. Its Studio board runs right to left like a real pedalboard,
with IN at the top right. Lamps and needles on three compressor pedals now show
their gain reduction, and POST level meters move like VU meters. POST adds two parallel rack cases, and MIXER opens
a console with rig faders, limiter and loudness readings. Bass 8×10, 19
CREATIVE presets and a SYNTH Easy view are new.

**Renamed models:** 12 amps, 27 PRE pedals and 14 POST units have new
display names. Saved model indices, parameter IDs and factory preset titles
are unchanged.

**Before you update:** back up your projects. Earlier projects open in
series with their original PRE order. A project saved in this version does
not keep its new routing when opened in 1.7.0-beta.1. Changing a model,
the order or the routing in parallel PRE briefly mutes the sound. The new
layout and routing were not checked by ear or in a DAW.

**POST reverb key:** a key taken from MIDI now tracks held notes per channel,
and the automatic key hears the lowest bass octave (from A0). Projects that
use either can settle on a different key than before.

**Tuner heading:** the small heading above the page now reads TUNER while the
tuner is open. It used to name another page or was hidden.

Known limits:

- No real guitar or bass DI listening and no real DAW or audio-device
  acceptance test.
- No publisher signing or macOS notarization.
- A full POST rack (four slots) is heavy: on one shared Linux machine it took
  about 84 % of a core at 48 kHz / 64 samples and more than one core at
  96 kHz / 128 samples.
- Some manual captures show earlier layouts.
- The limits stated for 1.7.0-beta.1 still apply.

Full notes (Korean): `docs/OPEN_BETA_1_8_RELEASE_NOTES.md`. An unexecuted
check is never reported as passed.

---

# SpectralForge Chimera 1.7.0-beta.1 (open beta)

**1.7.0-beta.1** collects what was integrated on main after the public
1.6.0-beta.1. The catalogue grows to 36 amps and 138 models (was 30 and
132); every new parameter is appended, so released parameter IDs, order and
defaults are unchanged. This beta expires on **2027-08-31 23:59 KST**, the
same date as 1.6.0-beta.1.

No change alters the sound of a saved project. The panels look different:
the PRE, POST, CREATIVE and SYNTH artwork is new.

Highlights:

- **Six amp heads, models 31–36:** Twinstone and Sovereign 20 (clean),
  Railspike and Skybolt (crunch), Atelier 100 and Weald 50 (lead). Original
  designs on the shared native engine; no circuit was measured and no
  equivalence with hardware is claimed. 444 appended parameters.
- **SYNTH effect rack:** an effect can be dragged to its place by the grip
  in its panel header.
- **SYNTH input recording:** REC in a Sample oscillator records the plugin's
  input (up to 20 s), trims and levels it, and loads it as that oscillator's
  sample.
- **Artwork:** new pictures for 12 PRE pedals and 18 POST rack units, a
  finish per CREATIVE model and a full panel per SYNTH engine. Controls,
  displays and meters are still drawn live.
- **Manual:** an illustrated quick start, interface examples and a preset
  walkthrough. Its captures predate the new artwork.

Known limits:

- No real guitar or bass DI listening and no real DAW or audio-device
  acceptance test.
- No publisher signing or macOS notarization; AAX is not included.
- **Nobody has recorded a guitar with REC**, and nobody has dragged an
  effect with a mouse in a DAW: automated tests only.
- The owner reported that a Windows test build with the new artwork
  (8aa58d52) passed on a real Windows machine. The published packages are
  built from a later commit and were not installed on a real machine.
- The limits stated for 1.6.0-beta.1 still apply.

Full notes (Korean): `docs/OPEN_BETA_1_7_RELEASE_NOTES.md`. An unexecuted
check is never reported as passed.

---

# SpectralForge Chimera 1.6.0-beta.1 (open beta)

**1.6.0-beta.1** collects what was integrated on main after the public
1.5.0-beta.1. The selectable model counts are the same as 1.5.0-beta.1; every
new parameter is appended, so released parameter IDs, order and defaults are
unchanged. This beta expires on **2027-08-31 23:59 KST**.

**A tempo-synced Gate Slicer under a playing host now takes its phase from
the song position**, so its slices can fall on different beats than before.
No other change alters the sound of a saved project; every addition starts
off or neutral.

Highlights:

- **SYNTH page:** wavetable oscillators (nine tables, warp, wavetable import
  from audio files), a second filter and a per-voice distortion, a step
  sequencer and four macros, an effect rack whose order can be changed, a
  preset browser with 21 factory presets and user presets that carry imported
  wavetables, and UNDO LOAD.
- **CREATIVE page:** its own page, with a pattern slicer, a pitch Laser and
  a placement before or after the amps.
- **POST:** four slots in every section, added and removed from the ROUTING
  view or the POST page. Slots 3 and 4 start off.
- **POST reverb:** in the ALL window, pre-delay, low cut, tone, width,
  freeze, a tempo shape (preset or drawn), a decay time, character, shimmer
  and key (set, taken from MIDI, or found from the playing).

Known limits:

- No real guitar or bass DI listening and no real DAW or audio-device
  acceptance test.
- No publisher signing or macOS notarization; AAX is not included.
- The new SYNTH functions, the CREATIVE page, POST slots 3 and 4 and the new
  reverb controls were measured by automated tests only. They were not
  checked by ear.
- **Nobody has listened to the seventeen new SYNTH factory presets.** Their
  loudness was set by measurement.
- The manual has the SYNTH table only; the CREATIVE page, POST slots 3 and 4
  and the new reverb controls are not in the manual yet.

Full notes (Korean): `docs/OPEN_BETA_1_6_RELEASE_NOTES.md`. An unexecuted
check is never reported as passed.

---

# SpectralForge Chimera 1.5.0-beta.1 (open beta)

**1.5.0-beta.1** collects what was integrated on main after the public
1.4.1-beta.1. The selectable model counts are the same as 1.4.1-beta.1; every
new parameter is appended, so released parameter IDs, order, ranges and
defaults are unchanged.

**Projects that use Metro Clean can sound different** (see below). No other
change alters the sound of a saved project.

Highlights:

- **POST second slots:** each of the seven POST sections gets an independent
  second slot (for example two delays at once). Every second slot starts off,
  and an existing project loads with the same audio, sample for sample;
- **drag on the POST page:** drag a rack row by its grip to reorder the POST
  chain, as in the ROUTING graph;
- **Metro Clean remodel:** the bass amp becomes a two-channel head, MODERN
  (the former Metro Clean) and the new, more driven CLASSIC, with an O/D
  SYMMETRY control. Saved projects open on MODERN with their knob values, but
  the former VOICING and HI MID controls are retired and no longer shape the
  sound, and HIGH PASS and the mid frequency follow new ranges;
- **new artwork** for reference heads 26–30 (no sound change);
- more Auto Set steps (phase 33 onward), all **off by default**, for the
  amps of both Dual rigs and of the Matrix MID and HIGH lanes.

**License period:** this beta expires at **2027-05-31T14:59:00Z /
2027-05-31 23:59:00 KST**, the same date as 1.4.0-beta.1 and 1.4.1-beta.1,
with a warning from 14 days before. Instances already open keep running;
instances opened after expiry keep their state with output muted. A verified
beta tester code (SETTINGS → *Enter beta tester code...*) lifts the expiry on
that computer with no end date.

Validation status: the publisher releases this version only after the exact
source passes the Windows, macOS and Linux product builds, CTest, package
verification and candidate assembly, and after the owner accepts publication
with the disclosed gaps (`OWNER_ACCEPTED_BETA_WITH_VALIDATION_GAPS`). The
strict report it requires is 21 PASS / 107 unexecuted BLOCKED, including 42
strict hard gates. Real guitar/bass DI listening, real DAW/audio-device
acceptance and publisher signing / macOS notarization are not validated, and
AAX is not included. The Metro Clean channels, the POST second slots and the
Auto Set steps added since 1.4.0 have had automated tests only. This is not a
stable or strict-validation pass. Full notes:
`docs/OPEN_BETA_1_5_RELEASE_NOTES.md`; candidate record:
`docs/RELEASE_1_5_0_CANDIDATE.md` (both in the release's source).

---

# Public 1.4.1-beta.1

**1.4.1-beta.1** collects what was integrated on main after the public
1.4.0-beta.1. The model catalog, parameters and saved-state format are the
same as 1.4.0-beta.1. Highlights:

- seven new Auto Set steps, all **off by default**: room ambience (Room Core),
  the Dual and Matrix cabinet cuts, factory IR choice, mic placement, mic
  alignment and blend, and the boost pedal in a Dual Blend;
- the OBS filter keeps a preset pushed while OBS is saving the filter, and no
  longer rewrites an unchanged state into the scene;
- more stable timing-sensitive tests on busy CI runners (no product change).

**OBS filter on its own (added 2026-11-18):** the installers above already offer
the OBS Studio filter as an optional item (on Windows it is part of the Windows
installer). To add only the filter, use `chimera-obs-macos-universal-5bbc2715df.zip`
(macOS 12+, Apple silicon and Intel) or `chimera-obs-linux-x86_64-5bbc2715df.tar.gz`
(x86_64, glibc 2.38+, OBS from your distribution's packages; Flatpak and Snap are not
supported; the editor window needs X11 or XWayland). Close OBS and run `./install.sh`
from the unpacked folder; the Chimera VST3 must be installed. Checksums are in
`chimera-obs-SHA256SUMS.txt`. These packages were built and tested by OBS add-on run
44147274342 from source `5bbc2715`, whose OBS code is identical to this release. The
macOS module is ad-hoc signed and not notarized. They are not listed in `SHA256SUMS.txt`.

**License period:** this beta expires at **2027-05-31T14:59:00Z /
2027-05-31 23:59:00 KST**, the same date as 1.4.0-beta.1, with a warning from
14 days before. Instances already open keep running; instances opened after
expiry keep their state with output muted. A verified beta tester code
(SETTINGS → *Enter beta tester code...*) lifts the expiry on that computer with
no end date.

Validation status: the publisher releases this version only after the exact
source passes the Windows, macOS and Linux product builds, CTest, package
verification and candidate assembly. The strict report it requires is
21 PASS / 107 unexecuted BLOCKED, including 42 strict hard gates; the owner
accepted publication with these disclosed gaps
(`OWNER_ACCEPTED_BETA_WITH_VALIDATION_GAPS`). Real guitar/bass DI listening,
real DAW/audio-device acceptance, publisher signing / macOS notarization and
AAX in Pro Tools are not validated, as in 1.4.0-beta.1. The new Auto Set steps
have had synthetic tests only. This is not a stable or strict-validation pass.
Full notes: `docs/OPEN_BETA_1_4_1_RELEASE_NOTES.md`; candidate record:
`docs/RELEASE_1_4_1_CANDIDATE.md` (both in the release's source).

---

# Public 1.4.0-beta.1

**1.4.0-beta.1** collects everything integrated on main since the public
1.3.2-beta.1, from the 1.3.3 Room Core through the 1.10 SYNTH and the 2.0
whole-product checks. Highlights:

- the expanded model catalog (AMP 30, PRE 51, POST 39, CREATIVE 9, SYNTH 3), the
  signal-order editor, six-band dynamics and the Studio true-peak limiter;
- Graphical EQ group editing, band SOLO and per-EQ A/B;
- the new Auto Set phases (polarity, delay sync, factory IR choice, input
  detection);
- Easy view, A/B MATCH and the OBS filter on three platforms.

**License period:** this beta expires at **2027-05-31T14:59:00Z /
2027-05-31 23:59:00 KST**, with a warning from 14 days before. Instances already
open keep running; instances opened after expiry keep their state with output
muted. A verified beta tester code (SETTINGS → *Enter beta tester code...*) lifts
the expiry on that computer with no end date.

Validation status: the exact source passed the Windows, macOS and Linux product
builds, CTest, package verification and candidate assembly. The strict report is
21 PASS / 107 unexecuted BLOCKED, including 42 strict hard gates; the owner
accepted publication with these disclosed gaps
(`OWNER_ACCEPTED_BETA_WITH_VALIDATION_GAPS`). Real guitar/bass DI listening,
Studio One and other real DAW/audio-device acceptance, publisher signing / macOS
notarization and AAX in Pro Tools are not validated. This is not a stable or
strict-validation pass. Full notes: `docs/OPEN_BETA_1_4_RELEASE_NOTES.md`.

---

# Public 1.3.2-beta.1 and subsequent development

Published on **2026-10-18 01:51:47 KST** from product source
`3bec6c70a50bbb4021dcc6133f37e0c2fb3e9e58`, build `3bec6c70a5`.
[Immutable public release and qualification record](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/releases/tag/v1.3.2-beta.1).
Approved expiry for this version: **2027-02-11T14:59:00Z / 2027-02-11 23:59:00 KST**.
The strict report remains 21 PASS / 107 unexecuted BLOCKED, including 42 strict
hard gates; publication used `OWNER_ACCEPTED_BETA_WITH_VALIDATION_GAPS`.
Actual DAW/audio-device acceptance, instrument listening and publisher signing /
macOS notarization remain incomplete. This is not a stable or strict-validation pass.

The SETTINGS countdown / UTC+KST display and lifecycle documentation corrections
on this branch are development changes, not part of the immutable beta.1 binary.
They reuse the existing expiry evaluation and preserve the instance latch and
project/preset/automation/IR behavior. No next-version/date approval is implied.

Also a development change, not in the beta.1 binary: `AudioProcessor::reset()` now
drops delay/reverb/cabinet and other DSP tails on the next block, as the existing
state-restore reset already does (Issue #131). Hosts call it when they stop processing
(VST3 `setProcessing(false)`, AU Reset) and the OBS add-on calls it when a disabled
filter is re-enabled; until now JUCE's default left those tails running.

## Historical 1.3.2-beta.1 candidate preparation notes

The pending-verification wording below records preparation, before the publication
identified above. It does not describe the current public release status.

**2026-10-16 릴리즈·배포 승인을 받았습니다. 최종 소스 검증 중이며 아직 배포 완료가 아닙니다.**

- HEAD에서 CAB 편집을 분리했습니다. LOW도 채널 선택을 표시하고 바로 아래에 BAND TONE / COMP / BLEND 회전 노브를 배치합니다.
- 튜너를 열면 바로 튜닝을 시작하고, 출력 뮤트를 별도로 선택합니다. 열지 않은 튜너 버튼은 활성 색을 표시하지 않습니다.
- 모델 마이크 하나만 사용할 때 미선택 마이크의 필터 신호가 섞이지 않도록 수정했습니다.
- macOS 튜너 작업 깨우기 타이머를 수정했습니다. 최종 지연 검사는 진행 중입니다.

- 시그널 바에서 PRE / HEAD / CAB / TONE EQ / POST / FINAL EQ를 바로 선택합니다. 픽토그램과 강조된 하단 유틸리티, 독립 튜너 화면을 제공합니다.
- 정밀 추정기와 직선형 가상 스트로브·니들 표시, 보정 튜닝 프로필 및 사용자 오프셋을 추가합니다. 스트로브는 목표음과의 차이가 줄면 느려집니다. 합성 신호 검사는 실제 악기·오디오 인터페이스 정확도 인증이 아닙니다.
- EQ를 한 뱅크씩 크게 편집하고, 밴드 추가·삭제·실행 취소·다시 실행과 IN/OUT 애널라이저·해상도·스냅샷 고정을 사용합니다.
- Tone/Final의 기존 EQ 노드에 총 4개의 Dynamic 슬롯, POST 앞 클린 컴프레서, DI 게이트/익스팬더, 출력 게인 뒤의 샘플 피크 리미터를 추가합니다. 새 다이내믹스는 기본적으로 꺼져 있습니다.
- AUDIO / PEAK는 전체 PC CPU가 아닌 콜백 처리 시간 비율입니다. 100%를 넘는 피크는 원인 확인이 필요합니다. 성능 검증과 실제 DAW 검증은 아직 완료되지 않았습니다.

English: this candidate combines direct signal navigation, precision virtual
strobe tuning, focused EQ/analyzer editing and common live dynamics. Four dynamic
slots share existing Tone/Final nodes. Clean compression precedes POST; the
sample-peak limiter follows final output gain. New stages add no lookahead or
extra audio delay. Exact-source qualification remains pending. Release is owner-approved, with beta expiry
at 2027-02-11 23:59 KST (2027-02-11T14:59:00Z); historical release sections below do not describe this candidate's status.

Deutsch: Dieser Kandidat vereint direkte Signalnavigation, präzise virtuelle
Stroboskopanzeige, den fokussierten EQ/Analyzer und gemeinsame Live-Dynamik.
Vier dynamische Plätze verwenden vorhandene Tone-/Final-EQ-Bänder. Der saubere
Kompressor liegt vor POST, der Sample-Peak-Limiter hinter dem Ausgangspegel.
Die neuen Module fügen kein Lookahead und keine Audioverzögerung hinzu.
Die Quellstandsprüfung läuft noch. Veröffentlichung und Beta-Ablaufdatum sind freigegeben:
11. Februar 2027, 14:59 UTC.

The integrated lifecycle behavior is retained from the following development
candidate. Its old version heading and approval status are historical; the approved
1.3.2-beta.1 expiry above applies only to this version.

---

## Historical lifecycle candidate: 1.3.1-beta.3 (not published)

This next-version candidate adds per-build UTC beta lifecycle metadata, SETTINGS
notices, the existing GitHub update route, active-instance audio grace and
non-destructive muted output for newly opened expired instances. Existing
project, preset, automation, A/B and IR identities are retained. A corrected
system clock can recover audio with a 50 ms fade-in.

**Expiry date: awaiting owner approval. Release approval: not granted.**
CI may qualify clearly marked synthetic-expiry builds; these cannot be published.
The exact generated `BETA_LIFECYCLE.txt` is included before installation and with
the package in English, German and Korean. Existing beta.2 binaries are immutable.
Fresh complete-source verification is required for the eventual approved build.

---

# SpectralForge Chimera — Open Beta 1.3.1-beta.2 · Room, IR & Niflheimr

**Version: 1.3.1-beta.2 · Windows / macOS / Linux**

**이 후보 소스 준비 시점: 공개 승인 및 최종 소스 검증 미완료.** 10월 14일 테스트 빌드와 10월 16일 공개는 조건부 목표입니다. 이 파일의 버전 표기는 배포 완료를 뜻하지 않습니다.

Classic 룸 진입, 모델링 캐비넷과 IR 조작 분리, Niflheimr 프리셋 구성을 수정하는 테스트 후보입니다. beta.1의 헤드 직접 조작·Signal Path·Tone EQ / Final EQ를 이어받습니다. 최종 소스·CI 결과·공개 상태는 해당 후보의 검증 기록을 기준으로 확인합니다.

## beta.2 후보 변경

- **신호체인 편집 흐름:** 이 별도 개발 후보의 압축 표시는 PRE → HEAD → CAB → TONE EQ → POST → FINAL EQ의 여섯 편집 단계로 정리합니다. HEAD는 현재 모드의 기존 앰프 조작 화면을, CAB은 편집기 안의 기존 캐비넷 룸을 엽니다. 룸에서 원하는 레인을 선택해 상세 편집할 수 있습니다. ROUTING에서 전역 유틸리티의 위치와 전체 분기·합류를 검사합니다. 기존 전역 컨트롤은 각 위치에서 계속 사용할 수 있습니다. HEAD와 CAB을 분리한 새 소스의 검증을 마친 뒤 10월 14일 테스트 빌드 포함 여부를 결정합니다.
- **Classic 룸:** Classic에서도 헤드와 캐비넷을 룸에서 선택하고 확대할 수 있습니다. 기존 Dual·Matrix 진입과 되돌아가기를 유지합니다.
- **캐비넷과 IR 상태 표시:** 모델링 마이크를 사용하는 동안 IR 로더에 해당 슬롯을 비활성으로 표시하고, 그 화면의 공유 조절부를 비활성화합니다. 마이크의 게인·딜레이·위상·컷 설정은 유지하며 CABINET에서 조절합니다. IR을 명시적으로 선택하면 해당 마이크의 소스만 전환합니다. IR 목록의 첫 선택이 초기화 콜백으로 지워지던 문제도 수정합니다.
- **Niflheimr 프리셋:** Metal Clank와 Doom Fuzz는 Classic, Death Grind는 Dual, Heavy Pulse와 Slam Punch는 Matrix를 사용합니다. 표시 이름과 각 리그의 채널·CAB·PRE/POST 구성을 함께 정리하며, 기존 프리셋 ID와 전체 프리셋 수를 유지합니다. 전역 OUTPUT은 0 dB 기준을 유지합니다.
- **룸 그릴 렌더링:** 동일한 그릴 모양을 유지하면서 반복되는 네이티브 그리기 호출을 줄입니다. 실제 macOS 룸 응답 개선 여부는 이번 후보의 네이티브 검사로 확인해야 합니다.
- **제품 표시명:** 앰프·이펙터 선택기, 상세 화면, 툴팁, 기본 프리셋과 EN/DE/KO 매뉴얼은 Chimera 이름과 기능 설명을 사용합니다. 모델·프리셋의 저장 ID와 순서는 유지합니다. 필수 소프트웨어·IR 출처 고지는 동봉합니다.
- **주간 업데이트 경로:** 선택한 버전·소스·패키지·업데이트 피드와 승인 영수증을 대조하는 기존 주간 배포 기능을 통합합니다. 새 후보의 승인 값은 모두 false로 시작합니다.

새 그래픽 EQ 작업공간과 애널라이저 개선(PR #52)은 이번 후보에 포함하지 않습니다. 별도 EQ 테스트 설치본의 조건부 목표는 10월 23일입니다. 기존 beta.1의 Tone EQ와 Final EQ는 유지합니다.

## beta.1에서 유지되는 기능

- **헤드 직접 조작:** Classic·Dual·Matrix에서 헤드를 선택해 확대하고 전면 노브를 조절합니다. Niflheimr의 14개 노브·5채널과 Brit Edge의 6개 노브·5개 입력 경로를 포함합니다. 전체 카탈로그 26개 헤드의 전면 배치를 제공하며, 선택 가능한 앰프는 기존과 같은 25종입니다. 검수에 포함한 퇴역 Iron Compact이 선택 목록에 복귀하는 것은 아닙니다.
- **모델별 노브와 가독성:** 원본 하드웨어의 노브 형태·그립·캡·지시선을 참고해 앰프마다 다른 디자인을 적용합니다. Náströnd와 Niflheimr는 자체 디자인을 유지합니다. Niflheimr를 포함한 노브 크기와 간격, 라벨 크기·대비를 조정하고, 헤드 상단 모서리·손잡이·깊이 표현을 함께 정리합니다. 수치는 조작하거나 직접 입력할 때만 표시합니다.
- **조작 방법:** 노브를 드래그하고 Shift로 미세 조정합니다. 더블클릭 또는 Enter로 값을 입력할 수 있습니다. 이름이 표시된 버튼으로 채널을 선택하고 DETAILS에서 전체 컨트롤을 엽니다. A/B와 기존 채널별 설정, 호스트 자동화·프로젝트 저장을 함께 사용합니다.
- **Signal Path 상세 검사:** 현재 모드의 분기·합류·활성·우회 상태와 Matrix LOW의 DI / AMP+CAB 관계를 표시하는 기존 상세 화면을 유지합니다. 각 단계를 선택하면 해당 조작 화면으로 이동합니다. 새 압축 편집 흐름과 ROUTING 명칭은 위의 beta.2 후보 변경에 해당합니다.
- **Tone EQ / Final EQ:** 각각 12개 밴드, 7개 필터 종류, 주파수 응답 곡선과 입력·출력 스펙트럼을 제공합니다. Tone EQ는 리그 합산과 선택적 POST Gate 뒤, POST 랙 앞에 있습니다. Final EQ는 POST·Doubler·메트로놈 뒤, OUTPUT 앞에 있습니다. 두 EQ는 기본적으로 우회되며 밴드의 주파수·게인·Q를 그래프와 수치로 조절합니다.
- **1.3 기능 유지:** Niflheimr, PRE 39종·POST 21종·프리셋 48개, 스피커 14종·마이크 20종·9개 CAB 배치와 Chimera HF를 포함한 4개 트위터 디자인을 유지합니다. 6×10 구성, 팩토리 CAB 레시피, Mic A/B 복원, 캐비넷 외장·그릴과 IR 로더 표현, 작은 블록에서의 중복 FFT 감소 및 IR 배포 범위 수정도 포함합니다. 상세 이력은 [1.3.0 릴리즈 노트](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/blob/ce3d3b43a4958b1aba55226fb081276578967704/docs/OPEN_BETA_1_3_RELEASE_NOTES.md)를 참고하세요.

## 업데이트와 기존 프로젝트

Chimera와 DAW를 종료한 뒤 설치하세요. 설치 후 SETTINGS의 **Open Beta 1.3.1 (beta.2)** 및 build 값을 확인합니다. 선택한 beta.2 소스로 새로 빌드한 패키지를 사용합니다. 기존 beta.1 패키지의 이름을 바꿔 이 후보로 사용하지 않습니다.

기존 플러그인 식별자·파라미터 매핑과 개인 프리셋·IR 저장 경로를 유지합니다. 헤드 전면은 기존 앰프 파라미터를 조작합니다. 두 EQ는 추가 컨트롤이며 기본값은 우회 상태입니다. 기존 프로젝트와 A/B에 포함된 IR 오디오는 계속 복원됩니다. Standalone은 공개된 베타의 업데이트를 확인하고, VST3/AU의 Updates는 릴리즈 페이지를 엽니다. 다운로드와 설치는 사용자가 실행합니다.

## 검증 범위와 남은 항목

게시 전 최종 소스에 대한 Windows·macOS·Linux 제품 빌드, 네이티브 헤드·Signal Path·EQ·CAB 검사, 패키지 검사와 Windows 설치·복구·제거 증거를 확인합니다. 이전 PR·미리보기·1.3.0의 성공 기록을 변경된 소스의 검증으로 재사용하지 않습니다. 최종 소스 SHA·CI 실행·패키지 검사 결과는 릴리즈에 첨부한 검증 기록과 build 값을 기준으로 확인합니다. 필요한 증거와 게시 조건은 [주간 검증·배포 절차](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/blob/aca556081a570765c71044223c1c91c251862407/docs/WEEKLY_RELEASE_PIPELINE.md)에 설명합니다.

전체 제품 검증은 완료되지 않았습니다. 주간 배포 PR #51의 beta.1 소스 검증에서는 엄격한 검증 목록 128개 중 21개만 통과했고 107개가 BLOCKED였습니다. 이 수치는 이전 소스의 기록이며 beta.2 결과는 최종 소스에서 다시 계산해야 합니다. 이 소스 준비 시점에는 beta.2의 검증 공백 수용이나 공개 승인이 기록되지 않았습니다. 실제 Studio One 조작, 악기 DI 청음, DAW별 프로젝트 복원·인스턴스 삭제·종료의 수동 승인을 받았다는 뜻이 아닙니다. 과거 소스의 macOS 오디오 마감시간 초과 기록도 전체 컴퓨터의 무중단 처리 보증으로 대체하지 않습니다.

화면 자료는 출처를 구분합니다. 최종 소스의 각 운영체제에서 실행해 얻은 네이티브 PNG, 로컬 소프트웨어 렌더 미리보기, 디자인 일러스트·목업은 서로 다른 자료입니다. 노브 디자인 참조는 외형 비교이며 원본 하드웨어와의 음향적 동등성을 주장하지 않습니다.

캐비넷은 선형 축약 모델입니다. 혼합 유닛·별도 포트·다중 내부 구획·비선형 스피커 압축·룸 리버브는 포함하지 않습니다. Transpose의 약 43–46 ms 지연과 베이스 B현 −2반음에서의 어택 뭉개짐은 후속 과제입니다. Windows 퍼블리셔 서명 및 macOS Developer ID 서명·공증은 완료되지 않았습니다. 개인 Raven IR·NAM 가중치·개인 캡처 오디오는 공개 패키지에 포함하지 않으며, 검증된 CC BY 4.0 팩토리 IR 2개와 직접 가져온 User IR을 사용합니다. 무료 베타는 향후 유료화될 수 있고 무료 지원이 종료될 수 있습니다.

## English summary

The beta.2 test candidate restores the Classic room, marks retained IR slots and shared controls inactive while their microphones use modeled cabinets, switching only the deliberately selected microphone to an IR source, and gives the five Niflheimr presets descriptive names and Classic/Dual/Matrix routing. A bounded grille cache reduces repeated native draw submissions; macOS interaction still needs fresh native verification. Amp/effect selectors, detail views, tooltips, built-in presets and the EN/DE/KO manual now use Chimera names and functional descriptions. Stored model/preset IDs and ordering are retained. Required software and IR credits remain included. Existing weekly publication code is integrated with an unapproved beta.2 identity. This is not a publication approval. The new EQ workspace/analyzer in PR #52 remains outside this candidate, with a separate conditional October 23 installer target.

Open Beta 1.3.1 adds enlarged, playable amp-head panels in Classic, Dual and Matrix; model-specific knob shapes and materials; larger, clearer labels; and numeric readouts shown during adjustment or entry. Niflheimr retains 14 knobs and five channels; Brit Edge has six knobs and five input paths. Front-panel layouts cover all 26 catalog entries, while 25 amps remain selectable. The retired Iron Compact is included in layout review only. Drag to adjust, hold Shift for fine movement, or double-click / press Enter to type. DETAILS retains access to the full controls.

Signal Path opens the controls for the selected processing stage. Tone EQ and Final EQ each have 12 bands, seven filter types, a response curve and input/output spectra. Tone EQ follows rig sum and the optional post-rig gate, before POST. Final EQ follows POST, doubler and metronome, before output trim. Both start bypassed. Existing 1.3.0 CAB, IR, state-recall and real-time fixes are retained.

Consult the release attachments for the exact source revision, native test results and package evidence; these feature notes do not certify those results. The prior #51 beta.1 source report contains 21 PASS and 107 BLOCKED checks; beta.2 must recompute its own report; no accepted-gap or publication receipt existed when this source was prepared. Full Studio One/manual-host acceptance and real-instrument listening are not complete. Software-rendered previews and illustrations are not native operating-system capture evidence. Hardware equivalence, universal real-time performance and completed signing/notarization are not claimed. Existing transpose limitations remain.

## Deutsche Zusammenfassung

Der Testkandidat beta.2 ergänzt den Classic-Raum, kennzeichnet gespeicherte IR-Slots und gemeinsame Regler bei modellierter Mikrofonquelle als inaktiv; eine ausdrückliche IR-Auswahl wechselt nur die gewählte Mikrofonquelle und verteilt die fünf Niflheimr-Presets auf Classic, Dual und Matrix. Ein begrenzter Cache reduziert wiederholte Zeichenaufrufe des Gitters; die native macOS-Bedienung muss erneut geprüft werden. Amp-/Effektauswahl, Detailansichten, Tooltips, Werks-Presets und das EN/DE/KO-Handbuch verwenden Chimera-Namen und Funktionsbeschreibungen. Gespeicherte Modell-/Preset-IDs und Reihenfolgen bleiben erhalten. Erforderliche Software- und IR-Hinweise werden weiterhin mitgeliefert. Die vorhandene wöchentliche Veröffentlichungspipeline wird mit noch nicht genehmigter beta.2-Identität integriert. Der neue EQ aus PR #52 bleibt für einen getrennten Testkandidaten mit dem bedingten Ziel 23. Oktober vorgesehen.

Open Beta 1.3.1 ergänzt vergrößerte, direkt bedienbare Amp-Frontplatten in Classic, Dual und Matrix. Form, Griff, Kappe und Zeiger der Regler orientieren sich am jeweiligen Vorbild; Beschriftungen werden größer und klarer. Zahlenwerte erscheinen beim Einstellen oder bei der direkten Eingabe. Niflheimr besitzt 14 Regler und fünf Kanäle, Brit Edge sechs Regler und fünf Eingangswege. Alle 26 Katalogeinträge erhalten Frontplattenlayouts; 25 Amps bleiben auswählbar. Der ausgemusterte Iron Compact gehört nur zur Layoutprüfung. Ziehen regelt den Wert, Umschalt ermöglicht Feineinstellung, Doppelklick / Enter öffnet die Eingabe. DETAILS zeigt die vollständigen Bedienelemente.

Signal Path führt zum gewählten Bearbeitungsschritt. Tone EQ und Final EQ bieten jeweils zwölf Bänder, sieben Filtertypen, eine Frequenzgangkurve und Ein-/Ausgangsspektren. Tone EQ folgt der Rig-Summe und dem optionalen Post-Rig-Gate vor POST; Final EQ folgt POST, Doubler und Metronom vor dem Ausgangspegel. Beide beginnen im Bypass. Die CAB-, IR-, Zustands- und Echtzeitkorrekturen aus 1.3.0 bleiben enthalten.

Die genaue Quellrevision, nativen Prüfergebnisse und Paketnachweise sind den Release-Anhängen zu entnehmen; diese Funktionsbeschreibung bescheinigt keine Prüfergebnisse. Der frühere beta.1-Bericht aus #51 enthält 21 PASS und 107 BLOCKED; beta.2 benötigt eigene Nachweise; bei Vorbereitung dieses Quellstands lagen weder Freigabe noch Zustimmung zu Validierungslücken vor. Die vollständige manuelle Abnahme in Studio One und anderen Hosts sowie Hörtests mit echten Instrumenten sind nicht abgeschlossen. Software-Vorschauen und Illustrationen sind keine nativen Betriebssystem-Screenshots. Hardware-Gleichwertigkeit, unterbrechungsfreie Verarbeitung auf jedem Rechner und abgeschlossene Signierung/Notarisierung werden nicht behauptet. Die bisherigen Transpose-Grenzen bleiben bestehen.

[Published releases](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/releases) · [1.3.0 notes](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/blob/ce3d3b43a4958b1aba55226fb081276578967704/docs/OPEN_BETA_1_3_RELEASE_NOTES.md) · [1.2 notes](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/blob/ce3d3b43a4958b1aba55226fb081276578967704/docs/OPEN_BETA_1_2_RELEASE_NOTES.md) · [1.3.1 pipeline history](RELEASE_1_3_1_PIPELINE.md) · [Manual](MANUAL.html)

Copyright © 2026 RavenForge Luthier Intelligence. All rights reserved.
