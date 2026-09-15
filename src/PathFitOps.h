#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "CPath.h"

namespace rigkit {
namespace pathEdit {

/**
 * @brief Fit closed Clipper rings back to LineTo / CubicTo (Schneider-style).
 * @details Sharp corners stay corners (miter/bevel). Round joins become cubics.
 * @p tolMm is the allowed chord error - same meaning as flatten tolerance.
 * Falls back to a polyline ring if a span cannot be fitted.
 */
ecs::CPath fitRingsToPath(const std::vector<std::vector<glm::vec2>>& rings, float tolMm);

} // namespace pathEdit
} // namespace rigkit
