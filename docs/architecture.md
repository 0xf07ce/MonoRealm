# 아키텍처

## 런타임 레이어

1. **ventty** (외부 라이브러리) — 터미널 렌더링, 입력, 윈도 관리. 상세는 [ventty/](ventty/) 참조.

2. **core/** — 게임 전용 유틸리티
   - `Color.h`: `ventty::Color` 별칭 + CGA 16색 팔레트 상수
   - `Rng.h`: xorshift 기반 결정적 난수 생성기
   - `InputState.h`: 프레임 단위 폴링 입력 래퍼 (키보드 + 마우스)
   - `Pathfinding.h`: A* 8방향 최단경로 탐색 (header-only template)

3. **world/** — 월드/맵
   - `DungeonMap`: 고정 크기 타일 그리드 + 가시성 상태
   - `DungeonGen`: BSP 기반 절차적 던전 생성
   - `Fov`: recursive shadowcasting + 밝기 계산
   - `OverworldMap`: PNG 기반 지형 맵 + 포탈 데이터

4. **actor/** — 액터
   - `Player`: 플레이어 런타임 상태
   - `Actor`: 공통 전투/타임라인 스탯 (`attack`, `defense`, `evasion`, `speed`, `attackSpeed`)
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

각 액터는 `speed`(이동), `attackSpeed`(공격), `ticksUntilTurn`을 가진다.
행동 비용 = `baseTicks × 100 / 해당속도`.

| 행동 | 기본 비용 | 적용 속도 | 비고 |
|------|-----------|-----------|------|
| 이동 (수평) | 100 ticks | `speed` | `MOVE_BASE_TICKS` |
| 이동 (수직) | 200 ticks | `speed` | 글리프 1:2 비율 보정 |
| 이동 (대각) | 150 ticks | `speed` | 수평·수직 중간값 |
| 공격 | 100 ticks | `attackSpeed` | `ATTACK_BASE_TICKS` |
| 대기 | 70 ticks | `speed` | `WAIT_BASE_TICKS` |
| 대화 | 80 ticks | `speed` | `TALK_BASE_TICKS` |

#### 입력 방식별 이동 속도 배율

| 입력 | 배율 | 비고 |
|------|------|------|
| 키보드 | ×2 (0.5배속) | 정밀 조작용 |
| 마우스 클릭 | ×0.5 (2배속) | 장거리 이동용, 100ms 스텝 간격 |

### 전투 공식

**명중 판정:**
- 플레이어 → 적: `hitChance = 75 + (attack - evasion) × 3`, 범위 [20%, 95%]
- 적 → 플레이어: `hitChance = 70 + (attack - evasion) × 3`, 범위 [15%, 90%]

**데미지 계산:**
- `damageMin = max(1, attack / 2)`
- `damageMax = max(damageMin + 1, attack + 1)`
- `mitigation = defense / 3`
- `damage = max(1, rand(damageMin, damageMax) - mitigation)`

**크리티컬 히트:** 명중 시 10% 확률로 1.5배 데미지

**적 종류별 전투 스탯:**

| 적 | HP | 공격 | 방어 | 회피 | 이동속도 | 공격속도 | 특징 |
|----|----|----|----|----|---------|---------|------|
| 고블린 | 6 | 4 | 1 | 6 | 110 | 120 | 빠른 연타, 높은 회피 |
| 스켈레톤 | 8 | 5 | 3 | 3 | 95 | 95 | 균형형 |
| 오크 | 12 | 8 | 5 | 1 | 80 | 70 | 느린 강타, 높은 방어 |

### AI 상태머신

```
Sleeping ──(감지 + 수면 카운트 소진)──→ Chasing
Sleeping ──(동료 경보)──────────────→ Alert
Wandering ──(플레이어 감지)──────────→ Chasing
Wandering ──(동료 경보)─────────────→ Alert
Alert ────(플레이어 감지)────────────→ Chasing
Alert ────(경보 지점 도달)───────────→ Wandering
Chasing ──(HP ≤ 33%)────────────────→ Fleeing
Chasing ──(시야 밖 5턴 경과)─────────→ Wandering
Fleeing ──(HP ≥ 50%)────────────────→ Chasing
```

상태 전이는 `Game::processEnemyTurn`에서 가시성, HP 임계값, 추격 타이머로 판정한다.

**동료 경보:** 전투 발생 시 반경 8셀 내 수면/배회 중인 적이 Alert 상태로 전환되어 전투 지점으로 접근한다.

**시야 밖 추격 지속:** Chasing 상태에서 시야를 벗어나도 `CHASE_PERSIST_TURNS`(5턴)만큼 추격을 지속한다.

## 핵심 알고리즘

### A* 경로탐색 (`Pathfinding.h`)

```
1. 8방향 이동, 비용 차등: 직선 2, 대각선 3
2. Octile 휴리스틱으로 admissible + consistent 보장
3. Open set: std::priority_queue + flat visited 배열
4. 목표 셀은 passable 체크 스킵 (적/NPC 범프 허용)
5. maxSearchNodes 상한으로 무한 탐색 방지
   - 던전(80×40): 4096 (기본값)
   - 오버월드(~512×512): 16384
```

비용 차등(직선 2, 대각선 3)으로 동일 비용 경로가 제거되어
대각선 우선 → 직선 마무리 순서의 일관된 경로가 생성된다.

### 클릭-이동 자동걷기 (`Game.cpp`)

```
1. 마우스 클릭 → 맵 좌표 변환 → findPath() 호출
2. 매 프레임 100ms 간격으로 stepAutoWalk() 실행
3. stepAutoWalk()는 movePlayer()/movePlayerOverworld() 호출
4. 인터럽트 조건 감지 시 즉시 cancelAutoWalk()
```

인터럽트 조건 (던전):
- 피격 (HP 감소)
- 시야 내 적 출현 (첫 스텝 이후)
- 다음 스텝에 적/NPC 존재
- 계단 도착 (첫 스텝 이후)
- 키보드/새 클릭 입력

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
│   ├── InputState.h           # 입력 상태 래퍼 (키보드 + 마우스)
│   └── Pathfinding.h          # A* 경로탐색 (header-only)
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
