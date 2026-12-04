#pragma once

/**
 * @file
 * @brief Hash the `CToolSettings` fields that change an emitted toolpath.
 * @details One hash for Output dirty tracking and the 3D preview, so the two cannot drift
 * apart about whether a tool change matters.
 */

#include <cstdint>

#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/**
 * @brief Fingerprint of CToolSettings fields that change emitted G-code / Toolpath 3D.
 * @details Shared so Output dirty tracking and the 3D preview cannot drift. Mixes every
 * field that changes emitted G-code / Toolpath 3D (leads, fillet, feeds, arcs,
 * back-to-back, lag compensation). Lag / gap / contact Z change emitted XY
 * (ferrule warp); they are emit geometry, not bed-strip width. Brush-width
 * fields stay out - they only affect the bed strip and Brush Touch recolour.
 * Position in the mix sequence distinguishes fields; adding one is another mix() line.
 */
uint32_t toolEmitFingerprint(const ecs::CToolSettings& t);

} // namespace plot
} // namespace rigkit
