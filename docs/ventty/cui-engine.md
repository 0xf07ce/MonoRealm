# CUI 엔진 설계 문서

> 이 엔진은 현재 **ventty** 라이브러리로 분리/통합되었다.
> 최신 API는 [api-usage.md](api-usage.md)를 참조한다.

ncursesw 없이 ANSI escape sequence를 직접 사용하는 터미널 기반 CUI 엔진이다.
24-bit True Color, 한글 전각/반각, 가상 윈도 시스템을 지원한다.

## 설계 배경

| 항목 | ncursesw | CUI 엔진 |
|------|----------|----------|
| 색상 | 256색 (init_pair 제한) | 24-bit True Color (16,777,216색) |
| 의존성 | libncursesw (Windows 미지원) | 없음 — ANSI escape만 사용 |
| 렌더링 | refresh() 블랙박스 diff | 직접 diff — Window dirty flag 연동 |
| 입력 | getch() UTF-8 처리 까다로움 | termios raw + 직접 UTF-8 디코딩 |
| 크로스플랫폼 | Linux/macOS만 | macOS/Linux/Windows Terminal 모두 가능 |

## 핵심 모듈

### Cell

렌더링 최소 단위. 터미널 1칸에 대응한다.

```cpp
struct Cell
{
    char32_t codepoint = U' ';
    uint32_t fg = 0xAAAAAAFF;   // 전경색 RGBA
    uint32_t bg = 0x000000FF;   // 배경색 RGBA
    uint8_t  attr = AttrNone;   // 속성 비트플래그
};
```

속성 플래그:

| 플래그 | 값 | ANSI 시퀀스 |
|--------|-----|-------------|
| AttrBold | 1 | `\033[1m` |
| AttrUnderline | 2 | `\033[4m` |
| AttrBlink | 4 | `\033[5m` |
| AttrReverse | 8 | `\033[7m` |
| AttrDim | 16 | `\033[2m` |
| AttrItalic | 32 | `\033[3m` |
| AttrStrike | 64 | `\033[9m` |

### Color

모든 색상은 `uint32_t` 0xRRGGBBAA 형식이다.

```cpp
auto c = rgb(255, 128, 0);          // 불투명 주황색
auto c2 = rgba(255, 128, 0, 128);   // 반투명 주황색
auto mid = lerpColor(a, b, 0.5f);   // 두 색 보간
auto x = Palette::xterm256(196);    // xterm 256색 호환
```

### UTF-8

Unicode East Asian Width (UAX #11) 기반 전각/반각 판정이다.

```cpp
utf8::isFullwidth(U'가');   // true — 한글은 2칸
utf8::isFullwidth(U'A');    // false — ASCII는 1칸
utf8::displayWidth(U'가');  // 2
utf8::stringWidth("A가B");  // 4 (1 + 2 + 1)
```

### Terminal

termios raw mode 진입, alternate screen 전환, ANSI escape 출력을 담당한다.

- **입력**: 화살표, F1~F12, Ctrl/Alt 조합, UTF-8 문자 입력, SGR 마우스 프로토콜
- **렌더링**: 이전/현재 프레임 diff 기반 — 변경된 셀만 출력
- **리사이즈**: `SIGWINCH` 시그널로 자동 크기 재조회

### Window

터미널 화면의 일부 영역을 독립적인 가상 윈도로 관리한다.
z-ordering, 스크롤백 버퍼, 박스 그리기를 지원한다.

### ASCII Art

스피너, 프로그레스바, 박스 문자셋, 브레일 플롯 등 터미널 UI 프리셋 모음이다.

## SSH 호환성

ANSI escape sequence는 SSH 터널을 통해 그대로 전달되므로 원격 환경에서도 동작한다.
diff 기반 렌더링이 네트워크 대역폭을 절약한다.
