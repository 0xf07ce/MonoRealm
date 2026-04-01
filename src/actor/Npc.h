#pragma once

#include "Actor.h"

#include <string>
#include <vector>

namespace monorealm
{

/** NPC 상호작용 결과로 반환되는 페이로드 */
struct NpcResponse
{
    std::string text; ///< 로그에 추가할 메시지 텍스트.
    Color color = Palette::CYAN; ///< 로그 렌더러에서 사용할 메시지 색상.
};

/** 상호작용 동작을 오버라이드할 수 있는 기본 NPC 액터 */
class Npc : public Actor
{
public:
    ~Npc() override = default;

    /** @return 상호작용 메시지와 표시 색상 */
    virtual NpcResponse interact();

protected:
    std::vector<std::string> _dialogue; ///< interact()에서 순환하는 대사 목록.
    int _dialogueIndex = 0; ///< _dialogue의 현재 인덱스.
};

// ---- Concrete NPC types ----

/** 고정 대사를 말하는 NPC */
class Villager : public Npc
{
public:
    /**
     * @param npcName 표시 이름
     * @param g 맵에 렌더링할 글리프
     * @param col 글리프 색상
     * @param px 스폰 X
     * @param py 스폰 Y
     * @param lines 순환 순서의 대사 라인 목록
     */
    Villager(std::string const & npcName, char32_t g, Color col,
             int px, int py, std::vector<std::string> const & lines);
};

/**
 * 대화형 NPC를 생성하는 팩토리 헬퍼
 * @param name 표시 이름
 * @param glyph 맵 글리프
 * @param color 글리프 색상
 * @param x 스폰 X
 * @param y 스폰 Y
 * @param lines 대사 라인 목록
 * @return 할당된 NPC 인스턴스
 */
std::unique_ptr<Npc> makeNpc(std::string const & name, char32_t glyph, Color color,
                             int x, int y, std::vector<std::string> const & lines);

} // namespace monorealm
