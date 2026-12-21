# 다음 공개 베타 릴리스 노트 — 초안

**아직 공개되지 않은 변경을 모아 두는 초안입니다.** 공개된 1.7.0-beta.1(2026-12-05)의 노트([OPEN_BETA_1_7_RELEASE_NOTES.md](OPEN_BETA_1_7_RELEASE_NOTES.md), [OPEN_BETA_RELEASE_NOTES.md](OPEN_BETA_RELEASE_NOTES.md))는 그 릴리스를 설명하므로 고치지 않습니다. 다음 버전의 번호, 만료일, 공개 여부는 정해지지 않았고 이 문서가 정하지 않습니다. 다음 버전의 노트를 쓸 때 아래 항목을 옮기고 이 파일을 지웁니다.

여기에는 1.7.0-beta.1 이후 main에 들어간 변경 가운데 이 문서에 적어 달라고 요청된 것만 있습니다. 그 뒤의 모든 변경을 모은 목록이 아닙니다.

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

## 알려진 한계에 더할 것

- 위 레벨 변경은 생성한 신호(110 Hz–5 kHz 정현파 5개)로 쟀습니다. 44.1, 88.2, 96, 192 kHz에서 48 kHz 대비 0.15 dB 이내입니다. 실제 DAW에서 두 샘플레이트로 세션을 열어 듣는 확인은 하지 않았습니다.
- 5 kHz 위에서는 샘플레이트에 따른 음색 차이가 조금 남아 있습니다. 레벨만 맞췄습니다.
- 176.4와 384 kHz는 재지 않았습니다.

## 패키지에 들어가는 영문 노트(`OPEN_BETA_RELEASE_NOTES.md`)에 넣을 문단

> **Changes the level of some saved projects:** a rig that plays a cabinet
> file IR (the two factory IRs, or an IR you loaded) now plays at the same
> level at every session sample rate. Until 1.7.0-beta.1 it was about 3 dB
> louder at 96 kHz and about 0.5 dB quieter at 44.1 kHz than at 48 kHz. A
> 48 kHz session is unchanged. A session at another rate changes level when
> opened with this version: about -3.0 dB at 96 kHz, -2.6 dB at 88.2 kHz,
> -6.0 dB at 192 kHz, and +0.5 to +0.6 dB at 44.1 kHz (up to 1 dB with some
> loaded IRs). Saved values are not changed; OUTPUT LEVEL or the cabinet's
> mic level restores the earlier loudness. Modelled cabinets, "Filters
> only" and re-loaded cabinet exports are not affected. Measured with
> generated tones up to 5 kHz; not checked by ear or in a DAW.

이 문단을 넣을 때, 현재 영문 노트의 "No change alters the sound of a saved project."와 한국어 노트의 "저장된 프로젝트의 소리를 바꾸는 변경은 없습니다."는 다음 버전에서는 사실이 아니므로 함께 고쳐야 합니다.
