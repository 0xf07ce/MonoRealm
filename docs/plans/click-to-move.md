# Click-to-Move 경로탐색

마우스 클릭(터치)으로 목표 지점까지 A* 최단경로를 계산하여 자동 이동하는 기능.
향후 안드로이드 터치 입력에도 동일하게 동작한다.

## 구조

### A* 경로탐색 — `src/core/Pathfinding.h`

Header-only template. 8방향 이동, octile 휴리스틱.

```cpp
template <typename PassableFn>
std::vector<PathCell> findPath(
    int startX, int startY, int goalX, int goalY,
    int mapWidth, int mapHeight,
    PassableFn && passable,
    int maxSearchNodes = 4096);
```

- 반환: start(미포함) ~ goal(포함) 순서의 셀 목록. 빈 벡터 = 경로 없음.
- `passable` 콜러블로 던전/오버월드 모두 대응 가능.
- 목표 셀은 passable 체크를 스킵 (적/NPC 범프 처리용).
- 비용 차등: 직선 2, 대각선 3 → 지그재그 없는 일관된 경로.

### 마우스 입력 — `src/core/InputState.h`

`MouseClick` 구조체와 `handleMouse()` 메서드. Left+Press만 기록.
`hasAnyInput()` — 키보드 또는 마우스 입력 존재 여부 (자동걷기 취소 판단).

### 자동걷기 상태머신 — `src/Game.h` / `src/Game.cpp`

| 메서드 | 역할 |
|--------|------|
| `beginAutoWalk(goalX, goalY)` | A* 경로 계산 후 자동걷기 시작 |
| `stepAutoWalk()` | 한 스텝 실행 (1턴 소모), 클릭 이동 2배속 적용 |
| `shouldInterruptAutoWalk()` | 중단 조건 확인 |
| `cancelAutoWalk()` | 상태 초기화 |
| `isAutoWalking()` | 활성 상태 확인 |

## 이동 속도 체계

### 글리프 비율 보정

글리프가 8×16 (가로:세로 = 1:2)이므로 수직 이동이 시각적으로 2배 빨라 보인다.
이를 보정하기 위해 방향별 이동 비용을 차등 적용한다.

| 방향 | 기본 비용 (`movePlayer` 내부) |
|------|------|
| 수평 (좌/우) | `MOVE_BASE_TICKS` (100) |
| 수직 (상/하) | `MOVE_BASE_TICKS × 2` (200) |
| 대각선 | `MOVE_BASE_TICKS × 3/2` (150) |

### 입력 방식별 배율

| 입력 | 배율 | 최종 수평 비용 | 최종 수직 비용 | 최종 대각 비용 |
|------|------|---------------|---------------|---------------|
| 키보드 | ×2 (0.5배속) | 200 | 400 | 300 |
| 클릭 | ×0.5 (2배속) | 50 | 100 | 75 |

클릭 이동은 추가로 100ms 프레임 간 딜레이가 적용된다.

## 인터럽트 조건

### 던전

| 조건 | 첫 스텝 | 이후 |
|------|---------|------|
| HP 감소 (피격) | O | O |
| 다음 스텝에 적/NPC | O | O |
| 시야 내 적 존재 | X | O |
| 계단 위 도착 | X | O |
| 키보드 입력 | O | O |
| 새 마우스 클릭 | 새 경로로 대체 | 새 경로로 대체 |

첫 스텝에서 적 시야/계단 인터럽트를 무시하여 적이 보이는 상황에서도
최소 1턴은 이동할 수 있도록 한다.

### 오버월드

| 조건 | 시점 |
|------|------|
| 포탈/던전 입구 도착 | 첫 스텝 이후 |
| 키보드 입력 | 즉시 |
| 새 마우스 클릭 | 새 경로로 대체 |

## 게임루프 통합

`handleDungeonInput()`, `handleOverworldInput()` 앞부분에서:

1. 키 입력 → 자동걷기 취소, 정상 키 처리로 이관
2. 마우스 클릭 → 기존 자동걷기 취소, 새 경로 계산
3. 자동걷기 중 → 100ms 딜레이 체크 → 인터럽트 체크 → `stepAutoWalk()` 실행

매 스텝은 기존 `movePlayer()` / `movePlayerOverworld()`를 호출하므로
턴 시스템, 범프 전투, 포탈 메시지 등 기존 로직을 그대로 재활용한다.

레벨 전환(`generateLevel`, `returnToOverworld`) 시 `cancelAutoWalk()`를 호출하여
모드 전환 후 잔여 경로가 실행되지 않도록 한다.

## 향후 확장

- **안드로이드 터치**: ventty `MouseEvent`가 터치를 셀 좌표로 변환하므로 추가 작업 불필요.
- **적 AI 경로탐색**: `findPath` 템플릿을 적 이동에도 재사용 가능.
- **경로 시각화**: 자동걷기 경로를 맵 위에 점선으로 표시.
