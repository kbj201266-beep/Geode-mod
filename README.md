# AI Map Designer (지오메트리 대쉬 맵 디자인 모드)

레벨 에디터에서 **버튼 한 번** 또는 **영어 한마디**로 맵을 꾸며주는 Geode 모드예요.
"make it like amethyst"라고 치면 그 맵처럼 색, 장식, 비트 펄스를 한 번에 넣어줘요.

- 대상: Geometry Dash 2.2091 + Geode 6.1.0 이상, **PC(Windows)와 안드로이드**
- 필요한 모드: Node IDs (geode.node-ids)
- 버전: v1.2.0

---

## 1. 버튼은 어디에 있나요?

**레벨 에디터 오른쪽 위**, 일시정지·설정 버튼 **왼쪽**에 있는 **빨간 동그라미 "AI" 버튼**이에요.
누르면 채팅 창이 열려요.

## 2. 스타일 6개

모든 장식은 속이 꽉 찬 사각형으로 만들고, **3겹 깊이**(뒤쪽 실루엣 / 메인 장식 / 빛나는 디테일)로 쌓아요.

| 스타일 | 이렇게 꾸며요 |
|---|---|
| **Nine Circles** | 빨강·검정·흰색. 톱니가 달린 꽉 찬 원이 돌고, 뒤에 흐린 후광 원, 비트마다 빨갛게 번쩍 |
| **Sakupen Circles** | 나인 서클 계열의 더 빡센 버전. 원이 더 많고 더 빨리 돎, 남색 배경·파란 원·빨간 가시 |
| **Slaughterhouse** | 핏빛 빨강·검정. 두 톤 톱니 이빨, 사슬에 걸린 고기 갈고리, 길게 흘러내리는 피 |
| **Tidal Wave** | 쨍한 하늘색·주황·보라. 이어진 파도 줄, 아래는 물로 채움, 위에는 물거품 |
| **Grief** | 거의 검정. 어두운 기둥 앞에 빛나는 빨강·흰색 네온 빛줄기(X자 교차도 있음) |
| **Amethyst** | 진한 보라·마젠타. 면이 있는 크리스탈 기둥이 바닥·천장에서 자라고, 떠다니는 크리스탈, 뒤에 큰 크리스탈 실루엣, 반짝이는 별 |

- 원본 레벨의 오브젝트를 복사하지 않고, 각 맵의 색·분위기·대표 장식을 최대한 비슷하게 만든 거예요.
- 같은 스타일을 다시 누르거나 `again` 이라고 치면 배치가 새로 바뀌어요.

## 3. 채팅 창 사용법 (영어 전용)

게임 글꼴은 영어만 그릴 수 있어서 채팅은 **영어 전용**이에요. 줄마다 길이를 재서 줄바꿈하기 때문에 글자가 겹치지 않아요.

| 위치 | 버튼 | 하는 일 |
|---|---|---|
| 위 | 채팅 기록 | 오른쪽 화살표로 예전 메시지를 볼 수 있어요 |
| 가운데 | 입력칸 + **Send** | 영어로 입력하고 Enter 또는 Send |
| 가운데 2줄 | 스타일 버튼 6개 | 누르는 즉시 그 스타일로 꾸며요 (AI 없이도 됨, 제일 빠름) |
| 맨 아래 | Wave / Ship / Cube | 레벨 끝에 새 구간을 만들어요 |
| 맨 아래 | Undo | 마지막 작업 되돌리기 |
| 맨 아래 | Clear AI | 모드가 넣은 장식만 전부 지우기 |
| 맨 아래 | Help | 말할 수 있는 예시 보기 |

### 이렇게 쳐보세요

| 하고 싶은 것 | 이렇게 입력 |
|---|---|
| 스타일 적용 | `make it like amethyst`, `grief instead of tidal wave` |
| 더 진하게 | `stronger colors`, `more intense`, `bolder`, `prettier` |
| 더 깔끔하게 | `calmer`, `cleaner`, `less busy` |
| 색 바꾸기 | `pink circles`, `black background`, `red spikes`, `#ff00cc blocks` |
| 장식 양 | `more crystals`, `no pulses`, `10 particles`, `max glow`, `add neon beams` |
| 원 | `more circles, spin faster` |
| 분위기로 고르기 | `make it scary`, `ocean vibe`, `something pretty`, `surprise me` |
| 배치 다시 | `again`, `new layout` |
| 구간 만들기 | `add a hard wave part 100 blocks`, `easy ship part` |
| 되돌리기 / 지우기 | `undo`, `clear` |

뭐라고 보내도 답해요. 인사, 질문("what is amethyst?"), 불만("it's ugly" → 더 진하게 다시 만듦)도 알아들어요.
스타일 이름에 오타가 조금 있어도(`nincircles`, `slaughterhose`) 알아들어요.

**블록을 선택한 상태로 말하면 그 구간만** 꾸며요. 아무것도 선택하지 않으면 레벨 전체를 꾸며요.

### AI 모드와 오프라인 모드

- **오프라인 모드** (기본, 무료): API 키가 없으면 모드 안의 영어 해석기로 동작해요.
- **Claude AI 모드** (선택): API 키를 넣으면 Claude가 어떤 문장도 알아듣고, 목록에 없는 맵이나 테마도
  그 느낌에 맞게 골라줘요. AI 요청이 실패하면 자동으로 오프라인 모드로 처리해요.

