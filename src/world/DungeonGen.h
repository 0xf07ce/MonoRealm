#pragma once

#include "DungeonMap.h"

#include <cstdint>

namespace monorealm
{

/**
 * BSP를 사용해 절차적 던전 층 하나를 생성한다
 * @param map 목적지 던전 맵(제자리 수정)
 * @param seed 결정적 생성을 위한 RNG 시드
 */
void generateDungeon(DungeonMap & map, uint64_t seed);

} // namespace monorealm
