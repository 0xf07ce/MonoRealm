/** @file */

#include "Npc.h"

#include <memory>

namespace monorealm
{

// ---------------------------------------------------------------------------
// Npc base — default cyclic dialogue
// ---------------------------------------------------------------------------

NpcResponse Npc::interact()
{
    if (_dialogue.empty())
        return {name + ": ...", Palette::CYAN};

    std::string line = name + ": " + _dialogue[_dialogueIndex];
    _dialogueIndex = (_dialogueIndex + 1) % static_cast<int>(_dialogue.size());
    return {std::move(line), Palette::CYAN};
}

// ---------------------------------------------------------------------------
// Villager
// ---------------------------------------------------------------------------

Villager::Villager(std::string const & npcName, char32_t g, Color col,
                   int px, int py, std::vector<std::string> const & lines)
{
    name = npcName;
    glyph = g;
    color = col;
    x = px;
    y = py;
    hp = 1;
    maxHp = 1;
    strength = 0;
    _dialogue = lines;
}

// ---------------------------------------------------------------------------
// Factory
// ---------------------------------------------------------------------------

std::unique_ptr<Npc> makeNpc(std::string const & name, char32_t glyph, Color color,
                             int x, int y, std::vector<std::string> const & lines)
{
    return std::make_unique<Villager>(name, glyph, color, x, y, lines);
}

} // namespace monorealm
