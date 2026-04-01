#pragma once

#include "Tile.h"

#include <array>
#include <cstdint>

namespace monorealm
{

/** 고정 크기 던전 그리드와 시야/안개 상태 */
class DungeonMap
{
public:
    static constexpr int WIDTH = 80;
    static constexpr int HEIGHT = 40;

    /** 맵 타일과 가시성 버퍼를 초기화한다 */
    DungeonMap();

    /** @return (x, y)의 타일 타입, 범위를 벗어나면 Nothing */
    TileType at(int x, int y) const;
    /** 범위 내부일 때 (x, y)의 타일 타입을 설정한다 */
    void set(int x, int y, TileType type);
    /** @return (x, y)가 던전 경계 내부면 true */
    bool inBounds(int x, int y) const;
    /** @return (x, y)의 타일이 통과 가능하면 true */
    bool passable(int x, int y) const;

    /** @return 해당 셀이 현재 턴에서 보이면 true */
    bool isVisible(int x, int y) const;
    /** @return 해당 셀을 한 번이라도 본 적이 있으면 true */
    bool isDiscovered(int x, int y) const;
    /** @return 해당 셀의 현재 가시 밝기 */
    float brightness(int x, int y) const;

    /** 셀을 밝기 값과 함께 visible/discovered로 표시한다 */
    void setVisible(int x, int y, float bright);
    /** FOV 재계산 전 턴 단위 visible 플래그를 초기화한다(제자리 수정) */
    void clearVisible();
    /** 가시성은 유지한 채 셀을 discovered로 표시한다 */
    void markDiscovered(int x, int y);

    int stairsUpX() const { return _stairsUpX; }
    int stairsUpY() const { return _stairsUpY; }
    int stairsDownX() const { return _stairsDownX; }
    int stairsDownY() const { return _stairsDownY; }

    /** 맵 좌표계 기준 위층 계단 위치를 저장한다 */
    void setStairsUp(int x, int y);
    /** 맵 좌표계 기준 아래층 계단 위치를 저장한다 */
    void setStairsDown(int x, int y);

private:
    std::array<TileType, WIDTH * HEIGHT> _tiles;
    std::array<bool, WIDTH * HEIGHT> _visible;
    std::array<bool, WIDTH * HEIGHT> _discovered;
    std::array<float, WIDTH * HEIGHT> _brightness;
    int _stairsUpX = 0, _stairsUpY = 0;
    int _stairsDownX = 0, _stairsDownY = 0;
};

} // namespace monorealm
