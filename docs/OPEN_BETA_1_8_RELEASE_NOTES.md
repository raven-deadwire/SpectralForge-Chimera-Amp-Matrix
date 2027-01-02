# SpectralForge Chimera — Open Beta 1.8

**Version 1.8.0-beta.1 · Windows / macOS / Linux · 공개 준비 중**

공개된 1.7.0-beta.1(2026-12-06 KST) 이후 main에 통합된 작업을 묶은 베타입니다. 만료일은 **2027-12-31 23:59 KST**입니다. 아직 공개되지 않았습니다. 이 소스 그대로의 Windows·macOS·Linux 자동 검증을 통과하고, 아래 알려진 한계를 공개한 상태로 소유자가 공개를 승인해야 공개됩니다([후보 기록](RELEASE_1_8_0_CANDIDATE.md)).

선택 가능 모델은 1.7.0-beta.1과 같은 138개입니다(AMP 36, PRE 51, POST 39, CREATIVE 9, SYNTH 3). 새 파라미터는 모두 기존 파라미터 뒤에 추가되어 기존 파라미터의 ID·순서·기본값은 그대로입니다. 자동 시험은 실제 악기 DI·DAW·청음 검증을 대신하지 않습니다.

## 기존 프로젝트에 영향이 있는 변경

### 캐비넷 파일 IR의 레벨이 세션 샘플레이트와 무관해짐

1.7.0-beta.1까지는 같은 설정이 96 kHz 세션에서 약 3 dB 크고 44.1 kHz 세션에서 약 0.5 dB 작았습니다(48 kHz 대비). 캐비넷이 **파일 IR**을 쓸 때만 그랬습니다: 팩토리 IR 2종(V30 / SM57, Jensen / SM57)과 사용자가 불러온 IR입니다. 이제 어느 샘플레이트에서나 48 kHz 세션과 같은 레벨로 재생됩니다.

**48 kHz가 아닌 세션을 이 버전으로 열면 레벨이 달라집니다.** 저장된 값은 바뀌지 않습니다.

| 세션 샘플레이트 | 파일 IR을 쓰는 리그의 레벨 (이전 대비) |
| --- | --- |
| 48 kHz | 변화 없음 |
| 44.1 kHz | 약 0.5–0.6 dB 커짐 (불러온 IR에 따라 1 dB까지) |
| 88.2 kHz | 약 2.6 dB 작아짐 |
| 96 kHz | 약 3.0 dB 작아짐 |
| 192 kHz | 약 6.0 dB 작아짐 |

- 이전 음량이 필요하면 OUTPUT LEVEL이나 캐비넷의 마이크 레벨로 되돌릴 수 있습니다.
- 캐비넷 뒤의 POST 이펙트 가운데 스레숄드가 있는 것(컴프레서 등)은 달라진 레벨을 받습니다.
- 영향이 없는 경우: 48 kHz 세션, 모델링 캐비넷, 캐비넷을 끈 경우, 캐비넷의 "Filters only", 플러그인이 내보낸 캐비넷 응답을 다시 불러온 경우. 이들은 원래 샘플레이트에 따라 레벨이 달라지지 않았습니다.
- 세션의 샘플레이트를 바꿔도 이제 레벨이 유지됩니다.
- Auto Set이 팩토리 IR을 고를 때 쓰는 모델도 같은 규칙을 따릅니다.

기록: [CAB_IR_RATE_LEVEL.md](CAB_IR_RATE_LEVEL.md).

### 앰프와 이펙트의 표시 이름이 바뀜

AMP 12개, PRE 27개, POST 14개의 이름이 바뀌었습니다. 이름만 바뀌었고 저장된 모델 번호, 파라미터 ID, 팩토리 프리셋 제목은 그대로입니다. DAW의 자동화 목록에 보이는 앰프 파라미터 이름도 새 이름을 따릅니다.

| 구분 | 이전 이름 → 새 이름 |
| --- | --- |
| AMP | Brit Edge → Albion 45, Tight 515 → VIVØ, Wide Rect → Dual Kiln, Liquid Lead → Marked IV, Iron Tube → Vesper VR, Solid Punch → Rail 800, Modern Bass → Obsidian 751, Taste Punch → Teuton 900, Classic Tube → Vesper CL, Hot Lead → Sable 100, Special Edition → Foundry 670, Bluestack 100 → Plexus 87 |
| PRE 드라이브 | Green Drive → Green Howl, Gold Drive → Aurum, Bass DI → NoAmp DI, Micro Bass → Onyx B3, Yellow Asym → Solar Drive, Plus Drive → Cross 104, Dual Circuit → Angry Blue |
| PRE 퍼즈 | Big Sustain → Blackwing Pi, Round Fuzz → Full Circle, Vintage Fuzz → Bent II, Wool Bass → Mammoth Wool, Gated Fuzz → Fuzz Foundry |
| PRE 부스트 | Treble Lift → Rangecrown, Micro Lift → Micro 133, Echo Lift → Echo Pre, Tight Boost → XXXIII |
| PRE 컴프레서 | Studio VCA → Clockwork 87, Red OTA → Red Squeeze, Studio FET → Falcon 76 |
| PRE 필터 / 와우 | Q Sweep → Q Tide, Band Sweep → Mu III, Reverse Sweep → Mu III Down, Bass Envelope → Deep 82, Multi Wah → Q 535 |
| PRE 그 밖 | Classic Chorus → Azure Chorus, Seven EQ → 7th One, Pitch Bend → Red Arc |
| POST 다이내믹스 / 프리앰프 / EQ | Studio FET → FET Limiter, Opto Level → Optical Level, Console Colour → Iron Colour, Transformer Blue → Blue Channel, Console EQ → Console Four, Colour Shelves → Inductor EQ |
| POST 모듈레이션 | Classic Chorus → Azure Chorus, Throb Vibe → Lunar Vibe, Ring Bell → Ring Forge |
| POST 딜레이 / 리버브 | Precision Delay → Vector 229, Tape Echo → Orbit 201, Analog Echo → Memory Trail, Studio Plate → Steel 140, Concert Hall → Hall 224 |

