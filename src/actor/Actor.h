#pragma once

#include "../core/Color.h"

#include <cstdint>
#include <string>

namespace monorealm
{

/** 플레이어, 적, NPC가 공통으로 사용하는 런타임 스탯 */
struct Actor
{
    virtual ~Actor() = default;

    int x = 0; ///< 월드 X 좌표(셀 단위).
    int y = 0; ///< 월드 Y 좌표(셀 단위).
    int hp = 0; ///< 현재 체력.
    int maxHp = 0; ///< 최대 체력.
    int attack = 0; ///< 명중 판정 및 데미지 계산에 쓰이는 공격 계수.
    int defense = 0; ///< 피격 시 데미지 경감 계수.
    int evasion = 0; ///< 회피 판정 계수 (높을수록 피하기 쉬움).
    int speed = 100; ///< 이동 속도 기준값(클수록 빠름).
    int attackSpeed = 100; ///< 공격 속도 기준값(클수록 빠름).
    int ticksUntilTurn = 0; ///< 이 액터가 행동 가능해질 때까지 남은 타임라인 틱.
    char32_t glyph = U'?'; ///< 맵에 렌더링할 표시 글리프.
    Color color = Palette::WHITE; ///< 글리프 전경색.
    std::string name; ///< 현지화된 표시 이름.

    /** @return 현재 체력이 0보다 크면 true */
    bool alive() const { return hp > 0; }
};

} // namespace monorealm
