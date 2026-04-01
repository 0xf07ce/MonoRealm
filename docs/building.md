# 빌드 가이드

## 요구사항

- macOS (Apple Silicon / Intel)
- CMake 3.20+
- SDL3

```bash
brew install sdl3
```

## 빌드

```bash
# Debug — 일반 executable
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build

# Release — macOS .app 번들 (아이콘, Info.plist 포함)
cmake -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

## 의존성 구조

[ventty](https://github.com/ventty-studio/ventty) 라이브러리를 CMake FetchContent로 자동 fetch한다.
로컬 개발 시 sibling 디렉토리의 ventty 소스를 직접 사용하려면 `local.cmake`에서 오버라이드:

```cmake
# local.cmake (gitignored)
set(FETCHCONTENT_SOURCE_DIR_VENTTY "${CMAKE_CURRENT_SOURCE_DIR}/../ventty")
```

## 프로젝트 구조

```
MonoRealm/
├── src/
│   ├── core/           # Rng, Color, InputState
│   ├── world/          # DungeonMap, DungeonGen, Fov, OverworldMap
│   ├── actor/          # Player, Enemy, Npc
│   ├── Game.h/cpp      # 게임 루프, 턴 처리, 전투, UI
│   └── main.cpp
├── assets/             # 월드맵 PNG
├── platform/macos/     # Info.plist, 앱 아이콘
├── tools/              # 아이콘 생성 스크립트
└── docs/               # 설계 문서, 로드맵, 진행 현황
```

## Debug vs Release 차이

| | Debug | Release |
|---|---|---|
| 출력 | `build/MonoRealm` (executable) | `build-release/MonoRealm.app` (번들) |
| assets 위치 | 실행파일 옆 `assets/` | `Contents/Resources/assets/` |
| 앱 아이콘 | 없음 | `Contents/Resources/MonoRealm.icns` |
| Info.plist | 없음 | `Contents/Info.plist` |
