/** @file */

#include "Game.h"
#include "world/DungeonGen.h"
#include "world/Fov.h"

#include <ventty/gfx/GfxTerminal.h>

#include <algorithm>
#include <chrono>
#include <string>

namespace monorealm
{

using Key = ventty::KeyEvent::Key;

void Game::run()
{
    init();

    while (_term->isRunning())
    {
        _input.endFrame();
        while (_term->pollEvent()) { }

        if (_mode == GameMode::Overworld)
        {
            handleOverworldInput();
            _term->clear();
            drawOverworld();
            drawPlayer();
            drawOverworldUI();
        }
        else
        {
            if (_player.hp > 0 && !_gameOver)
            {
                if (_player.ticksUntilTurn <= 0)
                {
                    bool playerActed = handleDungeonInput();
                    if (playerActed)
                    {
                        spendPlayerTurn();
                        processEnemyTurns();
                        _hpBeforeAutoStep = _player.hp;
                    }
                }
                else
                {
                    processEnemyTurns();
                }
            }
            else if (_input.isSpecialPressed(Key::Escape))
            {
                _term->quit();
            }
            updateFov();
            _term->clear();
            drawDungeonMap();
            drawEnemies();
            drawNpcs();
            drawPlayer();
            drawDungeonUI();
        }

        _term->render();
    }
}

void Game::init()
{
    constexpr int TOTAL_COLS = 80;
    constexpr int TOTAL_ROWS = 43;

    auto gfxTerm = std::make_unique<ventty::GfxTerminal>();
    if (!gfxTerm->init(TOTAL_COLS, TOTAL_ROWS, "MonoRealm", 1))
        return;
    gfxTerm->loadBuiltinFont();
    _term = std::move(gfxTerm);

    _term->onKey([this](ventty::KeyEvent const & e) { _input.handleKey(e); });
    _term->onMouse([this](ventty::MouseEvent const & e) { _input.handleMouse(e); });

    _viewCols = _term->cols();
    _viewRows = _term->rows() - 3;

    _msgWindow = _term->createWindow(0, _viewRows, _term->cols(), 3);
    _msgWindow->enableScroll(100);

    auto now = std::chrono::steady_clock::now();
    _seed = static_cast<uint64_t>(now.time_since_epoch().count());
    _rng = Rng(_seed);

    initOverworlds();

    addMessage("오버월드에 오신 것을 환영합니다!");
    addMessage("방향키 또는 hjklyubn으로 이동, Enter로 포탈/던전 진입.");
}

// ---------------------------------------------------------------------------
// Overworld
// ---------------------------------------------------------------------------

void Game::initOverworlds()
{
    // Load 3 world maps — resolve relative to the executable location
    // so that both plain builds and .app bundles find the files.
    std::string const base = ventty::GfxTerminal::basePath();
    std::string const paths[] = {
        base + "assets/worlds/world1.png",
        base + "assets/worlds/world2.png",
        base + "assets/worlds/world3.png",
    };

    for (int i = 0; i < 3; ++i)
    {
        auto map = std::make_unique<OverworldMap>();
        if (!map->loadFromPng(paths[i]))
        {
            addMessage("월드 " + std::to_string(i + 1) + " 로드 실패!", Palette::RED);
            continue;
        }
        map->setWorldId(i);
        _overworldMaps.push_back(std::move(map));
    }

    // Set up portal connections
    if (_overworldMaps.size() >= 3)
    {
        _overworldMaps[0]->addPortal({30, 30, 1, 64, 64});
        _overworldMaps[0]->addPortal({100, 100, 2, 64, 64});
        _overworldMaps[1]->addPortal({64, 64, 0, 30, 30});
        _overworldMaps[2]->addPortal({64, 64, 0, 100, 100});
    }

    // Place dungeon entrances
    if (_overworldMaps.size() >= 1)
    {
        _overworldMaps[0]->setTerrain(50, 50, OverworldTerrain::DungeonEntrance);
    }

    _currentWorldId = 0;
    _mode = GameMode::Overworld;
    _player.x = 64;
    _player.y = 64;
}

void Game::handleOverworldInput()
{
    if (_input.isSpecialPressed(Key::Escape))
    {
        cancelAutoWalk();
        _term->quit();
        return;
    }

    // 키 입력 시 자동걷기 취소
    if (isAutoWalking() && _input.hasAnyInput() && !_input.mouseClick().valid)
        cancelAutoWalk();

    // 마우스 클릭 → 현재 위치 클릭 시 포탈/던전 상호작용 / 아니면 자동걷기
    auto const & click = _input.mouseClick();
    if (click.valid && click.y < _viewRows)
    {
        int worldX = click.x + _cameraX;
        int worldY = click.y + _cameraY;

        if (worldX == _player.x && worldY == _player.y
            && _currentWorldId >= 0
            && _currentWorldId < static_cast<int>(_overworldMaps.size()))
        {
            auto terrain = _overworldMaps[_currentWorldId]->at(_player.x, _player.y);
            if (terrain == OverworldTerrain::DungeonEntrance)
            {
                enterDungeon();
                return;
            }
            if (_overworldMaps[_currentWorldId]->portalAt(_player.x, _player.y))
            {
                enterPortal();
                return;
            }
        }

        cancelAutoWalk();
        beginAutoWalk(worldX, worldY);
    }

    // 자동걷기 중이면 200ms 간격으로 한 스텝 실행
    if (isAutoWalking())
    {
        if (shouldInterruptAutoWalk())
        {
            cancelAutoWalk();
            return;
        }
        auto now = std::chrono::steady_clock::now();
        if (now - _lastAutoStepTime < std::chrono::milliseconds(100))
            return;
        _lastAutoStepTime = now;
        stepAutoWalk();
        return;
    }

    int dx = 0, dy = 0;

    if (_input.isSpecialPressed(Key::Up))    dy = -1;
    if (_input.isSpecialPressed(Key::Down))  dy = 1;
    if (_input.isSpecialPressed(Key::Left))  dx = -1;
    if (_input.isSpecialPressed(Key::Right)) dx = 1;

    if (_input.isCharPressed(U'h')) dx = -1;
    if (_input.isCharPressed(U'j')) dy = 1;
    if (_input.isCharPressed(U'k')) dy = -1;
    if (_input.isCharPressed(U'l')) dx = 1;
    if (_input.isCharPressed(U'y')) { dx = -1; dy = -1; }
    if (_input.isCharPressed(U'u')) { dx = 1;  dy = -1; }
    if (_input.isCharPressed(U'b')) { dx = -1; dy = 1;  }
    if (_input.isCharPressed(U'n')) { dx = 1;  dy = 1;  }

    if (dx != 0 || dy != 0)
        movePlayerOverworld(dx, dy);

    if (_input.isSpecialPressed(Key::Enter))
    {
        if (_currentWorldId >= 0 && _currentWorldId < static_cast<int>(_overworldMaps.size()))
        {
            auto terrain = _overworldMaps[_currentWorldId]->at(_player.x, _player.y);
            if (terrain == OverworldTerrain::DungeonEntrance)
                enterDungeon();
            else
                enterPortal();
        }
    }
}

void Game::movePlayerOverworld(int dx, int dy)
{
    if (_currentWorldId < 0 || _currentWorldId >= static_cast<int>(_overworldMaps.size()))
        return;

    auto const & world = *_overworldMaps[_currentWorldId];
    int nx = _player.x + dx;
    int ny = _player.y + dy;

    if (!world.passable(nx, ny))
        return;

    _player.x = nx;
    _player.y = ny;

    // Check for dungeon entrance or portal
    auto terrain = world.at(nx, ny);
    if (terrain == OverworldTerrain::DungeonEntrance)
        addMessage("던전 입구가 있다. (Enter로 진입)");
    else if (world.portalAt(nx, ny))
        addMessage("포탈이 있다. (Enter로 이동)");
}

void Game::enterPortal()
{
    if (_currentWorldId < 0 || _currentWorldId >= static_cast<int>(_overworldMaps.size()))
        return;

    auto const & world = *_overworldMaps[_currentWorldId];
    auto const * portal = world.portalAt(_player.x, _player.y);
    if (!portal)
    {
        addMessage("여기에는 포탈이 없다.");
        return;
    }

    if (portal->targetWorldId < 0 || portal->targetWorldId >= static_cast<int>(_overworldMaps.size()))
    {
        addMessage("포탈의 목적지를 찾을 수 없다.", Palette::RED);
        return;
    }

    _currentWorldId = portal->targetWorldId;
    _player.x = portal->targetX;
    _player.y = portal->targetY;

    addMessage("월드 " + std::to_string(_currentWorldId + 1) + "로 이동했다.");
}

void Game::enterDungeon()
{
    _player.overworldX = _player.x;
    _player.overworldY = _player.y;
    _player.overworldWorldId = _currentWorldId;
    _player.depthLevel = 1;
    _gameOver = false;
    _mode = GameMode::Dungeon;
    generateLevel();
    addMessage("던전에 진입했다. (B1F)");
}

void Game::returnToOverworld()
{
    cancelAutoWalk();
    _mode = GameMode::Overworld;
    _currentWorldId = _player.overworldWorldId;
    _player.x = _player.overworldX;
    _player.y = _player.overworldY;
    _enemies.clear();
    _npcs.clear();
    addMessage("오버월드로 돌아왔다.");
}

void Game::drawOverworld()
{
    if (_currentWorldId < 0 || _currentWorldId >= static_cast<int>(_overworldMaps.size()))
        return;

    auto const & world = *_overworldMaps[_currentWorldId];

    // Center camera on player
    _cameraX = _player.x - _viewCols / 2;
    _cameraY = _player.y - _viewRows / 2;

    // Clamp camera
    if (_cameraX < 0) _cameraX = 0;
    if (_cameraY < 0) _cameraY = 0;
    if (_cameraX > world.width() - _viewCols)
        _cameraX = std::max(0, world.width() - _viewCols);
    if (_cameraY > world.height() - _viewRows)
        _cameraY = std::max(0, world.height() - _viewRows);

    for (int vy = 0; vy < _viewRows; ++vy)
    {
        for (int vx = 0; vx < _viewCols; ++vx)
        {
            int mx = _cameraX + vx;
            int my = _cameraY + vy;

            auto terrain = world.at(mx, my);
            auto [glyph, fg, bg] = overworldAppearance(terrain);
            _term->putChar(vx, vy, glyph, fg, bg);
        }
    }
}

void Game::drawOverworldUI()
{
    if (!_msgWindow)
        return;

    _msgWindow->clear(Palette::BLACK);

    int startIdx = static_cast<int>(_messages.size()) - 3;
    if (startIdx < 0) startIdx = 0;

    for (int i = startIdx; i < static_cast<int>(_messages.size()); ++i)
    {
        int line = i - startIdx;
        _msgWindow->drawText(1, line, _messages[i].text, _messages[i].fg, Palette::BLACK);
    }

    // World indicator on the right
    std::string worldStr = "W" + std::to_string(_currentWorldId + 1);
    int wx = _viewCols - static_cast<int>(worldStr.size()) - 1;
    _msgWindow->drawText(wx, 0, worldStr, Palette::CYAN, Palette::BLACK);
}

// ---------------------------------------------------------------------------
// Dungeon
// ---------------------------------------------------------------------------

void Game::generateLevel()
{
    cancelAutoWalk();
    _map = DungeonMap();
    generateDungeon(_map, _seed + static_cast<uint64_t>(_player.depthLevel));

    _player.x = _map.stairsUpX();
    _player.y = _map.stairsUpY();

    _enemies.clear();
    _npcs.clear();
    spawnEnemies();
    _gameOver = false;
    _player.ticksUntilTurn = 0;
    _pendingPlayerActionBaseTicks = MOVE_BASE_TICKS;
}

void Game::advanceDungeonTime(int ticks)
{
    if (ticks <= 0)
        return;

    _player.ticksUntilTurn -= ticks;
    for (auto const & enemy : _enemies)
    {
        enemy->ticksUntilTurn -= ticks;
    }
}

int Game::actionCostFromSpeed(int speed, int baseTicks)
{
    int clamped = std::clamp(speed, 1, 200);
    int scaled = (baseTicks * 100) / clamped;
    return std::max(1, scaled);
}

void Game::spendPlayerTurn()
{
    int cost = actionCostFromSpeed(_player.speed, _pendingPlayerActionBaseTicks);
    _player.ticksUntilTurn += cost;

    if (TURN_DEBUG_LOG)
    {
        addMessage("[TURN] PLAYER +" + std::to_string(cost) + "t", Palette::DARK_GRAY);
    }
}

bool Game::handleDungeonInput()
{
    if (_input.isSpecialPressed(Key::Escape))
    {
        cancelAutoWalk();
        _term->quit();
        return false;
    }

    // 키 입력 시 자동걷기 취소 (마우스 클릭은 새 경로로 대체)
    if (isAutoWalking() && _input.hasAnyInput() && !_input.mouseClick().valid)
        cancelAutoWalk();

    // 마우스 클릭 → 현재 위치 클릭 시 계단 상호작용 / 아니면 자동걷기
    auto const & click = _input.mouseClick();
    if (click.valid && click.y < _viewRows)
    {
        int worldX = click.x + _cameraX;
        int worldY = click.y + _cameraY;

        if (worldX == _player.x && worldY == _player.y)
        {
            auto tile = _map.at(_player.x, _player.y);
            if (tile == TileType::StairsDown)
            {
                descend();
                return false;
            }
            if (tile == TileType::StairsUp)
            {
                ascend();
                return false;
            }
        }

        cancelAutoWalk();
        beginAutoWalk(worldX, worldY);
    }

    // 자동걷기 중이면 200ms 간격으로 한 스텝 실행
    if (isAutoWalking())
    {
        if (shouldInterruptAutoWalk())
        {
            cancelAutoWalk();
            return false;
        }
        auto now = std::chrono::steady_clock::now();
        if (now - _lastAutoStepTime < std::chrono::milliseconds(100))
            return false;
        _lastAutoStepTime = now;
        return stepAutoWalk();
    }

    int dx = 0, dy = 0;

    if (_input.isSpecialPressed(Key::Up))    dy = -1;
    if (_input.isSpecialPressed(Key::Down))  dy = 1;
    if (_input.isSpecialPressed(Key::Left))  dx = -1;
    if (_input.isSpecialPressed(Key::Right)) dx = 1;

    if (_input.isCharPressed(U'h')) dx = -1;
    if (_input.isCharPressed(U'j')) dy = 1;
    if (_input.isCharPressed(U'k')) dy = -1;
    if (_input.isCharPressed(U'l')) dx = 1;
    if (_input.isCharPressed(U'y')) { dx = -1; dy = -1; }
    if (_input.isCharPressed(U'u')) { dx = 1;  dy = -1; }
    if (_input.isCharPressed(U'b')) { dx = -1; dy = 1;  }
    if (_input.isCharPressed(U'n')) { dx = 1;  dy = 1;  }

    if (dx != 0 || dy != 0)
    {
        bool acted = movePlayer(dx, dy);
        if (acted)
            _pendingPlayerActionBaseTicks *= 2; // 키보드 이동 0.5배속
        return acted;
    }

    if (_input.isCharPressed(U' ') || _input.isCharPressed(U'5'))
    {
        _pendingPlayerActionBaseTicks = WAIT_BASE_TICKS;
        return true;  // Wait action
    }

    // '>' descend (also accept '.' + Shift — KEY_DOWN fallback)
    if (_input.isCharPressed(U'>')
        || (_input.isCharPressed(U'.') && _input.isShiftHeld()))
    {
        if (_map.at(_player.x, _player.y) == TileType::StairsDown)
        {
            descend();
            return false;  // new level, no enemy turns
        }
        addMessage("여기에는 내려가는 계단이 없다.");
    }
    // '<' ascend (also accept ',' + Shift — KEY_DOWN fallback)
    if (_input.isCharPressed(U'<')
        || (_input.isCharPressed(U',') && _input.isShiftHeld()))
    {
        if (_map.at(_player.x, _player.y) == TileType::StairsUp)
        {
            ascend();
            return false;  // level change, no enemy turns
        }
        addMessage("여기에는 올라가는 계단이 없다.");
    }

    return false;
}

bool Game::movePlayer(int dx, int dy)
{
    int nx = _player.x + dx;
    int ny = _player.y + dy;

    // Bump combat: check for enemy
    int ei = enemyAt(nx, ny);
    if (ei >= 0)
    {
        _pendingPlayerActionBaseTicks = ATTACK_BASE_TICKS;
        attackEnemy(ei);
        return true;
    }

    // NPC interaction
    int ni = npcAt(nx, ny);
    if (ni >= 0)
    {
        _pendingPlayerActionBaseTicks = TALK_BASE_TICKS;
        interactNpc(ni);
        return true;
    }

    if (!_map.passable(nx, ny))
        return false;

    _player.x = nx;
    _player.y = ny;

    // 글리프 비율 1:2 보정 — 수직 이동은 2배, 대각선은 1.5배 비용
    if (dy != 0 && dx == 0)
        _pendingPlayerActionBaseTicks = MOVE_BASE_TICKS * 2;
    else if (dx != 0 && dy != 0)
        _pendingPlayerActionBaseTicks = MOVE_BASE_TICKS * 3 / 2;
    else
        _pendingPlayerActionBaseTicks = MOVE_BASE_TICKS;

    auto tile = _map.at(nx, ny);
    if (tile == TileType::StairsDown)
    {
        addMessage("내려가는 계단이 있다. (> 키로 내려가기)");
    }
    else if (tile == TileType::StairsUp)
    {
        if (_player.depthLevel <= 1)
            addMessage("출구가 있다. (< 키로 오버월드 복귀)");
        else
            addMessage("올라가는 계단이 있다. (< 키로 올라가기)");
    }

    return true;
}

void Game::descend()
{
    _player.depthLevel++;
    generateLevel();
    addMessage(std::to_string(_player.depthLevel) + "층으로 내려왔다.");
}

void Game::ascend()
{
    if (_player.depthLevel <= 1)
    {
        returnToOverworld();
        return;
    }
    _player.depthLevel--;
    generateLevel();
    _player.x = _map.stairsDownX();
    _player.y = _map.stairsDownY();
    addMessage(std::to_string(_player.depthLevel) + "층으로 올라왔다.");
}

void Game::updateFov()
{
    _map.clearVisible();

    float radiusSq = static_cast<float>(FOV_RADIUS * FOV_RADIUS);

    computeFov(
        _player.x, _player.y, FOV_RADIUS,
        [this](int x, int y) -> bool
        {
            if (!_map.inBounds(x, y))
                return true;
            return !tileTransparent(_map.at(x, y));
        },
        [this, radiusSq](int x, int y, float distSq)
        {
            float bright = distanceBrightness(distSq, radiusSq, 0.15f);
            _map.setVisible(x, y, bright);
        });
}

void Game::drawDungeonMap()
{
    constexpr float MEMORY_BRIGHTNESS = 0.12f;

    _cameraX = _player.x - _viewCols / 2;
    _cameraY = _player.y - _viewRows / 2;

    if (_cameraX < 0) _cameraX = 0;
    if (_cameraY < 0) _cameraY = 0;
    if (_cameraX > DungeonMap::WIDTH - _viewCols)
        _cameraX = std::max(0, DungeonMap::WIDTH - _viewCols);
    if (_cameraY > DungeonMap::HEIGHT - _viewRows)
        _cameraY = std::max(0, DungeonMap::HEIGHT - _viewRows);

    for (int vy = 0; vy < _viewRows; ++vy)
    {
        for (int vx = 0; vx < _viewCols; ++vx)
        {
            int mx = _cameraX + vx;
            int my = _cameraY + vy;

            auto type = _map.at(mx, my);

            if (_map.isVisible(mx, my))
            {
                auto [glyph, fg, bg] = tileAppearance(type);
                float bright = _map.brightness(mx, my);
                _term->putChar(vx, vy, glyph, applyBrightness(fg, bright), applyBrightness(bg, bright));
            }
            else if (_map.isDiscovered(mx, my))
            {
                auto [glyph, fg, bg] = tileAppearance(type);
                _term->putChar(vx, vy, glyph,
                    applyBrightness(fg, MEMORY_BRIGHTNESS),
                    applyBrightness(bg, MEMORY_BRIGHTNESS));
            }
            else
            {
                _term->putChar(vx, vy, U' ', Palette::BLACK, Palette::BLACK);
            }
        }
    }
}

void Game::drawPlayer()
{
    int sx = _player.x - _cameraX;
    int sy = _player.y - _cameraY;

    if (sx >= 0 && sx < _viewCols && sy >= 0 && sy < _viewRows)
        _term->putChar(sx, sy, _player.glyph, _player.color, Palette::BLACK);
}

void Game::drawDungeonUI()
{
    if (!_msgWindow)
        return;

    _msgWindow->clear(Palette::BLACK);

    int startIdx = static_cast<int>(_messages.size()) - 3;
    if (startIdx < 0) startIdx = 0;

    for (int i = startIdx; i < static_cast<int>(_messages.size()); ++i)
    {
        int line = i - startIdx;
        _msgWindow->drawText(1, line, _messages[i].text, _messages[i].fg, Palette::BLACK);
    }

    // HP and depth indicators
    std::string hpStr = "HP:" + std::to_string(_player.hp) + "/" + std::to_string(_player.maxHp);
    std::string depthStr = "B" + std::to_string(_player.depthLevel) + "F";
    int depthX = _viewCols - static_cast<int>(depthStr.size()) - 1;
    int hpX = depthX - static_cast<int>(hpStr.size()) - 2;

    Color hpColor = Palette::GREEN;
    if (_player.hp * 2 < _player.maxHp)
        hpColor = Palette::RED;
    else if (_player.hp * 3 < _player.maxHp * 2)
        hpColor = Palette::YELLOW;

    _msgWindow->drawText(hpX, 0, hpStr, hpColor, Palette::BLACK);
    _msgWindow->drawText(depthX, 0, depthStr, Palette::GRAY, Palette::BLACK);

    if (_gameOver)
    {
        std::string gameOverText = "GAME OVER (Esc)";
        int gx = (_viewCols - static_cast<int>(gameOverText.size())) / 2;
        if (gx < 0)
            gx = 0;
        _msgWindow->drawText(gx, 0, gameOverText, Palette::RED, Palette::BLACK);
    }
}

// ---------------------------------------------------------------------------
// Enemy / NPC
// ---------------------------------------------------------------------------

void Game::spawnEnemies()
{
    // Collect floor tiles (excluding player start and stairs)
    std::vector<std::pair<int, int>> floors;
    for (int y = 0; y < DungeonMap::HEIGHT; ++y)
    {
        for (int x = 0; x < DungeonMap::WIDTH; ++x)
        {
            if (_map.at(x, y) != TileType::Floor)
                continue;
            if (x == _player.x && y == _player.y)
                continue;
            if (x == _map.stairsUpX() && y == _map.stairsUpY())
                continue;
            if (x == _map.stairsDownX() && y == _map.stairsDownY())
                continue;
            floors.emplace_back(x, y);
        }
    }

    int count = std::min(3 + _player.depthLevel * 2, static_cast<int>(floors.size()));

    for (int i = 0; i < count; ++i)
    {
        int idx = _rng.range(0, static_cast<int>(floors.size()));
        auto [fx, fy] = floors[idx];

        // Remove used floor
        floors[idx] = floors.back();
        floors.pop_back();

        // Choose enemy type based on depth
        EnemyKind kind = EnemyKind::Goblin;
        int roll = _rng.range(0, 100);
        if (_player.depthLevel >= 3 && roll < 30)
            kind = EnemyKind::Orc;
        else if (_player.depthLevel >= 2 && roll < 60)
            kind = EnemyKind::Skeleton;

        auto enemy = makeEnemy(kind, fx, fy);
        enemy->aiState = EnemyAiState::Sleeping;
        enemy->sleepTurns = _rng.range(2, 6);
        _enemies.push_back(std::move(enemy));
    }
}

void Game::processEnemyTurns()
{
    while (_player.ticksUntilTurn > 0 && _player.hp > 0)
    {
        bool hasReadyEnemy = false;
        for (auto const & enemy : _enemies)
        {
            if (enemy->alive() && enemy->ticksUntilTurn <= 0)
            {
                hasReadyEnemy = true;
                auto action = processEnemyTurn(*enemy);
                int cost = 0;
                switch (action)
                {
                    case EnemyAction::Idle:
                        cost = actionCostFromSpeed(enemy->speed, WAIT_BASE_TICKS);
                        break;
                    case EnemyAction::Move:
                        cost = actionCostFromSpeed(enemy->speed, MOVE_BASE_TICKS);
                        break;
                    case EnemyAction::Attack:
                        cost = actionCostFromSpeed(enemy->attackSpeed, ATTACK_BASE_TICKS);
                        break;
                }
                enemy->ticksUntilTurn += cost;
                if (TURN_DEBUG_LOG)
                {
                    addMessage("[TURN] " + enemy->name + " +" + std::to_string(cost) + "t",
                        Palette::DARK_GRAY);
                }
            }
        }

        if (hasReadyEnemy)
            continue;

        int minTicks = _player.ticksUntilTurn;
        for (auto const & enemy : _enemies)
        {
            if (!enemy->alive())
                continue;
            if (enemy->ticksUntilTurn < minTicks)
                minTicks = enemy->ticksUntilTurn;
        }

        if (minTicks <= 0)
            minTicks = 1;

        advanceDungeonTime(minTicks);
    }
}

Game::EnemyAction Game::processEnemyTurn(Enemy & enemy)
{
    bool playerDetected = _map.isVisible(enemy.x, enemy.y);

    // --- Sleeping: 감지 시 각성 ---
    if (enemy.aiState == EnemyAiState::Sleeping)
    {
        if (playerDetected)
        {
            if (enemy.sleepTurns <= 0)
            {
                enemy.aiState = EnemyAiState::Chasing;
                enemy.chaseTurns = CHASE_PERSIST_TURNS;
            }
            else
            {
                enemy.sleepTurns--;
            }
        }
        else
        {
            enemy.sleepTurns = std::max(0, enemy.sleepTurns - 1);
        }
        enemy.seenPlayer = false;
        return EnemyAction::Idle;
    }

    // --- Wandering: 랜덤 배회, 감지 시 추격 전환 ---
    if (enemy.aiState == EnemyAiState::Wandering)
    {
        if (playerDetected)
        {
            enemy.aiState = EnemyAiState::Chasing;
            enemy.chaseTurns = CHASE_PERSIST_TURNS;
            enemy.seenPlayer = true;
            // 감지 즉시 추격 행동으로 fall-through
        }
        else
        {
            // 50% 확률로 랜덤 이동
            enemy.seenPlayer = false;
            if (_rng.range(0, 100) < 50)
            {
                int dx = _rng.range(-1, 2); // -1, 0, or 1
                int dy = _rng.range(-1, 2);
                if (dx == 0 && dy == 0)
                    return EnemyAction::Idle;
                int nx = enemy.x + dx;
                int ny = enemy.y + dy;
                if (nx != _player.x || ny != _player.y)
                {
                    bool blocked = false;
                    for (auto const & other : _enemies)
                    {
                        if (other.get() == &enemy || !other->alive())
                            continue;
                        if (other->x == nx && other->y == ny)
                        {
                            blocked = true;
                            break;
                        }
                    }
                    if (!blocked && _map.passable(nx, ny))
                    {
                        enemy.x = nx;
                        enemy.y = ny;
                        return EnemyAction::Move;
                    }
                }
            }
            return EnemyAction::Idle;
        }
    }

    // --- Alert: 동료 전투 감지, 경계 지점으로 접근 ---
    if (enemy.aiState == EnemyAiState::Alert)
    {
        if (playerDetected)
        {
            enemy.aiState = EnemyAiState::Chasing;
            enemy.chaseTurns = CHASE_PERSIST_TURNS;
            enemy.seenPlayer = true;
        }
        else
        {
            // 경보 지점에 도달했으면 배회로 전환
            if (enemy.x == enemy.alertX && enemy.y == enemy.alertY)
            {
                enemy.aiState = EnemyAiState::Wandering;
                return EnemyAction::Idle;
            }
            auto [dx, dy] = enemy.chooseAlertMove();
            int nx = enemy.x + dx;
            int ny = enemy.y + dy;
            bool blocked = false;
            for (auto const & other : _enemies)
            {
                if (other.get() == &enemy || !other->alive())
                    continue;
                if (other->x == nx && other->y == ny)
                {
                    blocked = true;
                    break;
                }
            }
            if (!blocked && _map.passable(nx, ny))
            {
                enemy.x = nx;
                enemy.y = ny;
                return EnemyAction::Move;
            }
            return EnemyAction::Idle;
        }
    }

    // --- 공통: 추격 지속 / 시야 밖 타이머 ---
    if (playerDetected)
    {
        enemy.seenPlayer = true;
        enemy.chaseTurns = CHASE_PERSIST_TURNS;
    }
    else
    {
        enemy.seenPlayer = false;
        if (enemy.aiState == EnemyAiState::Chasing)
        {
            enemy.chaseTurns--;
            if (enemy.chaseTurns <= 0)
            {
                enemy.aiState = EnemyAiState::Wandering;
                return EnemyAction::Idle;
            }
        }
        else if (enemy.aiState != EnemyAiState::Fleeing)
        {
            return EnemyAction::Idle;
        }
    }

    // --- HP 기반 추격/도주 전환 ---
    if (enemy.hp * 3 <= enemy.maxHp)
        enemy.aiState = EnemyAiState::Fleeing;
    else if (enemy.aiState == EnemyAiState::Fleeing && enemy.hp * 2 >= enemy.maxHp)
        enemy.aiState = EnemyAiState::Chasing;
    else if (playerDetected && enemy.aiState != EnemyAiState::Fleeing)
        enemy.aiState = EnemyAiState::Chasing;

    // --- 이동 결정 ---
    std::pair<int, int> move = enemy.chooseMove(_player.x, _player.y);
    if (enemy.aiState == EnemyAiState::Fleeing)
        move = enemy.chooseFleeMove(_player.x, _player.y);

    auto [dx, dy] = move;
    int nx = enemy.x + dx;
    int ny = enemy.y + dy;

    // Adjacent to player → attack
    if (enemy.aiState != EnemyAiState::Fleeing && nx == _player.x && ny == _player.y)
    {
        enemyAttackPlayer(enemy);
        return EnemyAction::Attack;
    }

    // Check if another enemy is already there
    bool blocked = false;
    for (auto const & other : _enemies)
    {
        if (other.get() == &enemy || !other->alive())
            continue;
        if (other->x == nx && other->y == ny)
        {
            blocked = true;
            break;
        }
    }

    if (!blocked && _map.passable(nx, ny))
    {
        enemy.x = nx;
        enemy.y = ny;
        return EnemyAction::Move;
    }

    return EnemyAction::Idle;
}

void Game::attackEnemy(int idx)
{
    auto & enemy = *_enemies[idx];
    enemy.aiState = EnemyAiState::Chasing;
    enemy.chaseTurns = CHASE_PERSIST_TURNS;
    enemy.sleepTurns = 0;

    // 전투 소음으로 주변 적 경보
    alertNearbyEnemies(enemy.x, enemy.y, &enemy);

    int hitChance = 75 + (_player.attack - enemy.evasion) * 3;
    hitChance = std::clamp(hitChance, 20, 95);
    int roll = _rng.range(0, 100);

    if (roll >= hitChance)
    {
        addMessage(_player.name + "의 공격이 빗나갔다!");
        return;
    }

    int damageMin = std::max(1, _player.attack / 2);
    int damageMax = std::max(damageMin + 1, _player.attack + 1);
    int mitigation = enemy.defense / 3;
    int damage = std::max(1, _rng.range(damageMin, damageMax) - mitigation);

    // 크리티컬 히트: 10% 확률로 1.5배 데미지
    bool critical = _rng.range(0, 100) < 10;
    if (critical)
        damage = damage * 3 / 2;

    enemy.hp -= damage;

    if (enemy.alive())
    {
        std::string msg = _player.name + "이(가) " + enemy.name + "을(를) 공격했다! (" +
            std::to_string(damage) + " 데미지)";
        if (critical)
            msg += " 치명타!";
        addMessage(msg);
    }
    else
    {
        std::string msg = enemy.name + "을(를) 처치했다!";
        if (critical)
            msg += " 치명타!";
        addMessage(msg, Palette::GREEN);
    }
}

void Game::enemyAttackPlayer(Enemy & enemy)
{
    // 전투 소음으로 주변 적 경보
    alertNearbyEnemies(_player.x, _player.y, &enemy);

    int hitChance = 70 + (enemy.attack - _player.evasion) * 3;
    hitChance = std::clamp(hitChance, 15, 90);
    int roll = _rng.range(0, 100);

    if (roll >= hitChance)
    {
        addMessage(enemy.name + "의 공격을 피했다!", Palette::GRAY);
        return;
    }

    int damageMin = std::max(1, enemy.attack / 2);
    int damageMax = std::max(damageMin + 1, enemy.attack + 1);
    int mitigation = _player.defense / 3;
    int damage = std::max(1, _rng.range(damageMin, damageMax) - mitigation);
    _player.hp -= damage;

    addMessage(enemy.name + "이(가) 공격했다! (" +
               std::to_string(damage) + " 데미지)", Palette::RED);

    if (_player.hp <= 0)
    {
        _player.hp = 0;
        _gameOver = true;
        addMessage("당신은 쓰러졌다...", Palette::DARK_RED);
        addMessage("게임 오버. Esc 키로 종료.", Palette::RED);
    }
}

void Game::alertNearbyEnemies(int cx, int cy, Enemy const * exclude)
{
    int radiusSq = ALERT_RADIUS * ALERT_RADIUS;
    for (auto const & other : _enemies)
    {
        if (!other->alive() || other.get() == exclude)
            continue;
        if (other->aiState != EnemyAiState::Sleeping &&
            other->aiState != EnemyAiState::Wandering)
            continue;

        int ddx = other->x - cx;
        int ddy = other->y - cy;
        if (ddx * ddx + ddy * ddy <= radiusSq)
        {
            other->aiState = EnemyAiState::Alert;
            other->alertX = cx;
            other->alertY = cy;
            other->sleepTurns = 0;
        }
    }
}

void Game::interactNpc(int idx)
{
    auto response = _npcs[idx]->interact();
    addMessage(response.text, response.color);
}

void Game::drawEnemies()
{
    for (auto const & enemy : _enemies)
    {
        if (!enemy->alive())
            continue;
        if (!_map.isVisible(enemy->x, enemy->y))
            continue;

        int sx = enemy->x - _cameraX;
        int sy = enemy->y - _cameraY;

        if (sx >= 0 && sx < _viewCols && sy >= 0 && sy < _viewRows)
        {
            float bright = _map.brightness(enemy->x, enemy->y);
            _term->putChar(sx, sy, enemy->glyph,
                applyBrightness(enemy->color, bright), Palette::BLACK);
        }
    }
}

void Game::drawNpcs()
{
    for (auto const & npc : _npcs)
    {
        if (!npc->alive())
            continue;
        if (!_map.isVisible(npc->x, npc->y))
            continue;

        int sx = npc->x - _cameraX;
        int sy = npc->y - _cameraY;

        if (sx >= 0 && sx < _viewCols && sy >= 0 && sy < _viewRows)
        {
            float bright = _map.brightness(npc->x, npc->y);
            _term->putChar(sx, sy, npc->glyph,
                applyBrightness(npc->color, bright), Palette::BLACK);
        }
    }
}

int Game::enemyAt(int x, int y) const
{
    for (int i = 0; i < static_cast<int>(_enemies.size()); ++i)
    {
        if (_enemies[i]->alive() && _enemies[i]->x == x && _enemies[i]->y == y)
            return i;
    }
    return -1;
}

int Game::npcAt(int x, int y) const
{
    for (int i = 0; i < static_cast<int>(_npcs.size()); ++i)
    {
        if (_npcs[i]->alive() && _npcs[i]->x == x && _npcs[i]->y == y)
            return i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Common
// ---------------------------------------------------------------------------

void Game::addMessage(std::string const & msg)
{
    addMessage(msg, Palette::WHITE);
}

void Game::addMessage(std::string const & msg, Color fg)
{
    _messages.push_back({msg, fg});

    if (_messages.size() > 1000)
        _messages.erase(_messages.begin(), _messages.begin() + 500);
}

// ---------------------------------------------------------------------------
// Auto-walk (click-to-move)
// ---------------------------------------------------------------------------

void Game::beginAutoWalk(int goalX, int goalY)
{
    if (_mode == GameMode::Dungeon)
    {
        if (!_map.inBounds(goalX, goalY) || !_map.isDiscovered(goalX, goalY))
            return;

        _autoPath = findPath(
            _player.x, _player.y, goalX, goalY,
            DungeonMap::WIDTH, DungeonMap::HEIGHT,
            [this](int x, int y)
            {
                return _map.passable(x, y) && _map.isDiscovered(x, y);
            });
    }
    else
    {
        if (_currentWorldId < 0 || _currentWorldId >= static_cast<int>(_overworldMaps.size()))
            return;

        auto const & world = *_overworldMaps[_currentWorldId];
        if (!world.inBounds(goalX, goalY))
            return;

        _autoPath = findPath(
            _player.x, _player.y, goalX, goalY,
            world.width(), world.height(),
            [&world](int x, int y) { return world.passable(x, y); },
            16384);
    }

    if (_autoPath.empty())
    {
        addMessage("그곳에는 갈 수 없다.");
        return;
    }

    _autoPathIndex = 0;
    _hpBeforeAutoStep = _player.hp;
    _lastAutoStepTime = std::chrono::steady_clock::now();
}

bool Game::stepAutoWalk()
{
    if (_autoPathIndex >= static_cast<int>(_autoPath.size()))
    {
        cancelAutoWalk();
        return false;
    }

    auto const & next = _autoPath[_autoPathIndex];
    int dx = next.x - _player.x;
    int dy = next.y - _player.y;

    if (_mode == GameMode::Dungeon)
    {
        bool acted = movePlayer(dx, dy);
        if (!acted)
        {
            cancelAutoWalk();
            return false;
        }

        // 범프 공격/NPC 상호작용 — 목표 셀에 도달하지 못했으면 중단
        if (_player.x != next.x || _player.y != next.y)
        {
            cancelAutoWalk();
            return true;
        }

        _pendingPlayerActionBaseTicks /= 2; // 클릭 이동 2배속

        ++_autoPathIndex;
        if (_autoPathIndex >= static_cast<int>(_autoPath.size()))
            cancelAutoWalk();

        return true;
    }
    else
    {
        movePlayerOverworld(dx, dy);

        // 이동 실패 (제자리) 감지
        if (_player.x != next.x || _player.y != next.y)
        {
            cancelAutoWalk();
            return false;
        }

        ++_autoPathIndex;
        if (_autoPathIndex >= static_cast<int>(_autoPath.size()))
            cancelAutoWalk();

        return false; // 오버월드는 턴 소모 없음
    }
}

bool Game::shouldInterruptAutoWalk() const
{
    if (_autoPath.empty())
        return true;

    if (_mode == GameMode::Dungeon)
    {
        // 데미지 감지
        if (_player.hp < _hpBeforeAutoStep)
            return true;

        // 첫 스텝 이후부터 시야 내 적 존재 시 중단
        if (_autoPathIndex > 0)
        {
            for (auto const & enemy : _enemies)
            {
                if (enemy->alive() && _map.isVisible(enemy->x, enemy->y))
                    return true;
            }
        }

        // 다음 스텝에 적 또는 NPC
        if (_autoPathIndex < static_cast<int>(_autoPath.size()))
        {
            auto const & next = _autoPath[_autoPathIndex];
            if (enemyAt(next.x, next.y) >= 0 || npcAt(next.x, next.y) >= 0)
                return true;
        }

        // 첫 스텝 이후부터 계단 위에 서 있으면 중단
        if (_autoPathIndex > 0)
        {
            auto tile = _map.at(_player.x, _player.y);
            if (tile == TileType::StairsDown || tile == TileType::StairsUp)
                return true;
        }
    }
    else
    {
        // 오버월드: 포탈/던전 입구 위에 서 있음
        if (_currentWorldId >= 0 && _currentWorldId < static_cast<int>(_overworldMaps.size()))
        {
            auto const & world = *_overworldMaps[_currentWorldId];
            auto terrain = world.at(_player.x, _player.y);
            if (terrain == OverworldTerrain::DungeonEntrance || world.portalAt(_player.x, _player.y))
                return true;
        }
    }

    return false;
}

void Game::cancelAutoWalk()
{
    _autoPath.clear();
    _autoPathIndex = 0;
}

bool Game::isAutoWalking() const
{
    return !_autoPath.empty() && _autoPathIndex < static_cast<int>(_autoPath.size());
}

} // namespace monorealm
