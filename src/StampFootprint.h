#pragma once

/**
 * @file
 * @brief Pure die outline from @ref ecs::CStamp fields (mm, origin-centred).
 * @details One owner for finders emit, UI die preview, and smoke tools. Closing
 * point is omitted so callers Close / polyline as they need.
 */

#include "CStamp.h"

#include <glm/glm.hpp>
#include <vector>

namespace rigkit {
namespace ecs {

/**
 * @brief Die outline centred on the origin, in millimetres.
 * @details Square = four corners. Round = 32-segment ellipse. Custom maps
 * `outline` from the 0-1 box into width/height mm (duplicate close dropped).
 */
std::vector<glm::vec2> stampFootprint(const CStamp& stamp);

} // namespace ecs
} // namespace rigkit
