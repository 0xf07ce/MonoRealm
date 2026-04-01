#pragma once

#include "Tile.h"

#include <cstdint>

namespace monorealm
{

/** 오버월드 모드에서 사용하는 지형 분류 */
enum class OverworldTerrain : uint8_t
{
    DeepWater = 0,
    Water,
    Sand,
    Grass,
    Forest,
    Mountain,
    Snow,
    Portal,
    DungeonEntrance,
};

/**
 * 회색조 픽셀 값을 오버월드 지형 타입으로 매핑한다
 * @param pixel PNG에서 읽은 회색조 값(0 ~ 255)
 * @return 분류된 지형 열거형 값
 */
inline OverworldTerrain classifyTerrain(uint8_t pixel)
{
    if (pixel == 255)   return OverworldTerrain::Portal;
    if (pixel == 254)   return OverworldTerrain::DungeonEntrance;
    if (pixel == 0)     return OverworldTerrain::DeepWater;
    if (pixel <= 63)    return OverworldTerrain::Water;
    if (pixel <= 95)    return OverworldTerrain::Sand;
    if (pixel <= 159)   return OverworldTerrain::Grass;
    if (pixel <= 191)   return OverworldTerrain::Forest;
    if (pixel <= 223)   return OverworldTerrain::Mountain;
    return OverworldTerrain::Snow;
}

/**
 * 오버월드 지형의 글리프/색상 표현을 반환한다
 * @param t 지형 타입
 * @return 글리프 + 전경/배경 색상
 */
inline TileAppearance overworldAppearance(OverworldTerrain t)
{
    switch (t)
    {
        case OverworldTerrain::DeepWater:
            return {U'~', Palette::DARK_BLUE, Color{0, 0, 40}};
        case OverworldTerrain::Water:
            return {U'~', Palette::BLUE, Color{0, 0, 60}};
        case OverworldTerrain::Sand:
            return {U'.', Palette::YELLOW, Palette::BLACK};
        case OverworldTerrain::Grass:
            return {U'.', Palette::GREEN, Palette::BLACK};
        case OverworldTerrain::Forest:
            return {U'T', Palette::DARK_GREEN, Palette::BLACK};
        case OverworldTerrain::Mountain:
            return {U'^', Palette::GRAY, Palette::BLACK};
        case OverworldTerrain::Snow:
            return {U'^', Palette::WHITE, Palette::BLACK};
        case OverworldTerrain::Portal:
            return {U'O', Palette::MAGENTA, Palette::BLACK};
        case OverworldTerrain::DungeonEntrance:
            return {U'>', Palette::DARK_YELLOW, Palette::BLACK};
        default:
            return {U' ', Palette::BLACK, Palette::BLACK};
    }
}

/**
 * 오버월드 지형의 이동 가능 여부를 확인한다
 * @param t 지형 타입
 * @return 플레이어가 해당 지형에 올라설 수 있으면 true
 */
inline bool overworldPassable(OverworldTerrain t)
{
    switch (t)
    {
        case OverworldTerrain::DeepWater:
        case OverworldTerrain::Mountain:
        case OverworldTerrain::Snow:
            return false;
        default:
            return true;
    }
}

} // namespace monorealm
