#pragma once

#include <ventty/terminal/TerminalBase.h>

#include <unordered_map>

namespace monorealm
{

/** 마우스 클릭 1회 정보 (프레임 단위) */
struct MouseClick
{
    int x = 0;     ///< 클릭한 셀 X 좌표.
    int y = 0;     ///< 클릭한 셀 Y 좌표.
    bool valid = false; ///< 이번 프레임에 클릭이 있었으면 true.
};

/** ventty 콜백 기반 이벤트를 프레임 단위 폴링 API로 변환하는 어댑터 */
class InputState
{
public:
    using Key = ventty::KeyEvent::Key;

    /** ventty 키 이벤트를 수신하여 내부 상태에 기록한다 */
    void handleKey(ventty::KeyEvent const & e)
    {
        if (e.key != Key::Char && e.key != Key::None)
            _specialPressed[static_cast<int>(e.key)] = true;

        if (e.key == Key::Char && e.ch != 0)
        {
            char32_t ch = e.ch;
            if (ch >= U'A' && ch <= U'Z')
                ch = ch - U'A' + U'a';
            _charPressed[ch] = true;
        }

        if (e.shift)
            _shiftHeld = true;
    }

    /** ventty 마우스 이벤트를 수신하여 좌클릭만 기록한다 */
    void handleMouse(ventty::MouseEvent const & e)
    {
        if (e.button == ventty::MouseEvent::Button::Left
            && e.action == ventty::MouseEvent::Action::Press)
        {
            _mouseClick = {e.x, e.y, true};
        }
    }

    /** @return 이번 프레임에 해당 특수 키가 눌렸으면 true */
    bool isSpecialPressed(Key key) const
    {
        auto const it = _specialPressed.find(static_cast<int>(key));
        return it != _specialPressed.end();
    }

    /** @return 이번 프레임에 해당 문자 키가 눌렸으면 true */
    bool isCharPressed(char32_t ch) const
    {
        auto const it = _charPressed.find(ch);
        return it != _charPressed.end();
    }

    /** @return 이번 프레임의 이벤트 중 Shift가 눌려 있었으면 true */
    bool isShiftHeld() const { return _shiftHeld; }

    /** @return 이번 프레임의 좌클릭 정보 */
    MouseClick const & mouseClick() const { return _mouseClick; }

    /** @return 이번 프레임에 키 또는 마우스 입력이 있었으면 true */
    bool hasAnyInput() const
    {
        return !_specialPressed.empty() || !_charPressed.empty() || _mouseClick.valid;
    }

    /** 프레임 단위 입력 상태를 초기화한다 */
    void endFrame()
    {
        _specialPressed.clear();
        _charPressed.clear();
        _shiftHeld = false;
        _mouseClick = {};
    }

private:
    std::unordered_map<int, bool> _specialPressed;
    std::unordered_map<char32_t, bool> _charPressed;
    bool _shiftHeld = false;
    MouseClick _mouseClick;
};

} // namespace monorealm
