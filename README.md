# MonoRealm

한글 로그라이크 게임입니다.
[ventty](https://github.com/ventty-studio/ventty) 터미널 렌더링 라이브러리를 기반으로 하며, 모든 텍스트를 한글로 표시합니다.

<!-- TODO: 스크린샷 추가 -->
<!-- ![screenshot](docs/screenshot.png) -->

## About

이 프로젝트는 [Claude Code](https://docs.anthropic.com/en/docs/claude-code)를 활용한
프롬프트 엔지니어링, 컨텍스트 엔지니어링, 하네스 엔지니어링만으로 구현되고 있습니다.
사람이 직접 코드를 작성하지 않으며, AI 코딩 에이전트의 한계를 시험하는 실험 프로젝트입니다.

## Features

- **BSP 던전 생성** — 재귀 분할 → 방 배치 → L자 복도 → 문/계단
- **Recursive Shadowcasting FOV** — 8옥탄트 대칭, 거리 기반 밝기 감쇠
- **에너지 기반 턴 시스템** — `ticksUntilTurn` + `speed` 기반 행동 순서 스케줄링
- **AI 상태머신** — 수면 → 추격 → 도주
- **오버월드** — PNG 기반 월드맵, 포탈을 통한 던전 진입
- **한글 메시지** — 전투, 탐험, NPC 대화 등 모든 텍스트 한글화

## Inspirations

게임 디자인은 로그라이크 및 RPG 장르의 고전들로부터 영감을 받았습니다.

- [Rogue](https://en.wikipedia.org/wiki/Rogue_(video_game)), [NetHack](https://www.nethack.org/), [Ultima](https://en.wikipedia.org/wiki/Ultima_(series)) — 장르의 기원
- [ADOM](https://www.adom.de/), [BrogueCE](https://github.com/tmewett/BrogueCE) — 던전 설계와 전투 밸런스
- [Pixel Dungeon](https://github.com/watabou/pixel-dungeon) — 모바일 로그라이크의 간결한 UX

다만 이들 프로젝트의 소스 코드를 직접 열람하거나 차용하지는 않았습니다.
모든 구현은 장르에 대한 이해와 공개된 알고리즘 문헌(RogueBasin 등)을 바탕으로,
Claude Code가 생성한 코드로 이루어져 있습니다.

## Acknowledgments

- [ventty](https://github.com/ventty-studio/ventty) — 터미널 렌더링 엔진
- FOV 알고리즘: Björn Bergström의 [Recursive Shadowcasting](http://www.roguebasin.com/index.php/FOV_using_recursive_shadowcasting)

## License

[GPL-3.0](LICENSE)
