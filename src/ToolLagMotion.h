#pragma once

/**
 * @file
 * @brief Warp a contact polyline to the tool-center path that paints it.
 * @details The taut inverse is still F = D + L * T: the patch travels along the
 * tuft, so the ferrule sits one lead up the contact tangent. L is no longer a
 * single trail length - it is lagAtZ at each sample (Bezier from lagTipMm to
 * lagMaxMm). Open ends also add gapAtZ so the tip, not the patch centre, lands
 * on the artwork endpoint.
 *
 * Long chords are split so a step stays a fraction of local L. On a circle that
 * is what turns D + L T into the concentric command of radius sqrt(R^2 + L^2)
 * instead of a coarse polygon. Sharp turns (more than 90 deg) pivot the ferrule
 * around the contact point; the bristles do not jump.
 *
 * Artwork CPaths stay the contact path. Only emit and the 3D preview consume
 * this warp. The Karimov alpha integral is the forward problem (handle to
 * patch) and is not applied here.
 */

#include <vector>

#include "ToolLeadMotion.h"
#include "ToolStrokeProfile.h"

namespace rigkit {
namespace plot {

struct LagWarp {
	std::vector<glm::vec2> xy;
	std::vector<float> z;
};

glm::vec2 lagTangentAt(const std::vector<glm::vec2>& p, size_t i, bool closed);

float lagLeadMm(const ecs::CToolSettings& tool, float z, bool addGap);

/**
 * @brief Insert samples so no chord is longer than a quarter of local lead.
 * @details F = D + L T on a long straight is exact at the ends. On a curve a
 * long chord misses the concentric offset; splitting keeps T local.
 */
void densifyForLag(std::vector<glm::vec2>& xy, std::vector<float>& z,
						  const ecs::CToolSettings& tool);

/**
 * @brief Tool-center polyline that drags the contact patch along @p contact.
 * @param contact Flattened artwork / contact samples.
 * @param absZ Absolute machine Z, same length as @p contact.
 */
LagWarp compensateLag(const std::vector<glm::vec2>& contact, const std::vector<float>& absZ,
							 const ecs::CToolSettings& tool);

} // namespace plot
} // namespace rigkit
