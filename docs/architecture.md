# 아키텍처

## 런타임 레이어

1. **ventty** (외부 라이브러리) — 터미널 렌더링, 입력, 윈도 관리. 상세는 [ventty/](ventty/) 참조.

2. **core/** — 게임 전용 유틸리티
   - `Color.h`: RGBA 패킹 + 팔레트 상수
   - `Rng.h`: xorshift 기반 결정적 난수 생성기
   - `InputState.h`: 프레임 단위 폴링 입력 래퍼

3. **world/** — 월드/맵
   - `DungeonMap`: 고정 크기 타일 그리드 + 가시성 상태
   - `DungeonGen`: BSP 기반 절차적 던전 생성
   - `Fov`: recursive shadowcasting + 밝기 계산
   - `OverworldMap`: PNG 기반 지형 맵 + 포탈 데이터

4. **actor/** — 액터
   - `Player`: 플레이어 런타임 상태
   - `Actor`: 공통 전투/타임라인 스탯
   - `Enemy`: 적 다형성 + AI 상태머신
   - `Npc`: NPC 다형성 + 상호작용

5. **Game** — 메인 컨트롤러
   - 모드 전환 (`Overworld` / `Dungeon`)
   - 턴 타임라인 (`ticksUntilTurn`) + 행동 비용 모델
   - 전투 해결, AI 상태 전이, UI/로그 렌더링

## 데이터 모델

### 던전 가시성

| 상태 | 밝기 | 설명 |
|------|------|------|
| 현재 시야 내 | 15%~100% | 거리에 따른 이차 감쇠 |
| 기억 (과거 시야) | 12% | 한 번이라도 본 타일 |
| 미탐색 | 0% | 검은색 |

### 타임라인 모델

각 액터는 `speed`와 `ticksUntilTurn`을 가진다.
행동 비용 = `baseTicks × 100 / speed`.

| 행동 | 기본 비용 |
|------|-----------|
| 이동 | 100 ticks |
| 공격 | 100 ticks |
| 대기 | 70 ticks |
| 대화 | 80 ticks |

### AI 상태머신

```
Sleeping ──(감지 + 수면 카운트 소진)──→ Chasing
Chasing  ──(HP ≤ 33%)──────────────→ Fleeing
Fleeing  ──(HP ≥ 50%)──────────────→ Chasing
```

상태 전이는 `Game::processEnemyTurn`에서 가시성과 HP 임계값으로 판정한다.

## 핵심 알고리즘

### BSP 던전 생성 (`DungeonGen.cpp`)

```
1. 80×40 맵을 Nothing으로 초기화
2. BSP 트리로 영역 재귀 분할 (최소 리프 8×8)
3. 각 리프에 랜덤 크기 방 배치 (최소 4×4, 패딩 1)
4. 형제 노드의 방 중심점을 L자 복도로 연결
5. 바닥 인접 Nothing 셀을 Wall로 변환
6. 복도-방 전환점에 확률적 Door 배치
7. 상행 계단 랜덤 배치, 하행 계단은 최대 거리 지점
```

### Recursive Shadowcasting (`Fov.cpp`)

```
1. 원점(플레이어)은 항상 보임
2. 8개 옥턴트 각각에 대해:
   a. 행(row)을 1부터 반경까지 순회
   b. 각 행의 셀에 대해 기울기(slope)로 가시 범위 판정
   c. 불투명 셀을 만나면 재귀 분기 (그림자 생성)
3. 보이는 셀마다 거리² 기반 밝기 계산
   - 이차 감쇠: brightness = 0.15 + (1 − d²/r²)² × 0.85
```

## 소스 구조

```
src/
├── core/
│   ├── Color.h                # RGBA 유틸 + Palette
│   ├── Rng.h                  # 난수 생성기
│   └── InputState.h           # 입력 상태 래퍼
├── world/
│   ├── Tile.h                 # 던전 타일 정의
│   ├── DungeonMap.h/cpp       # 던전 그리드 + 가시성
│   ├── DungeonGen.h/cpp       # BSP 던전 생성
│   ├── Fov.h/cpp              # Recursive shadowcasting
│   ├── OverworldTerrain.h     # 오버월드 타일 분류/외형
│   └── OverworldMap.h/cpp     # 오버월드 맵 + 포탈
├── actor/
│   ├── Actor.h                # 공통 액터 스탯
│   ├── Player.h               # 플레이어 상태
│   ├── Enemy.h/cpp            # 적 다형성 + AI 상태
│   └── Npc.h/cpp              # NPC 다형성 + 상호작용
├── Game.h/cpp                 # 게임 루프/모드/턴/전투
└── main.cpp                   # 진입점
```
