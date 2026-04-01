/** @file */

#include "DungeonGen.h"
#include "../core/Rng.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace monorealm
{

namespace
{

struct Rect
{
    int x, y, w, h;

    int centerX() const { return x + w / 2; }
    int centerY() const { return y + h / 2; }
};

struct BspNode
{
    Rect area;
    Rect room = {0, 0, 0, 0};
    int left = -1;
    int right = -1;
};

constexpr int MIN_LEAF_SIZE = 8;
constexpr int MIN_ROOM_SIZE = 4;
constexpr int ROOM_PADDING = 1;

void carveRoom(DungeonMap & map, Rect const & room)
{
    for (int y = room.y; y < room.y + room.h; ++y)
    {
        for (int x = room.x; x < room.x + room.w; ++x)
        {
            map.set(x, y, TileType::Floor);
        }
    }
}

void carveCorridor(DungeonMap & map, int x1, int y1, int x2, int y2, Rng & rng)
{
    int cx = x1;
    int cy = y1;

    // Randomly choose horizontal-first or vertical-first
    bool hFirst = rng.range(0, 2) == 0;

    if (hFirst)
    {
        // Horizontal then vertical
        int dx = (x2 > cx) ? 1 : -1;
        while (cx != x2)
        {
            map.set(cx, cy, TileType::Floor);
            cx += dx;
        }
        int dy = (y2 > cy) ? 1 : -1;
        while (cy != y2)
        {
            map.set(cx, cy, TileType::Floor);
            cy += dy;
        }
        map.set(cx, cy, TileType::Floor);
    }
    else
    {
        // Vertical then horizontal
        int dy = (y2 > cy) ? 1 : -1;
        while (cy != y2)
        {
            map.set(cx, cy, TileType::Floor);
            cy += dy;
        }
        int dx = (x2 > cx) ? 1 : -1;
        while (cx != x2)
        {
            map.set(cx, cy, TileType::Floor);
            cx += dx;
        }
        map.set(cx, cy, TileType::Floor);
    }
}

void splitBsp(std::vector<BspNode> & nodes, int index, Rng & rng)
{
    auto & node = nodes[index];
    auto const & a = node.area;

    if (a.w < MIN_LEAF_SIZE * 2 && a.h < MIN_LEAF_SIZE * 2)
        return;

    bool splitH;
    if (a.w < MIN_LEAF_SIZE * 2)
        splitH = true;
    else if (a.h < MIN_LEAF_SIZE * 2)
        splitH = false;
    else
        splitH = rng.range(0, 2) == 0;

    if (splitH)
    {
        int splitAt = rng.range(MIN_LEAF_SIZE, a.h - MIN_LEAF_SIZE + 1);
        BspNode leftNode;
        leftNode.area = {a.x, a.y, a.w, splitAt};
        BspNode rightNode;
        rightNode.area = {a.x, a.y + splitAt, a.w, a.h - splitAt};

        int li = static_cast<int>(nodes.size());
        nodes.push_back(leftNode);
        int ri = static_cast<int>(nodes.size());
        nodes.push_back(rightNode);

        // Re-acquire reference after push_back (may invalidate)
        nodes[index].left = li;
        nodes[index].right = ri;

        splitBsp(nodes, li, rng);
        splitBsp(nodes, ri, rng);
    }
    else
    {
        int splitAt = rng.range(MIN_LEAF_SIZE, a.w - MIN_LEAF_SIZE + 1);
        BspNode leftNode;
        leftNode.area = {a.x, a.y, splitAt, a.h};
        BspNode rightNode;
        rightNode.area = {a.x + splitAt, a.y, a.w - splitAt, a.h};

        int li = static_cast<int>(nodes.size());
        nodes.push_back(leftNode);
        int ri = static_cast<int>(nodes.size());
        nodes.push_back(rightNode);

        nodes[index].left = li;
        nodes[index].right = ri;

        splitBsp(nodes, li, rng);
        splitBsp(nodes, ri, rng);
    }
}

void placeRooms(std::vector<BspNode> & nodes, int index, DungeonMap & map, Rng & rng)
{
    auto & node = nodes[index];

    if (node.left == -1 && node.right == -1)
    {
        // Leaf — place a room
        auto const & a = node.area;
        int maxW = a.w - ROOM_PADDING * 2;
        int maxH = a.h - ROOM_PADDING * 2;
        if (maxW < MIN_ROOM_SIZE)
            maxW = MIN_ROOM_SIZE;
        if (maxH < MIN_ROOM_SIZE)
            maxH = MIN_ROOM_SIZE;

        int rw = rng.range(MIN_ROOM_SIZE, std::min(maxW, a.w - ROOM_PADDING * 2) + 1);
        int rh = rng.range(MIN_ROOM_SIZE, std::min(maxH, a.h - ROOM_PADDING * 2) + 1);
        int rx = a.x + rng.range(ROOM_PADDING, a.w - rw - ROOM_PADDING + 1);
        int ry = a.y + rng.range(ROOM_PADDING, a.h - rh - ROOM_PADDING + 1);

        // Clamp to map bounds (leave 1-cell border)
        rx = std::max(1, std::min(rx, DungeonMap::WIDTH - rw - 1));
        ry = std::max(1, std::min(ry, DungeonMap::HEIGHT - rh - 1));
        rw = std::min(rw, DungeonMap::WIDTH - rx - 1);
        rh = std::min(rh, DungeonMap::HEIGHT - ry - 1);

        node.room = {rx, ry, rw, rh};
        carveRoom(map, node.room);
        return;
    }

    if (node.left != -1)
        placeRooms(nodes, node.left, map, rng);
    if (node.right != -1)
        placeRooms(nodes, node.right, map, rng);
}

Rect getRoom(std::vector<BspNode> const & nodes, int index)
{
    auto const & node = nodes[index];
    if (node.room.w > 0 && node.room.h > 0)
        return node.room;
    if (node.left != -1)
        return getRoom(nodes, node.left);
    if (node.right != -1)
        return getRoom(nodes, node.right);
    return node.area;
}

void connectRooms(std::vector<BspNode> & nodes, int index, DungeonMap & map, Rng & rng)
{
    auto const & node = nodes[index];
    if (node.left == -1 || node.right == -1)
        return;

    connectRooms(nodes, node.left, map, rng);
    connectRooms(nodes, node.right, map, rng);

    Rect leftRoom = getRoom(nodes, node.left);
    Rect rightRoom = getRoom(nodes, node.right);

    carveCorridor(map, leftRoom.centerX(), leftRoom.centerY(),
                  rightRoom.centerX(), rightRoom.centerY(), rng);
}

void surroundWithWalls(DungeonMap & map)
{
    for (int y = 0; y < DungeonMap::HEIGHT; ++y)
    {
        for (int x = 0; x < DungeonMap::WIDTH; ++x)
        {
            if (map.at(x, y) != TileType::Floor)
                continue;

            // Check all 8 neighbors
            for (int dy = -1; dy <= 1; ++dy)
            {
                for (int dx = -1; dx <= 1; ++dx)
                {
                    if (dx == 0 && dy == 0)
                        continue;
                    int nx = x + dx;
                    int ny = y + dy;
                    if (map.inBounds(nx, ny) && map.at(nx, ny) == TileType::Nothing)
                        map.set(nx, ny, TileType::Wall);
                }
            }
        }
    }
}

void placeDoors(DungeonMap & map, Rng & rng)
{
    // Place doors at corridor-room transitions:
    // A floor tile that has walls on two opposite sides and floors on the other two.
    for (int y = 1; y < DungeonMap::HEIGHT - 1; ++y)
    {
        for (int x = 1; x < DungeonMap::WIDTH - 1; ++x)
        {
            if (map.at(x, y) != TileType::Floor)
                continue;

            bool wallNS = (map.at(x, y - 1) == TileType::Wall && map.at(x, y + 1) == TileType::Wall);
            bool wallEW = (map.at(x - 1, y) == TileType::Wall && map.at(x + 1, y) == TileType::Wall);
            bool floorNS = (map.at(x, y - 1) == TileType::Floor && map.at(x, y + 1) == TileType::Floor);
            bool floorEW = (map.at(x - 1, y) == TileType::Floor && map.at(x + 1, y) == TileType::Floor);

            bool isDoorCandidate = (wallNS && floorEW) || (wallEW && floorNS);
            if (isDoorCandidate && rng.range(0, 3) == 0)
                map.set(x, y, TileType::Door);
        }
    }
}

} // anonymous namespace

void generateDungeon(DungeonMap & map, uint64_t seed)
{
    Rng rng(seed);

    // Fill with Nothing
    for (int y = 0; y < DungeonMap::HEIGHT; ++y)
        for (int x = 0; x < DungeonMap::WIDTH; ++x)
            map.set(x, y, TileType::Nothing);

    // BSP tree
    std::vector<BspNode> nodes;
    BspNode root;
    root.area = {0, 0, DungeonMap::WIDTH, DungeonMap::HEIGHT};
    nodes.push_back(root);

    splitBsp(nodes, 0, rng);
    placeRooms(nodes, 0, map, rng);
    connectRooms(nodes, 0, map, rng);
    surroundWithWalls(map);
    placeDoors(map, rng);

    // Collect all floor tiles to place stairs
    std::vector<std::pair<int, int>> floors;
    for (int y = 0; y < DungeonMap::HEIGHT; ++y)
        for (int x = 0; x < DungeonMap::WIDTH; ++x)
            if (map.at(x, y) == TileType::Floor)
                floors.emplace_back(x, y);

    if (floors.size() >= 2)
    {
        // Pick two floor tiles far apart for stairs
        int idxUp = rng.range(0, static_cast<int>(floors.size()));
        auto [ux, uy] = floors[idxUp];
        map.setStairsUp(ux, uy);

        // Find the farthest floor from upstairs
        int bestDist = 0;
        int bestIdx = 0;
        for (int i = 0; i < static_cast<int>(floors.size()); ++i)
        {
            auto [fx, fy] = floors[i];
            int dist = (fx - ux) * (fx - ux) + (fy - uy) * (fy - uy);
            if (dist > bestDist)
            {
                bestDist = dist;
                bestIdx = i;
            }
        }
        auto [dx, dy] = floors[bestIdx];
        map.setStairsDown(dx, dy);
    }
}

} // namespace monorealm
