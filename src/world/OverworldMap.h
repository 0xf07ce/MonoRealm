#pragma once

#include "OverworldTerrain.h"

#include <cstdint>
#include <string>
#include <vector>

namespace monorealm
{

/** 오버월드 맵 사이를 잇는 포털 연결 정보 */
struct OverworldPortal
{
    int x = 0; ///< 시작 X 좌표.
    int y = 0; ///< 시작 Y 좌표.
    int targetWorldId = 0; ///< 목적지 월드 식별자.
    int targetX = 0; ///< 목적지 X 좌표.
    int targetY = 0; ///< 목적지 Y 좌표.
};

/** 픽셀 데이터 기반 오버월드 지형 맵(포털 메타데이터 포함) */
class OverworldMap
{
public:
    static constexpr int MAX_CELLS = 262144; // 512x512

    /**
     * 회색조 PNG에서 지형 데이터를 로드한다
     * @param path PNG 파일 경로
     * @return 성공 시 true
     */
    bool loadFromPng(std::string const & path);

    int width() const { return _width; }
    int height() const { return _height; }
    int worldId() const { return _worldId; }
    void setWorldId(int id) { _worldId = id; }

    /** @return (x, y)가 맵 경계 내부면 true */
    bool inBounds(int x, int y) const;
    /** @return (x, y)의 지형 타입 */
    OverworldTerrain at(int x, int y) const;
    /** @return (x, y)의 지형이 이동 가능하면 true */
    bool passable(int x, int y) const;
    /** 경계 내부일 때 (x, y)의 지형 값을 설정한다 */
    void setTerrain(int x, int y, OverworldTerrain t);

    /** 포털 엔드포인트 하나를 추가한다 */
    void addPortal(OverworldPortal const & portal);
    /** @return (x, y)의 포털, 없으면 nullptr */
    OverworldPortal const * portalAt(int x, int y) const;
    std::vector<OverworldPortal> const & portals() const { return _portals; }

private:
    int _width = 0;
    int _height = 0;
    int _worldId = 0;
    std::vector<OverworldTerrain> _terrain;
    std::vector<OverworldPortal> _portals;
};

} // namespace monorealm
