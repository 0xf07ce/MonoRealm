#pragma once

#include "world/DungeonMap.h"
#include "world/OverworldMap.h"
#include "actor/Player.h"
#include "actor/Enemy.h"
#include "actor/Npc.h"
#include "core/Rng.h"
#include "core/InputState.h"
#include "core/Pathfinding.h"

#include <ventty/terminal/TerminalBase.h>
#include <ventty/core/Window.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace monorealm
{

/** 현재 활성화된 게임 플레이 모드 */
enum class GameMode : uint8_t
{
    Overworld,
    Dungeon,
};

/** 입력, 시뮬레이션, 렌더링을 총괄하는 메인 게임 컨트롤러 */
class Game
{
public:
    /** 종료될 때까지 게임 루프를 실행한다 */
    void run();

private:
    /** 터미널과 시작 월드 상태를 초기화한다 */
    void init();

    /** 던전 입력 1프레임을 처리하고 행동을 디스패치한다 */
    bool handleDungeonInput();
    /** 델타만큼 플레이어를 이동시키고 충돌/상호작용을 해결한다 */
    bool movePlayer(int dx, int dy);
    /** 한 층 내려가며 던전 레벨을 다시 생성한다 */
    void descend();
    /** 한 층 올라가거나 B1F에서 오버월드로 복귀한다 */
    void ascend();
    /** 현재 던전 층을 생성하고 층 로컬 액터를 초기화한다 */
    void generateLevel();
    /** FOV 가시성과 셀별 밝기를 다시 계산한다 */
    void updateFov();
    /** 전장의 안개를 포함해 던전 지형을 그린다 */
    void drawDungeonMap();
    /** 현재 위치에 플레이어 글리프를 그린다 */
    void drawPlayer();
    /** 던전 메시지/상태 UI를 그린다 */
    void drawDungeonUI();
    /** 플레이어/적의 타임라인 카운터를 전진시킨다(제자리 수정) */
    void advanceDungeonTime(int ticks);
    /** 예약된 플레이어 행동 비용을 타임라인에 반영한다 */
    void spendPlayerTurn();
    /**
     * 속도와 기본 행동 비용을 타임라인 틱으로 변환한다
     * @param speed 액터 속도 계수
     * @param baseTicks 행동 카테고리의 기본 비용
     * @return 해당 행동이 소모하는 타임라인 틱
     */
    static int actionCostFromSpeed(int speed, int baseTicks);

    /** 깊이에 따라 현재 층의 적을 스폰한다 */
    void spawnEnemies();
    /** 플레이어가 다시 행동 가능해질 때까지 적 행동을 처리한다 */
    void processEnemyTurns();
    /** 인덱스로 지정한 적에게 플레이어 공격을 적용한다 */
    void attackEnemy(int idx);
    /** 적의 공격을 플레이어에게 적용한다 */
    void enemyAttackPlayer(Enemy & enemy);
    /** 적이 수행한 행동 종류 (턴 비용 결정에 사용) */
    enum class EnemyAction : uint8_t
    {
        Idle,   ///< 수면/대기 (비용 없음)
        Move,   ///< 이동
        Attack, ///< 공격
    };
    /** 적 AI의 한 턴을 처리하고 수행한 행동 종류를 반환한다 */
    EnemyAction processEnemyTurn(Enemy & enemy);
    /** 전투 소음으로 범위 내 수면/배회 중인 적을 경계 상태로 전환한다 */
    void alertNearbyEnemies(int cx, int cy, Enemy const * exclude = nullptr);
    /** 인덱스로 지정한 NPC와 상호작용을 실행한다 */
    void interactNpc(int idx);
    /** 시야 내 적을 그린다 */
    void drawEnemies();
    /** 시야 내 NPC를 그린다 */
    void drawNpcs();
    /** @return 해당 위치의 적 인덱스, 없으면 -1 */
    int enemyAt(int x, int y) const;
    /** @return 해당 위치의 NPC 인덱스, 없으면 -1 */
    int npcAt(int x, int y) const;

    /** 목표 셀까지 A* 경로를 계산하고 자동걷기를 시작한다 */
    void beginAutoWalk(int goalX, int goalY);
    /** 자동걷기 한 스텝을 실행한다. @return 행동을 소모했으면 true */
    bool stepAutoWalk();
    /** 자동걷기를 중단해야 하는 조건이면 true */
    bool shouldInterruptAutoWalk() const;
    /** 자동걷기 상태를 초기화한다 */
    void cancelAutoWalk();
    /** @return 자동걷기 경로가 활성 상태이면 true */
    bool isAutoWalking() const;

    /** 오버월드 맵과 포털 연결을 로드/초기화한다 */
    void initOverworlds();
    /** 오버월드 입력 1프레임을 처리한다 */
    void handleOverworldInput();
    /** 오버월드 지형에서 플레이어를 이동시킨다 */
    void movePlayerOverworld(int dx, int dy);
    /** 현재 타일에 포털이 있으면 사용한다 */
    void enterPortal();
    /** 오버월드에서 던전 모드로 전환한다 */
    void enterDungeon();
    /** 저장된 오버월드 위치로 복귀 전환한다 */
    void returnToOverworld();
    /** 현재 오버월드 지형을 그린다 */
    void drawOverworld();
    /** 오버월드 UI와 메시지 영역을 그린다 */
    void drawOverworldUI();

    /** 메시지 로그에 흰색 메시지를 추가한다 */
    void addMessage(std::string const & msg);
    /** 메시지 로그에 색상 메시지를 추가한다 */
    void addMessage(std::string const & msg, Color fg);

    static constexpr int FOV_RADIUS = 12; ///< 셀 단위 FOV 반경.
    static constexpr int MOVE_BASE_TICKS = 100; ///< 이동의 기본 틱 비용.
    static constexpr int ATTACK_BASE_TICKS = 100; ///< 공격의 기본 틱 비용.
    static constexpr int WAIT_BASE_TICKS = 70; ///< 대기의 기본 틱 비용.
    static constexpr int TALK_BASE_TICKS = 80; ///< 대화의 기본 틱 비용.
    static constexpr int CHASE_PERSIST_TURNS = 5; ///< 시야 밖 추격 지속 턴 수.
    static constexpr int ALERT_RADIUS = 8; ///< 전투 소음 경보 반경(셀).
    static constexpr bool TURN_DEBUG_LOG = false; ///< 타임라인 디버그 로그 출력 활성화.

    std::unique_ptr<ventty::TerminalBase> _term; ///< 터미널 렌더/입력 파사드.
    InputState _input; ///< 프레임 단위 입력 상태.
    GameMode _mode = GameMode::Overworld; ///< 현재 게임 모드.

    DungeonMap _map; ///< 현재 던전 맵 상태.

    std::vector<std::unique_ptr<OverworldMap>> _overworldMaps; ///< 로드된 오버월드 맵 목록.
    int _currentWorldId = 0; ///< 활성 오버월드 맵 인덱스.

    Player _player; ///< 플레이어 런타임 상태.
    std::vector<std::unique_ptr<Enemy>> _enemies; ///< 현재 층의 적 목록.
    std::vector<std::unique_ptr<Npc>> _npcs; ///< 현재 층의 NPC 목록.
    Rng _rng{1}; ///< 게임 플레이 공용 RNG.

    int _cameraX = 0; ///< 셀 단위 카메라 X 오프셋.
    int _cameraY = 0; ///< 셀 단위 카메라 Y 오프셋.

    int _viewCols = 80; ///< 뷰포트 너비(셀, UI 제외).
    int _viewRows = 40; ///< 뷰포트 높이(셀, UI 제외).

    /** UI 로그에 표시되는 메시지 엔트리 */
    struct Message
    {
        std::string text; ///< UTF-8 메시지 텍스트.
        Color fg = Palette::WHITE; ///< 메시지 색상.
    };
    std::vector<Message> _messages; ///< 메시지 히스토리 버퍼.

    ventty::Window * _msgWindow = nullptr; ///< Terminal이 소유한 메시지 창의 비소유 포인터.

    uint64_t _seed = 0; ///< 절차 생성 기본 시드.
    int _pendingPlayerActionBaseTicks = MOVE_BASE_TICKS; ///< 대기 중인 플레이어 행동의 기본 비용.
    bool _gameOver = false; ///< 던전 모드에서 플레이어 사망 후 true.

    std::vector<PathCell> _autoPath; ///< 자동걷기 경로 (start 미포함, goal 포함).
    int _autoPathIndex = 0; ///< 다음 스텝 인덱스.
    int _hpBeforeAutoStep = 0; ///< 자동걷기 시작/스텝 직전 HP 스냅샷.
    std::chrono::steady_clock::time_point _lastAutoStepTime{}; ///< 마지막 자동걷기 스텝 시각.
};

} // namespace monorealm
