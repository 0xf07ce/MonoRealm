#pragma once

#include "../core/Color.h"

#include <cmath>
#include <functional>

namespace monorealm
{

/**
 * 재귀 섀도캐스팅으로 시야(FOV)를 계산한다
 * @param originX 시야 원점 X 좌표
 * @param originY 시야 원점 Y 좌표
 * @param radius 셀 단위 최대 가시 반경
 * @param isOpaque 시야 차단 셀이면 true를 반환하는 콜백
 * @param markVisible 보이는 각 셀에 대해 distance^2와 함께 호출되는 콜백
 */
void computeFov(
    int originX, int originY, int radius,
    std::function<bool(int, int)> const & isOpaque,
    std::function<void(int, int, float)> const & markVisible);

/**
 * 거리 기반 밝기 계수를 계산한다
 * @param distSq 원점으로부터의 거리 제곱
 * @param radiusSq 최대 반경의 제곱
 * @param minBrightness 가장자리에서의 최소 밝기
 * @return 0.0 ~ 1.0 범위의 밝기 계수
 */
inline float distanceBrightness(float distSq, float radiusSq, float minBrightness = 0.15f)
{
    if (radiusSq <= 0.0f)
        return 1.0f;
    float t = distSq / radiusSq;
    if (t > 1.0f)
        t = 1.0f;
    // Smooth falloff: quadratic ease-out
    float brightness = 1.0f - t * t;
    return minBrightness + brightness * (1.0f - minBrightness);
}

/**
 * Color에 밝기를 적용한다
 * @param color 원본 색상
 * @param brightness 0.0 ~ 1.0 범위의 스케일
 * @return RGB가 스케일된 색상
 */
inline Color applyBrightness(Color color, float brightness)
{
    if (brightness >= 1.0f)
        return color;
    if (brightness <= 0.0f)
        return Color{0, 0, 0};

    return Color{
        static_cast<uint8_t>(static_cast<float>(color.r) * brightness),
        static_cast<uint8_t>(static_cast<float>(color.g) * brightness),
        static_cast<uint8_t>(static_cast<float>(color.b) * brightness)
    };
}

} // namespace monorealm
