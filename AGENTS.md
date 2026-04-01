# MonoRealm - Roguelike Game

## Project Overview

A Korean roguelike game built on [ventty](https://github.com/0xf07ce/ventty), a hardware-accelerated terminal rendering library. Renders fixed-width bitmap fonts (half-width 8×16, full-width 16×16) in a custom SDL3 window with Korean language support.

## Technical Decisions

### Core Stack
- **Language**: C++20
- **Rendering**: [ventty](https://github.com/0xf07ce/ventty) — SDL3 기반 터미널 렌더링 라이브러리 (FetchContent)
- **Font System**: ventty 내장 비트맵 아틀라스 (CP437 반폭 + 한글 전폭)
- **Platforms**: macOS primary, Windows/Linux as secondary targets
- **Colors**: `ventty::Color` (24-bit RGB), `monorealm::Palette` for CGA 16-color

## Code Style

### Formatting
- C++20 standard, 4-space indent
- Allman (BSD) brace style: opening `{` always on its own line
- Single-statement `if` / `for` / `while` may omit braces; multi-statement bodies require braces
- Spaces around `*` and `&` in declarations: `int const & ref`, `Cell const * ptr`
- No spaces for unary operators in expressions: `*ptr`, `&var`, `!flag`
- Headers: `.h` (normal), `.hpp` (header-only / template-heavy)

### Naming (`readability-identifier-naming`)
- **camelCase**: functions, variables, parameters, struct/class fields
- **PascalCase**: classes, structs, enums, enum values
- **UPPER_CASE**: `static const`, `static constexpr`, namespace-scope constants
- Private/protected member variables: underscore **prefix** (`_cellWidth`)

### const Placement — East const (`misc-const-correctness`)
- `const` goes after the type it qualifies: `Type const &` not `const Type &`
- Applies to references, pointers, and local/member variables
- `auto * p = expr;` / `auto const & r = expr;` — always qualify `auto` (`readability-qualified-auto`)
- `constexpr` is unaffected (remains before the type)
- Method const stays at the end: `int size() const`

### Modern C++ Idioms
- `nullptr` not `NULL` or `0` (`modernize-use-nullptr`)
- `using` over `typedef` (`modernize-use-using`)
- `override` on virtual overrides (`modernize-use-override`)
- Prefer in-class member initialization (`modernize-use-default-member-init`)
- Range-for with `auto const &` to avoid copies (`performance-for-range-copy`)

### Include Order
1. Corresponding header (`"foo.h"`)
2. Project headers (`"bar.h"`)
3. Third-party headers (`<SDL3/SDL.h>`)
4. Standard library headers (`<string>`, `<vector>`)
- Blank line between each group

## File Structure
```
MonoRealm/
├── CMakeLists.txt
├── CLAUDE.md -> AGENTS.md
├── docs/
│   ├── architecture.md         # 아키텍처, 데이터 모델, 알고리즘
│   ├── building.md             # 빌드 가이드
│   ├── roadmap.md              # 개발 로드맵 (Phase 0–8)
│   ├── plans/                  # 기능별 설계 문서
│   └── ventty/                 # ventty 라이브러리 참조 문서
├── src/
│   ├── main.cpp                # 진입점
│   ├── Game.h / .cpp           # 게임 루프, 턴 처리, 전투, UI
│   ├── core/
│   │   ├── Color.h             # ventty::Color 별칭 + CGA 16색 팔레트
│   │   ├── InputState.h        # 프레임 단위 폴링 입력 래퍼
│   │   ├── Pathfinding.h       # A* 8방향 경로탐색 (header-only)
│   │   └── Rng.h               # xorshift 결정적 난수 생성기
│   ├── world/
│   │   ├── Tile.h              # 던전 타일 정의
│   │   ├── DungeonMap.h / .cpp # 던전 그리드 + 가시성
│   │   ├── DungeonGen.h / .cpp # BSP 던전 생성
│   │   ├── Fov.h / .cpp        # Recursive shadowcasting
│   │   ├── OverworldMap.h / .cpp   # 오버월드 맵 + 포탈
│   │   └── OverworldTerrain.h  # 오버월드 타일 분류/외형
│   └── actor/
│       ├── Actor.h             # 공통 액터 스탯
│       ├── Player.h            # 플레이어 상태
│       ├── Enemy.h / .cpp      # 적 다형성 + AI 상태머신
│       └── Npc.h / .cpp        # NPC 다형성 + 상호작용
├── assets/worlds/              # 오버월드 맵 PNG (world1~3.png)
├── platform/macos/             # Info.plist, 앱 아이콘
└── tools/                      # gen_app_icon.py
```

## Build Instructions
```bash
# Dependencies
# macOS: brew install sdl3
# Linux: apt install libsdl3-dev
# Windows: vcpkg install sdl3

# Debug — 일반 executable
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build

# Release — macOS .app 번들
cmake -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

## Current Task

Phase 2 진행: 턴/전투 밸런싱 및 AI 상태머신 세부 규칙 고도화

## Further Documentation

- [Architecture & Data Structures](docs/architecture.md)
- [Development Roadmap](docs/roadmap.md)
- [Build Guide](docs/building.md)
- [ventty API Usage](docs/ventty/api-usage.md)
