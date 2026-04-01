#pragma once

#include "../core/Color.h"

#include <cstdint>
#include <string>

namespace monorealm
{

/** 오버월드/던전 모드에서 사용하는 플레이어 런타임 데이터 */
struct Player
{
    int x = 0; ///< 현재 월드 X 좌표(셀 단위).
    int y = 0; ///< 현재 월드 Y 좌표(셀 단위).
    int hp = 20; ///< 현재 체력.
    int maxHp = 20; ///< 최대 체력.
    int attack = 10; ///< 공격 계수.
    int defense = 6; ///< 방어 계수.
    int evasion = 5; ///< 회피 계수.
    int speed = 100; ///< 행동 속도 기준값(클수록 빠름).
    int ticksUntilTurn = 0; ///< 다음 행동 가능 시점까지 남은 타임라인 틱.
    int depthLevel = 1; ///< 현재 던전 깊이(1부터 시작).
    char32_t glyph = U'@'; ///< 맵에 렌더링할 글리프.
    Color color = Palette::YELLOW; ///< 렌더링 색상.
    std::string name = "용사"; ///< 현지화된 플레이어 이름.

    int overworldX = 64; ///< 던전에서 나올 때 복귀할 X 좌표.
    int overworldY = 64; ///< 던전에서 나올 때 복귀할 Y 좌표.
    int overworldWorldId = 0; ///< 던전에서 나올 때 복귀할 월드 ID.
};

} // namespace monorealm
