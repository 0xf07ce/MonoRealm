/** @file */

#include "OverworldMap.h"

#include <stb/stb_image.h>
#include <SDL3/SDL.h>

namespace monorealm
{

bool OverworldMap::loadFromPng(std::string const & path)
{
    int w = 0;
    int h = 0;
    int channels = 0;
    // Load as single-channel grayscale
    unsigned char * pixels = stbi_load(path.c_str(), &w, &h, &channels, 1);
    if (!pixels)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
            "Failed to load overworld PNG: %s (%s)", path.c_str(), stbi_failure_reason());
        return false;
    }

    _width = w;
    _height = h;

    if (_width * _height > MAX_CELLS)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
            "Overworld map too large: %dx%d (max %d cells)", _width, _height, MAX_CELLS);
        stbi_image_free(pixels);
        return false;
    }

    _terrain.resize(_width * _height);
    for (int i = 0; i < _width * _height; ++i)
        _terrain[i] = classifyTerrain(pixels[i]);

    stbi_image_free(pixels);
    return true;
}

bool OverworldMap::inBounds(int x, int y) const
{
    return x >= 0 && x < _width && y >= 0 && y < _height;
}

OverworldTerrain OverworldMap::at(int x, int y) const
{
    if (!inBounds(x, y))
        return OverworldTerrain::DeepWater;
    return _terrain[y * _width + x];
}

bool OverworldMap::passable(int x, int y) const
{
    return inBounds(x, y) && overworldPassable(at(x, y));
}

void OverworldMap::setTerrain(int x, int y, OverworldTerrain t)
{
    if (inBounds(x, y))
        _terrain[y * _width + x] = t;
}

void OverworldMap::addPortal(OverworldPortal const & portal)
{
    _portals.push_back(portal);
}

OverworldPortal const * OverworldMap::portalAt(int x, int y) const
{
    for (auto const & p : _portals)
    {
        if (p.x == x && p.y == y)
            return &p;
    }
    return nullptr;
}

} // namespace monorealm
