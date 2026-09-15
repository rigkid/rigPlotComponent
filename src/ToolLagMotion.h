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

#include <algorithm>
#include <cmath>
#include <vector>

#include "ToolLeadMotion.h"
#include "ToolStrokeProfile.h"

namespace rigkit {
namespace plot {

struct LagWarp {
	std::vector<glm::vec2> xy;
	std::vector<float> z;
};

inline glm::vec2 lagTangentAt(const std::vector<glm::vec2>& p, size_t i, bool closed) {
	const size_t n = p.size();
	if (n < 2) {
		return {1.f, 0.f};
	}
	if (closed) {
		const size_t count = n - 1;
		const size_t prev = (i + count - 1) % count;
		const size_t next = (i + 1) % count;
		return unitOrFallback(p[next] - p[prev]);
	}
	if (i == 0) {
		return unitOrFallback(p[1] - p[0]);
	}
	if (i + 1 == n) {
		return unitOrFallback(p[n - 1] - p[n - 2]);
	}
	return unitOrFallback(p[i + 1] - p[i - 1]);
}

inline float lagLeadMm(const ecs::CToolSettings& tool, float z, bool addGap) {
	const float r = lagAtZ(tool, z);
	return addGap ? r + gapAtZ(tool, z) : r;
}

/**
 * @brief Insert samples so no chord is longer than a quarter of local lead.
 * @details F = D + L T on a long straight is exact at the ends. On a curve a
 * long chord misses the concentric offset; splitting keeps T local.
 */
inline void densifyForLag(std::vector<glm::vec2>& xy, std::vector<float>& z,
						  const ecs::CToolSettings& tool) {
	const size_t n = xy.size();
	if (n < 2 || z.size() != n) {
		return;
	}
	std::vector<glm::vec2> outXy;
	std::vector<float> outZ;
	outXy.reserve(n * 2);
	outZ.reserve(n * 2);
	outXy.push_back(xy[0]);
	outZ.push_back(z[0]);
	for (size_t i = 1; i < n; ++i) {
		const glm::vec2 d = xy[i] - xy[i - 1];
		const float seg = glm::length(d);
		const float L = std::max(lagAtZ(tool, 0.5f * (z[i - 1] + z[i])), 1e-3f);
		const int steps = std::clamp(static_cast<int>(std::ceil(seg / (0.25f * L))), 1, 32);
		for (int s = 1; s <= steps; ++s) {
			const float t = static_cast<float>(s) / static_cast<float>(steps);
			outXy.push_back(xy[i - 1] + d * t);
			outZ.push_back(z[i - 1] + (z[i] - z[i - 1]) * t);
		}
	}
	xy.swap(outXy);
	z.swap(outZ);
}

/**
 * @brief Tool-center polyline that drags the contact patch along @p contact.
 * @param contact Flattened artwork / contact samples.
 * @param absZ Absolute machine Z, same length as @p contact.
 */
inline LagWarp compensateLag(const std::vector<glm::vec2>& contact, const std::vector<float>& absZ,
							 const ecs::CToolSettings& tool) {
	LagWarp out;
	const size_t n0 = contact.size();
	if (n0 < 2 || absZ.size() != n0) {
		out.xy = contact;
		out.z = absZ;
		return out;
	}

	bool any = false;
	for (size_t i = 0; i < n0; ++i) {
		if (lagLeadMm(tool, absZ[i], true) > 1e-5f) {
			any = true;
			break;
		}
	}
	if (!any) {
		out.xy = contact;
		out.z = absZ;
		return out;
	}

	out.xy = contact;
	out.z = absZ;
	densifyForLag(out.xy, out.z, tool);

	const size_t n = out.xy.size();
	const bool closed = n >= 3 && glm::length(out.xy[0] - out.xy[n - 1]) < 1e-4f;
	const std::vector<glm::vec2> D = out.xy;
	const std::vector<float> Z = out.z;
	out.xy.clear();
	out.z.clear();
	out.xy.reserve(n + 16);
	out.z.reserve(n + 16);

	constexpr float kLoose = 1.57079633f; // 90 deg - bristles lose tension
	constexpr float kStep = 0.25f;
	glm::vec2 prevT{1.f, 0.f};
	for (size_t i = 0; i < n; ++i) {
		if (closed && i + 1 == n) {
			if (!out.xy.empty()) {
				out.xy.push_back(out.xy.front());
				out.z.push_back(out.z.front());
			}
			break;
		}
		const bool endGap = !closed && (i == 0 || i + 1 == n);
		const glm::vec2 T = lagTangentAt(D, i, closed);
		const float L = lagLeadMm(tool, Z[i], endGap);
		if (i > 0 && L > 1e-4f) {
			const float cross = prevT.x * T.y - prevT.y * T.x;
			const float ang = std::atan2(cross, glm::dot(prevT, T));
			if (std::abs(ang) > kLoose) {
				const int steps =
					std::clamp(static_cast<int>(std::ceil(std::abs(ang) / kStep)), 1, 16);
				for (int s = 1; s < steps; ++s) {
					const float t = static_cast<float>(s) / static_cast<float>(steps);
					const float a = ang * t;
					const float c = std::cos(a);
					const float sn = std::sin(a);
					const glm::vec2 rot{prevT.x * c - prevT.y * sn, prevT.x * sn + prevT.y * c};
					out.xy.push_back(D[i] + rot * L);
					out.z.push_back(Z[i]);
				}
			}
		}
		out.xy.push_back(D[i] + T * L);
		out.z.push_back(Z[i]);
		prevT = T;
	}
	return out;
}

} // namespace plot
} // namespace rigkit
