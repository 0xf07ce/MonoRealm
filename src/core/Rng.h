#pragma once

#include <cstdint>

namespace monorealm
{

/** 경량 xorshift 난수 생성기 */
struct Rng
{
    uint64_t state; ///< 내부 RNG 상태(0이 아니어야 함).

    /** @param seed 초기 시드 값(0이면 1로 대체) */
    explicit Rng(uint64_t seed) : state(seed ? seed : 1) {}

    /** @return 다음 의사난수 64비트 값 */
    uint64_t next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }

    /**
     * [lo, hi) 범위 정수를 생성한다
     * @param lo 포함 하한
     * @param hi 제외 상한
     * @return 범위 내 의사난수 정수, lo >= hi면 lo
     */
    int range(int lo, int hi)
    {
        if (lo >= hi)
            return lo;
        return lo + static_cast<int>(next() % static_cast<uint64_t>(hi - lo));
    }
};

} // namespace monorealm
