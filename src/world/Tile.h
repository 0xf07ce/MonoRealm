#pragma once

#include "../core/Color.h"

#include <cstdint>

namespace monorealm
{

/** 던전 타일 분류 */
enum class TileType : uint8_t
{
    Nothing = 0,
    Floor,
    Wall,
    Door,
    StairsDown,
    StairsUp,
};

/** 타일 타입 하나에 대한 렌더링 페이로드 */
struct TileAppearance
{
    char32_t glyph; ///< 터미널에 표시할 글리프.
    Color fg; ///< 전경색.
    Color bg; ///< 배경색.
};

/**
 * 던전 타일의 렌더링 표현을 반환한다
 * @param type 타일 타입
 * @return 글리프 + 전경/배경 색상
 */
inline TileAppearance tileAppearance(TileType type)
{
    switch (type)
    {
        case TileType::Floor:
            return {U'.', Palette::DARK_GRAY, Palette::BLACK};
        case TileType::Wall:
            return {U'#', Palette::GRAY, Palette::BLACK};
        case TileType::Door:
            return {U'+', Palette::DARK_YELLOW, Palette::BLACK};
        case TileType::StairsDown:
            return {U'>', Palette::WHITE, Palette::BLACK};
        case TileType::StairsUp:
            return {U'<', Palette::WHITE, Palette::BLACK};
        default:
            return {U' ', Palette::BLACK, Palette::BLACK};
    }
}

/**
 * 타일이 이동 가능한지 확인한다
 * @param type 타일 타입
 * @return 통과 가능한 타일이면 true
 */
inline bool tilePassable(TileType type)
{
    switch (type)
    {
        case TileType::Floor:
        case TileType::Door:
        case TileType::StairsDown:
        case TileType::StairsUp:
            return true;
        default:
            return false;
    }
}

/**
 * 타일이 시야를 막는지 확인한다
 * @param type 타일 타입
 * @return 투명(시야 통과) 타일이면 true
 */
inline bool tileTransparent(TileType type)
{
    switch (type)
    {
        case TileType::Floor:
        case TileType::StairsDown:
        case TileType::StairsUp:
            return true;
        case TileType::Door:
            return true;
        default:
            return false;
    }
}

} // namespace monorealm
