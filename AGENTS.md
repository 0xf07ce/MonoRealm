# MonoRealm - Roguelike Game

## Project Overview

A roguelike game built with SDL3, rendering fixed-width bitmap fonts in a custom window (not a real terminal). Uses an ncurses-like internal API with hardware-accelerated rendering and Korean language support.

## Technical Decisions

### Core Stack
- **Language**: C++20
- **Rendering**: SDL3 with hardware-accelerated renderer
- **Font System**: Bitmap atlas (no FreeType) — half-width 8x16, full-width 16x16
- **Platforms**: macOS primary, Windows/Linux as secondary targets
- **Colors**: `uint32_t` RGBA (0xRRGGBBAA), `monorealm::Palette` for CGA 16-color + xterm256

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
├── CLAUDE.md
├── docs/                       # Detailed docs (architecture, API usage)
├── src/
│   ├── terminal.h / .cpp       # Main API (monorealm::Terminal)
│   ├── cell.h                  # Cell structure (monorealm::Cell)
│   ├── window.h / .cpp         # Virtual window (monorealm::Window)
│   ├── font.h / .cpp           # Bitmap font loader (monorealm::FontAtlas)
│   ├── color.h                 # RGBA helpers + monorealm::Palette
│   ├── input.h / .cpp          # Input types and state tracking
│   ├── renderer_sdl3.cpp       # SDL3 backend
│   └── utf8.h / .cpp           # UTF-8 utilities
├── tools/
│   ├── gen_font_atlas.py       # TTF → PNG + FNT atlas generator
│   └── requirements.txt        # Pillow, freetype-py
├── assets/                     # Font atlases (PNG + FNT)
└── examples/                   # hello.cpp, roguelike.cpp
```

## Build Instructions
```bash
# Dependencies
# macOS: brew install sdl3
# Linux: apt install libsdl3-dev
# Windows: vcpkg install sdl3

mkdir cmake-build-agent && cd cmake-build-agent
cmake ..
cmake --build .
```

## Current Task

Phase 2 진행: 턴/전투 밸런싱 및 AI 상태머신 세부 규칙 고도화

## Further Documentation

- [Architecture & Data Structures](docs/architecture.md)
- [API Usage & Font Tool](docs/api-usage.md)
