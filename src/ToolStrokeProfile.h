#pragma once

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <vector>

#include "CToolSettings.h"
#include "ToolLeadMotion.h"

namespace rigkit {
namespace plot {

/**
 * @file ToolStrokeProfile.h
 * @brief Mark width from plunge depth, and per-sample stroke profiles.
 * @details The brush is thinner at the tip and fatter deeper - widthAtZ is the
 * single place that answers "how wide is the mark at this Z". sampleStrokeProfile
 * walks a flattened polyline and returns {point, z, width} using the same lead
 * overlap Z the G-code emitter produces, so the bed preview and the machine
 * describe the same taper.
 */

struct StrokeSample {
	glm::vec2 point{0.f};
	float z = 0.f;       ///< Absolute machine Z (toolDownZ + lead/depth offsets).
	float widthMm = 0.f; ///< Mark width at this sample.
};

/**
 * @brief Cubic Bézier through P0(0,0), P1(x1,y1), P2(x2,y2), P3(1,1).
 * @details Evaluated as y for a given x, the way a CSS timing function is:
 * invert x(t) then read y(t). Clamping the x controls to 0..1 keeps x(t)
 * monotonic, so there is exactly one y per x. y is deliberately unclamped  - 
 * above 1 the brush sides bow out past Max Width, below 0 they pinch inside
 * the tip.
 */
inline float bezierShape01(float x, float x1, float y1, float x2, float y2) {
	x1 = std::clamp(x1, 0.f, 1.f);
	x2 = std::clamp(x2, 0.f, 1.f);
	x = std::clamp(x, 0.f, 1.f);
	if (x <= 0.f) {
		return 0.f;
	}
	if (x >= 1.f) {
		return 1.f;
	}
	// Bernstein form with the two fixed endpoints folded in (c0 = 0, c3 = 1).
	auto curve = [](float c1, float c2, float t) {
		const float mt = 1.f - t;
		return 3.f * mt * mt * t * c1 + 3.f * mt * t * t * c2 + t * t * t;
	};
	auto slope = [](float c1, float c2, float t) {
		const float mt = 1.f - t;
		return 3.f * mt * mt * c1 + 6.f * mt * t * (c2 - c1) + 3.f * t * t * (1.f - c2);
	};

	float t = x; // x(t) never strays far from t, so this is a good seed.
	for (int i = 0; i < 8; ++i) {
		const float err = curve(x1, x2, t) - x;
		if (std::abs(err) < 1e-6f) {
			break;
		}
		const float d = slope(x1, x2, t);
		if (std::abs(d) < 1e-6f) {
			break; // Flat spot: Newton cannot help, fall through to bisection.
		}
		t = std::clamp(t - err / d, 0.f, 1.f);
	}
	if (std::abs(curve(x1, x2, t) - x) > 1e-5f) {
		float lo = 0.f;
		float hi = 1.f;
		for (int i = 0; i < 32; ++i) {
			t = 0.5f * (lo + hi);
			if (curve(x1, x2, t) < x) {
				lo = t;
			} else {
				hi = t;
			}
		}
	}
	return curve(y1, y2, t);
}

/** @brief Unit side profile at depth fraction @p t, from the tool's Bézier handles. */
inline float taperShape01(const ecs::CToolSettings& tool, float t) {
	return bezierShape01(t, tool.toolTaperP1x, tool.toolTaperP1y, tool.toolTaperP2x,
						 tool.toolTaperP2y);
}

/**
 * @brief Mark width (mm) at absolute machine Z.
 * @details Depth is measured below toolContactZ in the plunge direction
 * (toward toolDownZ from toolUpZ). Zero taper height reproduces a constant-width
 * pen. Above contact the width clamps to tip width.
 */
inline float widthAtZ(const ecs::CToolSettings& tool, float z) {
	const float tip = std::max(0.f, tool.toolTipWidthMm);
	const float maxW = std::max(tip, tool.toolMaxWidthMm);
	const float H = std::max(0.f, tool.toolTaperHeightMm);
	if (H <= 1e-6f) {
		return tip; // constant-width pen
	}
	const float dirUp = (tool.toolUpZ >= tool.toolDownZ) ? 1.f : -1.f;
	const float depth = dirUp * (tool.toolContactZ - z);
	if (depth <= 0.f) {
		return tip;
	}
	const float t = std::clamp(depth / H, 0.f, 1.f);
	const float shaped = taperShape01(tool, t);
	return std::max(0.f, tip + (maxW - tip) * shaped);
}

/** @brief Width at the job's Tool Down Z (uniform depth, no per-vertex offsets). */
inline float effectiveToolWidthMm(const ecs::CToolSettings& tool) {
	return widthAtZ(tool, tool.toolDownZ);
}

/**
 * @brief Sample a flattened stroke: one entry per polyline vertex.
 * @param poly Flattened stroke in machine / document XY (mm).
 * @param tool Tool settings (leads + brush taper).
 * @param vertexZ Optional absolute Z per poly vertex (same size as poly). When
 * null, Z is toolDownZ plus the lead-overlap offset at that arc length.
 */
inline std::vector<StrokeSample> sampleStrokeProfile(const std::vector<glm::vec2>& poly,
													 const ecs::CToolSettings& tool,
													 const std::vector<float>* vertexZ = nullptr) {
	std::vector<StrokeSample> out;
	if (poly.size() < 2) {
		return out;
	}
	const float strokeLen = polylineLength(poly);
	const float landLate = leadOverlapInEffective(tool, strokeLen);
	const float liftEarly = leadOverlapOutEffective(tool, strokeLen);
	const float downZ = tool.toolDownZ;
	const bool useVertexZ = vertexZ && vertexZ->size() == poly.size();

	out.reserve(poly.size());
	float dist = 0.f;
	for (size_t i = 0; i < poly.size(); ++i) {
		if (i > 0) {
			dist += glm::length(poly[i] - poly[i - 1]);
		}
		const float baseZ = useVertexZ ? (*vertexZ)[i] : downZ;
		const float off =
			leadOverlapOffsetZAt(tool, baseZ, dist, strokeLen, landLate, liftEarly);
		StrokeSample s;
		s.point = poly[i];
		s.z = baseZ + off;
		s.widthMm = widthAtZ(tool, s.z);
		out.push_back(s);
	}
	return out;
}

/**
 * @brief Expand a stroke profile into a triangle strip (mm space).
 * @details Each vertex becomes a left/right pair offset by half-width along the
 * mitered normal. Sharp corners exceeding @p miterLimit fall back to a bevel.
 * Output is a triangle strip: L0,R0,L1,R1,... suitable for GL_TRIANGLE_STRIP.
 */
inline std::vector<glm::vec2> expandStrokeStrip(const std::vector<StrokeSample>& samples,
												float miterLimit = 4.f) {
	std::vector<glm::vec2> strip;
	const size_t n = samples.size();
	if (n < 2) {
		return strip;
	}
	strip.reserve(n * 2);

	auto unitDir = [](glm::vec2 d) -> glm::vec2 {
		const float len = glm::length(d);
		if (len < 1e-8f) {
			return {1.f, 0.f};
		}
		return d / len;
	};

	for (size_t i = 0; i < n; ++i) {
		glm::vec2 dir;
		if (i == 0) {
			dir = unitDir(samples[1].point - samples[0].point);
		} else if (i + 1 == n) {
			dir = unitDir(samples[n - 1].point - samples[n - 2].point);
		} else {
			const glm::vec2 d0 = unitDir(samples[i].point - samples[i - 1].point);
			const glm::vec2 d1 = unitDir(samples[i + 1].point - samples[i].point);
			dir = unitDir(d0 + d1);
			// Degenerate join (hairpin): fall back to outgoing direction.
			if (glm::dot(dir, dir) < 1e-8f) {
				dir = d1;
			}
		}
		const glm::vec2 normal{-dir.y, dir.x};
		const float half = 0.5f * std::max(0.f, samples[i].widthMm);

		// Miter scale: how much to stretch the normal to keep the outer edge
		// continuous. Cap with bevel when the join is too sharp.
		float scale = 1.f;
		if (i > 0 && i + 1 < n) {
			const glm::vec2 d0 = unitDir(samples[i].point - samples[i - 1].point);
			const glm::vec2 d1 = unitDir(samples[i + 1].point - samples[i].point);
			const glm::vec2 n0{-d0.y, d0.x};
			const float denom = glm::dot(normal, n0);
			if (std::abs(denom) > 1e-4f) {
				scale = 1.f / denom;
				if (std::abs(scale) > miterLimit) {
					scale = (scale > 0.f ? 1.f : -1.f); // bevel ≈ unit normal
				}
			}
		}

		const glm::vec2 offset = normal * (half * scale);
		strip.push_back(samples[i].point - offset);
		strip.push_back(samples[i].point + offset);
	}
	return strip;
}

} // namespace plot
} // namespace rigkit
