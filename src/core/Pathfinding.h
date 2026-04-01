#pragma once

#include <algorithm>
#include <cstdint>
#include <queue>
#include <vector>

namespace monorealm
{

struct PathCell
{
    int x = 0;
    int y = 0;
};

/**
 * 8방향 A* 최단경로 탐색
 *
 * @tparam PassableFn bool(int x, int y) 형태의 통과 가능 여부 판정 콜러블
 * @param startX 출발 X
 * @param startY 출발 Y
 * @param goalX  목표 X
 * @param goalY  목표 Y
 * @param mapWidth  맵 너비
 * @param mapHeight 맵 높이
 * @param passable  통과 가능 여부 판정 함수
 * @param maxSearchNodes 최대 탐색 노드 수 (무한루프 방지)
 * @return start(미포함)~goal(포함) 순서의 경로. 경로 없으면 빈 벡터.
 */
template <typename PassableFn>
std::vector<PathCell> findPath(
    int startX, int startY,
    int goalX, int goalY,
    int mapWidth, int mapHeight,
    PassableFn && passable,
    int maxSearchNodes = 4096)
{
    if (startX == goalX && startY == goalY)
        return {};

    if (goalX < 0 || goalX >= mapWidth || goalY < 0 || goalY >= mapHeight)
        return {};

    int const totalCells = mapWidth * mapHeight;

    auto idx = [mapWidth](int x, int y) { return y * mapWidth + x; };

    // 직선 비용 2, 대각선 비용 3 에 대응하는 octile 휴리스틱
    static constexpr int COST_CARDINAL = 2;
    static constexpr int COST_DIAGONAL = 3;

    auto heuristic = [](int ax, int ay, int bx, int by)
    {
        int adx = std::abs(ax - bx);
        int ady = std::abs(ay - by);
        int mn = std::min(adx, ady);
        int mx = std::max(adx, ady);
        return mn * COST_DIAGONAL + (mx - mn) * COST_CARDINAL;
    };

    struct Node
    {
        int x;
        int y;
        int f; // g + h
        bool operator>(Node const & o) const { return f > o.f; }
    };

    std::vector<int> gCost(totalCells, INT32_MAX);
    std::vector<int> cameFrom(totalCells, -1);
    std::vector<bool> closed(totalCells, false);

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;

    int startIdx = idx(startX, startY);
    gCost[startIdx] = 0;
    open.push({startX, startY, heuristic(startX, startY, goalX, goalY)});

    int searched = 0;

    static constexpr int DX[] = {-1, 0, 1, -1, 1, -1, 0, 1};
    static constexpr int DY[] = {-1, -1, -1, 0, 0, 1, 1, 1};

    while (!open.empty() && searched < maxSearchNodes)
    {
        auto [cx, cy, cf] = open.top();
        open.pop();

        int ci = idx(cx, cy);
        if (closed[ci])
            continue;
        closed[ci] = true;
        ++searched;

        if (cx == goalX && cy == goalY)
        {
            // 경로 역추적
            std::vector<PathCell> path;
            int cur = ci;
            while (cur != startIdx)
            {
                int px = cur % mapWidth;
                int py = cur / mapWidth;
                path.push_back({px, py});
                cur = cameFrom[cur];
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (int d = 0; d < 8; ++d)
        {
            int nx = cx + DX[d];
            int ny = cy + DY[d];
            if (nx < 0 || nx >= mapWidth || ny < 0 || ny >= mapHeight)
                continue;
            int ni = idx(nx, ny);
            if (closed[ni])
                continue;
            // 목표 셀은 passable 체크 스킵 (적/NPC 범프용)
            bool isGoal = (nx == goalX && ny == goalY);
            if (!isGoal && !passable(nx, ny))
                continue;
            bool diagonal = (DX[d] != 0 && DY[d] != 0);
            int newG = gCost[ci] + (diagonal ? COST_DIAGONAL : COST_CARDINAL);
            if (newG < gCost[ni])
            {
                gCost[ni] = newG;
                cameFrom[ni] = ci;
                int h = heuristic(nx, ny, goalX, goalY);
                open.push({nx, ny, newG + h});
            }
        }
    }

    return {}; // 경로 없음
}

} // namespace monorealm