### POST 리버브의 자동 KEY

저장된 값은 그대로지만, 리버브의 KEY를 MIDI나 연주에서 찾도록 켠 프로젝트는 잡히는 키가 달라질 수 있습니다.

- **MIDI에서:** 누르고 있는 음을 채널별로 구분합니다. 여러 채널에서 같은 음을 누를 때 한 채널의 노트 오프가 다른 채널의 음을 놓지 않습니다([기록](POST_REVERB_KEY_MIDI.md)).
- **연주에서(AUTO):** 가장 낮은 음을 A1(55 Hz)이 아니라 A0(27.5 Hz)부터 듣습니다. 베이스의 낮은 E와 5현의 낮은 B가 기음으로 잡힙니다([기록](POST_REVERB_KEY_AUTO.md)).

### 이전 프로젝트와 되돌리기

- 5슬롯 PRE 보드를 쓰던 프로젝트는 6–10번이 빈 SERIAL로 열리고 순서와 지연이 그대로입니다. 보드 도입 전 프로젝트는 보드를 켜거나 편집할 때까지 예전 PRE로 동작합니다.
- POST는 SERIAL로, 새 리그 페이더는 0 dB로, Bass 8×10은 꺼진 상태로 열립니다. 새 파라미터는 모두 기존 파라미터 뒤에 추가됩니다(버전 힌트 55–59).
- **이전 버전으로 되돌릴 때:** 새 버전에서 저장한 프로젝트를 1.7.0-beta.1에서 열면 병렬 라우팅, PRE 6–10번, POST Case 배치, 리그 페이더가 복원되지 않습니다. 새 버전에서 저장하기 전에 프로젝트를 백업해야 합니다.

## 주요 변경

### Studio 화면

- 상단 탭이 PRE, HEAD, CAB, DYNAMICS, POST, FINAL EQ, CREATIVE, SYNTH 여덟 개로 정리됐습니다. TONE EQ는 하단 바로가기나 ROUTING에서 엽니다. 이전 화면은 SETTINGS → Show compact layout으로 열 수 있습니다.
- Náströnd와 Niflheimr는 전용 OPEN AMP 화면을 갖습니다.

### PRE 페달보드

- **5슬롯에서 10슬롯으로** 늘었습니다. SERIAL은 1–10번을 차례로 지나고, PARALLEL은 같은 입력을 A(1–5)와 B(6–10)에 보내 지연을 맞춘 뒤 A / B 비율로 섞습니다. 비율은 자동화할 수 있습니다.
- Studio 화면의 보드는 실제 페달보드처럼 **오른쪽에서 왼쪽으로** 흐릅니다. IN은 오른쪽 위, RIG는 왼쪽 아래입니다. 슬롯 번호와 처리 순서는 그대로입니다. 컴팩트 화면은 왼쪽부터 1번입니다.
- 페달 51종이 각각의 케이스와 조작부를 갖습니다. REPLACE로 모델을 바꾸고, 그림을 끌어 옮기고, 노브를 더블클릭해 숫자를 입력합니다.
- Manual Wah, Power Wah, Q 535, Red Arc는 위아래 두 칸을 씁니다.
- Matrix LOW 탭은 0–10 어느 위치에서나 고를 수 있습니다. PARALLEL에서는 1–5가 A, 6–9가 B, 10이 합친 신호입니다.
- PARALLEL에서는 Auto Set이 부스트를 자동으로 넣지 않습니다.
- Studio 화면의 Clockwork 87, Falcon 76, Variable Mu는 전면의 램프와 바늘이 실제 게인 감쇄량을 따라 움직입니다. 전에는 그림이었습니다.

### POST 랙

