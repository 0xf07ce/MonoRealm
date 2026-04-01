/** @file */

#include "Enemy.h"

namespace monorealm
{

// ---------------------------------------------------------------------------
// Enemy base — default chase AI
// ---------------------------------------------------------------------------

std::pair<int, int> Enemy::chooseAlertMove() const
{
    int dx = 0, dy = 0;
    if (alertX < x) dx = -1;
    else if (alertX > x) dx = 1;
    if (alertY < y) dy = -1;
    else if (alertY > y) dy = 1;
    return {dx, dy};
}

std::pair<int, int> Enemy::chooseMove(int playerX, int playerY) const
{
    int dx = 0, dy = 0;
    if (playerX < x) dx = -1;
    else if (playerX > x) dx = 1;
    if (playerY < y) dy = -1;
    else if (playerY > y) dy = 1;
    return {dx, dy};
}

std::pair<int, int> Enemy::chooseFleeMove(int playerX, int playerY) const
{
    auto [dx, dy] = chooseMove(playerX, playerY);
    return {-dx, -dy};
}

// ---------------------------------------------------------------------------
// Goblin
// ---------------------------------------------------------------------------

Goblin::Goblin(int px, int py)
{
    x = px;
    y = py;
    name = "고블린";
    glyph = U'g';
    color = Palette::GREEN;
    hp = 6;
    maxHp = 6;
    attack = 4;
    defense = 1;
    evasion = 6; // 재빠른 회피형
    speed = 110;
    attackSpeed = 120; // 빠른 연타형
}

// ---------------------------------------------------------------------------
// Skeleton
// ---------------------------------------------------------------------------

Skeleton::Skeleton(int px, int py)
{
    x = px;
    y = py;
    name = "스켈레톤";
    glyph = U's';
    color = Palette::WHITE;
    hp = 8;
    maxHp = 8;
    attack = 5;
    defense = 3;
    evasion = 3; // 균형형
    speed = 95;
    attackSpeed = 95; // 균형형
}

// ---------------------------------------------------------------------------
// Orc
// ---------------------------------------------------------------------------

Orc::Orc(int px, int py)
{
    x = px;
    y = py;
    name = "오크";
    glyph = U'o';
    color = Palette::DARK_GREEN;
    hp = 12;
    maxHp = 12;
    attack = 8;
    defense = 5;
    evasion = 1; // 둔중한 탱커형
    speed = 80;
    attackSpeed = 70; // 느린 강타형
}

// ---------------------------------------------------------------------------
// Factory
// ---------------------------------------------------------------------------

std::unique_ptr<Enemy> makeEnemy(EnemyKind kind, int x, int y)
{
    switch (kind)
    {
        case EnemyKind::Goblin:   return std::make_unique<Goblin>(x, y);
        case EnemyKind::Skeleton: return std::make_unique<Skeleton>(x, y);
        case EnemyKind::Orc:      return std::make_unique<Orc>(x, y);
    }
    return nullptr;
}

} // namespace monorealm
