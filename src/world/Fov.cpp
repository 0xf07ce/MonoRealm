/** @file */

#include "Fov.h"

namespace monorealm
{

namespace
{

// 8 octants for symmetric shadowcasting.
// Each octant transforms (row, col) into (dx, dy) relative to origin.
struct Transform
{
    int xx, xy, yx, yy;
};

constexpr Transform OCTANTS[8] = {
    { 1,  0,  0,  1},  // E-NE
    { 0,  1,  1,  0},  // N-NE
    { 0, -1,  1,  0},  // N-NW
    {-1,  0,  0,  1},  // W-NW
    {-1,  0,  0, -1},  // W-SW
    { 0, -1, -1,  0},  // S-SW
    { 0,  1, -1,  0},  // S-SE
    { 1,  0,  0, -1},  // E-SE
};

void castLight(
    int ox, int oy, int radius,
    Transform const & t,
    int row, float startSlope, float endSlope,
    std::function<bool(int, int)> const & isOpaque,
    std::function<void(int, int, float)> const & markVisible)
{
    if (startSlope < endSlope)
        return;

    float radiusSq = static_cast<float>(radius * radius);

    for (int j = row; j <= radius; ++j)
    {
        int dx = -j - 1;
        int dy = -j;
        bool blocked = false;
        float newStart = startSlope;

        for (dx = dx + 1; dx <= 0; ++dx)
        {
            // Map from octant-local (dx, dy) to world coordinates
            int mx = ox + dx * t.xx + dy * t.xy;
            int my = oy + dx * t.yx + dy * t.yy;

            float leftSlope  = (static_cast<float>(dx) - 0.5f) / (static_cast<float>(dy) + 0.5f);
            float rightSlope = (static_cast<float>(dx) + 0.5f) / (static_cast<float>(dy) - 0.5f);

            if (startSlope < rightSlope)
                continue;
            if (endSlope > leftSlope)
                break;

            // Distance check
            float distSq = static_cast<float>(dx * dx + dy * dy);
            if (distSq <= radiusSq)
                markVisible(mx, my, distSq);

            if (blocked)
            {
                if (isOpaque(mx, my))
                {
                    newStart = rightSlope;
                    continue;
                }
                else
                {
                    blocked = false;
                    startSlope = newStart;
                }
            }
            else
            {
                if (isOpaque(mx, my) && j < radius)
                {
                    blocked = true;
                    castLight(ox, oy, radius, t, j + 1, startSlope, leftSlope,
                              isOpaque, markVisible);
                    newStart = rightSlope;
                }
            }
        }

        if (blocked)
            break;
    }
}

} // anonymous namespace

void computeFov(
    int originX, int originY, int radius,
    std::function<bool(int, int)> const & isOpaque,
    std::function<void(int, int, float)> const & markVisible)
{
    // Origin is always visible
    markVisible(originX, originY, 0.0f);

    for (auto const & oct : OCTANTS)
    {
        castLight(originX, originY, radius, oct, 1, 1.0f, 0.0f,
                  isOpaque, markVisible);
    }
}

} // namespace monorealm