## 4. 빌드하기 (GitHub Actions, PC에 아무것도 안 깔아도 됨)

1. GitHub 저장소에 이 폴더(`AIMapDesigner`) 안의 파일을 **전부** 올려요.
   - 이번 버전에서 `src/platform.hpp`, `src/platform_win.cpp` 는 **삭제**됐어요. 저장소에 남아 있으면 지워주세요.
2. **`.github/workflows` 폴더에는 `multi-platform.yml` 하나만** 남겨요.
3. **Actions** 탭 → **Build Geode Mod** 가 돌아요 (안 돌면 **Run workflow**).
   Windows, Android32, Android64 세 개가 모두 초록 체크가 되고 **Package builds** 까지 끝나야 해요.
4. 그 실행 화면 아래 **Artifacts** 에서 **Build Output** zip을 받아요.
   안의 `aidesigner.ai-map-designer.geode` 파일 하나에 PC용과 안드로이드용이 같이 들어 있어요.
5. 설치
   - PC: 아래 폴더에 넣고 게임을 다시 켜요. (예전 버전 파일은 덮어쓰기)
     ```
     D:\SteamLibrary\steamapps\common\Geometry Dash\geode\mods
     ```
   - 안드로이드: Geode 런처의 mods 폴더에 넣어요. 보통
     `Android/media/com.geode.launcher/game/geode/mods` 예요.

## 5. Claude API 키 넣기 (선택)

1. Claude Console (https://platform.claude.com) 에서 API 키를 만들어요. (claude.ai 구독과는 별개 계정·요금이에요)
2. 게임에서 **Geode 버튼 → AI Map Designer → 설정(톱니)** → **Claude API Key** 칸에 붙여넣어요.
3. 다른 설정
   - **Model**: 기본 `claude-opus-5-5`. 더 싸게 쓰려면 `claude-haiku-5-5`.
   - **Effort**: 기본 `low` (가장 빠르고 저렴).
   - **Fast Mode**: Opus 5.5에서 답이 더 빨라지지만 가격이 2배예요.
   - **Song BPM / First Beat**: 펄스를 노래 박자에 맞출 때 써요.

요금 참고 (100만 토큰당): Opus 5.5 입력 $4 / 출력 $20 (Fast Mode는 $8 / $40), Sonnet 5.5 $2 / $10, Haiku 5.5 $0.10 / $0.50.

> 키는 Geode 저장 폴더에 **암호화 없이** 저장돼요. 키를 다른 사람에게 보여주거나 저장 파일을 공유하지 마세요.

## 6. 알아두면 좋은 점

- **Actions 빌드가 실패하면 빨간 X 로그를 복사해서 보내주세요.**
- 작업하기 전에 레벨을 **복사본으로 백업**해 두세요. Undo 버튼은 이 모드가 한 작업만 되돌려요.
- 장식이 많아져서 레벨 하나에 수천 개의 장식 오브젝트가 들어가요. 에디터가 느려지면 `calmer` 또는 `less crystals` 처럼 줄여보세요.
- 천장 쪽 장식(크리스탈·톱니·피)은 큐브 구간에서는 화면 위쪽이라 일부만 보이고, 쉽·웨이브 구간에서 다 보여요.
- 모드가 만든 것 표시
  - 장식과 그 트리거: 그룹 **9990** / 생성한 게임플레이: 그룹 **9991** / 원 회전용 그룹: 9000~9989 중 빈 번호
  - 스타일 색 채널: **991~997** (블록 991, 블록 안쪽 992, 가시 993, 장식 994, 장식 995, 포인트 996, 뒤쪽 실루엣 997)
- 시작 색이 에디터에서 바로 안 바뀌어 보이면 플레이테스트로 확인해 보세요. 레벨 시작 지점에 색 트리거도 함께 넣어요.
- 글로우 켜기/끄기는 에디터를 다시 열어야 보일 수 있어요.
- Wave / Ship / Cube 구간은 레벨 끝에서 약 13칸 뒤에 만들어요. 레벨이 **거꾸로(중력 반전)** 또는 **미니 크기**로 끝나면
  그 사이에 파란 중력 포탈 / 초록 크기 포탈을 직접 하나 넣어주세요.

## 7. 파일 구조

| 파일 | 내용 |
|---|---|
| `mod.json` | 모드 정보와 설정 (PC + 안드로이드) |
| `CMakeLists.txt` | 빌드 설정 |
| `.github/workflows/multi-platform.yml` | GitHub Actions 빌드 (Windows, Android32, Android64) |
| `src/main.cpp` | 에디터에 AI 버튼 추가 |
| `src/DesignPopup.*` | 채팅 창 (영어, 줄바꿈 계산, 스크롤) |
| `src/StyleLibrary.*` | 스타일 6개, 색 계산 |
| `src/OfflineParser.cpp` | 오프라인 영어 대화 해석 (뭐든 답함) |
| `src/AIClient.*` | Claude API 요청·응답 |
| `src/PlanJson.*` | 디자인 계획 ↔ JSON |
| `src/DesignEngine.*`, `src/DesignDeco.cpp`, `src/DesignGenerate.cpp` | 레벨 꾸미기, 구간 만들기, 되돌리기 |
