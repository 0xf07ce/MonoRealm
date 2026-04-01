# Click-to-Move 경로탐색

마우스 클릭(터치)으로 목표 지점까지 자동 이동하는 기능.

## 구조

### A* 경로탐색 — `src/core/Pathfinding.h`

Header-only template. 8방향 이동, Chebyshev 휴리스틱.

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

### 마우스 입력 — `src/core/InputState.h`

`MouseClick` 구조체와 `handleMouse()` 메서드 추가. Left+Press만 기록.
`hasAnyInput()` — 키보드 또는 마우스 입력 존재 여부 (자동걷기 취소 판단).

### 자동걷기 상태머신 — `src/Game.h` / `src/Game.cpp`

| 메서드 | 역할 |
|--------|------|
| `beginAutoWalk(goalX, goalY)` | A* 경로 계산 후 자동걷기 시작 |
| `stepAutoWalk()` | 한 스텝 실행 (1턴 소모) |
| `shouldInterruptAutoWalk()` | 중단 조건 확인 |
| `cancelAutoWalk()` | 상태 초기화 |
| `isAutoWalking()` | 활성 상태 확인 |

## 인터럽트 조건

### 던전
1. 플레이어 HP 감소 (적 공격)
2. 시야 내 적 존재
3. 다음 스텝에 적/NPC 존재
4. 계단 위에 도착
5. 아무 키 입력

### 오버월드
1. 포탈/던전 입구 위에 도착
2. 아무 키 입력

## 게임루프 통합

`handleDungeonInput()`, `handleOverworldInput()` 앞부분에서:

1. 키 입력 → 자동걷기 취소, 정상 키 처리로 이관
2. 마우스 클릭 → 기존 자동걷기 취소, 새 경로 계산
3. 자동걷기 중 → 인터럽트 체크 후 `stepAutoWalk()` 실행

매 스텝은 기존 `movePlayer()` / `movePlayerOverworld()`를 호출하므로
턴 시스템, 범프 전투, 포탈 메시지 등 기존 로직을 그대로 재활용한다.

## 향후 확장

- 안드로이드 터치: ventty `MouseEvent`가 터치를 셀 좌표로 변환하므로 추가 작업 불필요.
- 적 AI 경로탐색: `findPath` 템플릿을 적 이동에도 재사용 가능.
