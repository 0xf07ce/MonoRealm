#pragma once

#include "Actor.h"

#include <memory>
#include <utility>

namespace monorealm
{

/** 스폰 테이블에서 사용하는 적 원형 타입 */
enum class EnemyKind
{
    Goblin,
    Skeleton,
    Orc,
};

/** 적의 상위 AI 행동 상태 */
enum class EnemyAiState
{
    Sleeping,
    Chasing,
    Fleeing,
};

/** 이동 행동을 교체할 수 있는 기본 적 액터 */
class Enemy : public Actor
{
public:
    ~Enemy() override = default;

    bool seenPlayer = false; ///< 현재 적이 플레이어를 시야에 두고 있으면 true.
    EnemyAiState aiState = EnemyAiState::Sleeping; ///< 현재 AI 상태 머신 노드.
    int sleepTurns = 0; ///< 수면 상태에서 깨어나기까지 남은 지연 틱.

    /**
     * 플레이어를 향해 이동할 목표 델타를 계산한다
     * @param playerX 플레이어 월드 X 좌표
     * @param playerY 플레이어 월드 Y 좌표
     * @return 이번 턴의 이동 델타 pair<dx, dy>
     */
    virtual std::pair<int, int> chooseMove(int playerX, int playerY) const;

    /**
     * 플레이어에게서 멀어지는 이동 델타를 계산한다
     * @param playerX 플레이어 월드 X 좌표
     * @param playerY 플레이어 월드 Y 좌표
     * @return 이번 턴의 도주 이동 델타 pair<dx, dy>
     */
    virtual std::pair<int, int> chooseFleeMove(int playerX, int playerY) const;
};

// ---- Concrete enemy types ----

/** 체력이 낮은 기본 근접 적 */
class Goblin : public Enemy
{
public:
    /** @param px 스폰 X @param py 스폰 Y */
    Goblin(int px, int py);
};

/** 균형형 근접 적 */
class Skeleton : public Enemy
{
public:
    /** @param px 스폰 X @param py 스폰 Y */
    Skeleton(int px, int py);
};

/** 고체력 중장 근접 적 */
class Orc : public Enemy
{
public:
    /** @param px 스폰 X @param py 스폰 Y */
    Orc(int px, int py);
};

/**
 * 종류에 따라 적 인스턴스를 생성한다
 * @param kind 적 원형 타입
 * @param x 스폰 X 좌표
 * @param y 스폰 Y 좌표
 * @return 할당된 적 인스턴스
 */
std::unique_ptr<Enemy> makeEnemy(EnemyKind kind, int x, int y);

} // namespace monorealm
