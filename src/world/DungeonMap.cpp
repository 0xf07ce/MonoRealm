/** @file */

#include "DungeonMap.h"

namespace monorealm
{

DungeonMap::DungeonMap()
{
    _tiles.fill(TileType::Nothing);
    _visible.fill(false);
    _discovered.fill(false);
    _brightness.fill(0.0f);
}

TileType DungeonMap::at(int x, int y) const
{
    if (!inBounds(x, y))
        return TileType::Nothing;
    return _tiles[y * WIDTH + x];
}

void DungeonMap::set(int x, int y, TileType type)
{
    if (inBounds(x, y))
        _tiles[y * WIDTH + x] = type;
}

bool DungeonMap::inBounds(int x, int y) const
{
    return x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT;
}

bool DungeonMap::passable(int x, int y) const
{
    return inBounds(x, y) && tilePassable(at(x, y));
}

bool DungeonMap::isVisible(int x, int y) const
{
    if (!inBounds(x, y))
        return false;
    return _visible[y * WIDTH + x];
}

bool DungeonMap::isDiscovered(int x, int y) const
{
    if (!inBounds(x, y))
        return false;
    return _discovered[y * WIDTH + x];
}

float DungeonMap::brightness(int x, int y) const
{
    if (!inBounds(x, y))
        return 0.0f;
    return _brightness[y * WIDTH + x];
}

void DungeonMap::setVisible(int x, int y, float bright)
{
    if (!inBounds(x, y))
        return;
    int idx = y * WIDTH + x;
    _visible[idx] = true;
    _discovered[idx] = true;
    _brightness[idx] = bright;
}

void DungeonMap::clearVisible()
{
    _visible.fill(false);
    _brightness.fill(0.0f);
}

void DungeonMap::markDiscovered(int x, int y)
{
    if (inBounds(x, y))
        _discovered[y * WIDTH + x] = true;
}

void DungeonMap::setStairsUp(int x, int y)
{
    _stairsUpX = x;
    _stairsUpY = y;
    set(x, y, TileType::StairsUp);
}

void DungeonMap::setStairsDown(int x, int y)
{
    _stairsDownX = x;
    _stairsDownY = y;
    set(x, y, TileType::StairsDown);
}

} // namespace monorealm
