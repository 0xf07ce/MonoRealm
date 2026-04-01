# ventty API 사용법

MonoRealm 게임 코드에서 ventty 라이브러리를 사용하는 방법을 정리한 문서다.
게임 코드는 `monorealm` 네임스페이스, 렌더링/입력은 `ventty` 네임스페이스를 사용한다.

## 헤더

```cpp
#include <ventty/terminal/TerminalBase.h>
#include <ventty/core/Window.h>
#include <ventty/core/Color.h>
#include <ventty/core/Utf8.h>
```

## 터미널 초기화

```cpp
ventty::GfxTerminal term;
if (!term.init(80, 43, "MonoRealm", 1))
    return;

term.loadBuiltinFont();
```

- 좌표는 셀 단위(`x`, `y`)다.
- 색상은 `ventty::Color`(24-bit RGB)를 사용한다.

## 그리기

```cpp
term.clear(ventty::Color(0, 0, 0));
term.putChar(10, 5, U'@', ventty::Color(255, 255, 85), ventty::Color(0, 0, 0));
term.drawText(2, 2, "ASCII text", ventty::Color(255, 255, 255), ventty::Color(0, 0, 0));
term.fill(0, 40, 80, 3, U' ', ventty::Color(255, 255, 255), ventty::Color(0, 0, 0));
```

## 입력

```cpp
term.onKey([&](ventty::KeyEvent const & ev)
{
    if (ev.key == ventty::KeyEvent::Key::Escape)
        term.quit();
});

while (term.pollEvent()) ;  // 이벤트 펌프 — onKey 콜백 호출
```

## 가상 윈도우

```cpp
auto * msg = term.createWindow(0, 40, 80, 3);
msg->enableScroll(200);
ventty::Style style{ventty::Color(255, 255, 255), ventty::Color(0, 0, 0)};
msg->drawText(1, 0, "메시지", style);
msg->print("로그 라인\n", style);
```

## 메인 루프

```cpp
while (term.isRunning())
{
    while (term.pollEvent()) ;

    // 게임 상태 업데이트...

    term.clear();
    // 월드/UI 그리기...

    term.render();
}
```

## 참고

- `GfxTerminal::basePath()`로 실행파일 기준 에셋 경로를 구할 수 있다.
- UTF-8 유틸: `ventty::utf8` (`decode`, `encode`, `toCodepoints`, `fromCodepoints`).
- 전폭 문자 판정: `ventty::utf8::isFullwidth`.