- 모든 위치에서 여섯 종류의 랙을 고를 수 있고 네 대가 한 화면에 보입니다. 39종이 각각의 전면 패널을 갖습니다.
- **PARALLEL**은 같은 신호를 CASE A와 CASE B에 보내 지연을 맞춰 섞습니다. 랙은 설정을 유지한 채 다른 Case로 옮길 수 있습니다.
- Undo와 Redo는 순서와 함께 그 편집이 바꾼 종류, 전원, 표시 여부, Case를 되돌립니다. 바이패스만 누른 것은 기록하지 않습니다.
- CREATIVE는 네 슬롯을 전용 탭에서 편집합니다. ROUTING에서 위치를 정합니다.
- 컴프레서, 프리앰프, EQ의 입력·출력 레벨 미터는 VU 미터처럼 약 300 ms에 걸쳐 움직입니다. 전에는 낮은 음에서 바늘이 떨리고 음높이에 따라 값이 달라졌습니다. 소리가 없을 때 프리앰프와 EQ 미터가 최대로 켜지던 오류도 고쳤고, 랙 바늘 미터의 글자는 지금 보이는 값(GR, VU, dBFS)으로 나옵니다. 소리는 그대로입니다.

### MIXER

- 별도 창에서 입출력 게인과 리그별 페이더, 미터, 뮤트, 솔로, 위상, 룸 송신을 조절합니다. 리그 페이더 세 개(−60 ~ +12 dB)는 자동화할 수 있습니다.
- 마스터에 리미터와 CEILING, 게인 감쇄량, 단기·통합 라우드니스(LUFS), 최대 트루피크(dBTP)가 보입니다. CLEAR SOLO는 현재 모드의 솔로만 풉니다.

### 그 밖

- 모델링 캐비넷에 Bass 8×10이 추가됐습니다. Bass 6×10은 그대로 남아 있습니다.
- CREATIVE에 팩토리 프리셋 19개가 생겼고 슬롯별로 파일 저장, 불러오기, 되돌리기를 할 수 있습니다.
- SYNTH에 EASY 화면이 생겼습니다.
- ROOM + SPACE에서 룸 크기를 프리셋으로 고를 수 있습니다.
- 튜너를 열면 어느 화면에서든 위쪽 작은 제목이 TUNER로 나옵니다. 전에는 다른 화면의 제목이 나오거나 제목이 숨겨졌습니다.
- SYNTH REC: 오디오 처리가 녹음 버퍼를 쓰는 동안 그 버퍼가 해제될 수 있던 문제를 고쳤습니다([기록](SYNTH_INPUT_CAPTURE.md)).

기록: [PEDAL_BOARD_DSP.md](PEDAL_BOARD_DSP.md), [POST_FOUR_SLOTS.md](POST_FOUR_SLOTS.md), [CREATIVE_PAGE.md](CREATIVE_PAGE.md), [SYNTH_PAGE.md](SYNTH_PAGE.md), [CAB_LAYOUT_V3.md](CAB_LAYOUT_V3.md).

## 알려진 한계

- 실제 기타·베이스 DI 청음과 실제 DAW·오디오 장치 수용 시험은 하지 않았습니다.
- 퍼블리셔 서명과 macOS 공증은 없습니다. 공개 조건은 아직 정해지지 않았습니다.
- 파일 IR의 레벨 변경은 생성한 신호(110 Hz–5 kHz 정현파 5개)로 쟀습니다. 44.1, 88.2, 96, 192 kHz에서 48 kHz 대비 0.15 dB 이내입니다. 실제 DAW에서 두 샘플레이트로 세션을 열어 듣는 확인은 하지 않았습니다.
- 5 kHz 위에서는 샘플레이트에 따른 음색 차이가 조금 남아 있습니다. 레벨만 맞췄습니다.
- 176.4와 384 kHz는 재지 않았습니다.
- **PARALLEL PRE에서 모델, 순서, 라우팅을 바꾸면 소리가 잠깐 끊깁니다.** 클릭을 막으려고 5 ms 동안 줄였다가 새 지연이 찬 뒤 다시 올립니다. 공백은 보드 지연에 10 ms를 더한 길이입니다. 48 kHz에서 일반 페달은 약 11 ms, 지연이 긴 옥타버가 있으면 약 53 ms입니다. SERIAL에서 바꿀 때는 이 페이드가 없어 클릭이 날 수 있습니다. 연주 중에는 바꾸지 않는 것이 좋습니다.
- PRE와 POST에는 분기와 합류가 하나씩만 있습니다. 자유 배선이나 피드백 연결은 없습니다.
- 새 화면과 병렬 라우팅은 자동 시험과 생성한 신호로만 확인했습니다. Studio One 등 실제 DAW, 오디오 장치, 청음 확인은 하지 않았습니다.
- 네 슬롯을 모두 쓰는 POST는 CPU를 많이 씁니다. 공유 Linux 시험 기기 한 대에서 48 kHz / 64 샘플은 코어 하나의 약 84 %였고, 96 kHz / 128 샘플은 181–197 %로 실시간 처리를 넘었습니다.
- 매뉴얼의 화면 캡처 일부는 이전 화면입니다. 새 독일어·한국어 문구의 원어민 검토가 남아 있습니다.
- 1.7.0-beta.1 노트에 적힌 한계는 그대로입니다.

실행하지 않은 검사는 통과로 보고하지 않습니다.
