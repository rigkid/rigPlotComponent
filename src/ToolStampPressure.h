#pragma once

/**
 * @file ToolStampPressure.h
 * @brief Stamp press Z from the die pressure range and load-step mix.
 * @details Tool Down is the zero. Full may go negative (plunge past Tool
 * Down); Max offset is ≥ 0 lift toward Tool Up. Machine sign follows Tool
 * Up vs Tool Down. Path `pathZOffsets` (when set on a stamp) win over the
 * curve so a pressure-test grid can pin each row.
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "CPaths.h"
#include "CStamp.h"
#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/** @brief Preview alpha scale at lightest pressure (stand-in, not measured ink). */
inline constexpr float kStampPressurePreviewFade = 0.35f;

/** @brief 0 = full pressure, 1 = light. Missing mix slots are 0. */
inline float stampPressureMix(const ecs::CStamp& stamp, int step) {
	if (step < 0 || stamp.pressureMix.empty()) {
		return 0.f;
	}
	const size_t i = static_cast<size_t>(step);
	if (i >= stamp.pressureMix.size()) {
		return 0.f;
	}
	return std::clamp(stamp.pressureMix[i], 0.f, 1.f);
}

/**
 * @brief Offset toward Tool Up (mm) for a 0..1 mix.
 * @details Full is signed (negative = plunge). Max offset is abs; light end
 * is at least Full. Old negative Max JSON is taken as abs.
 */
inline float stampLiftMm(const ecs::CStamp& stamp, float mix) {
	const float full = stamp.pressureFullMm;
	const float light = std::max(full, std::abs(stamp.pressureLightMm));
	return full + (light - full) * std::clamp(mix, 0.f, 1.f);
}

/** @brief Absolute machine Z for a load step from the pressure curve. */
inline float stampPressZ(const ecs::CToolSettings& tool, int step) {
	const float lift = stampLiftMm(tool.stamp, stampPressureMix(tool.stamp, step));
	const float dirUp = (tool.toolUpZ >= tool.toolDownZ) ? 1.f : -1.f;
	return tool.toolDownZ + dirUp * lift;
}

/**
 * @brief Absolute press Z for one stamp path.
 * @details Non-empty `pathZOffsets` supply the lift (first anchor); else the
 * pressure curve for `stampStep`. Non-stamp paths return Tool Down.
 */
inline float stampPressZForPath(const ecs::CToolSettings& tool, const ecs::CPaths& paths,
								size_t pi) {
	const int step = paths.stampStep(pi);
	if (step < 0) {
		return tool.toolDownZ;
	}
	if (pi < paths.pathZOffsets.size() && !paths.pathZOffsets[pi].empty()) {
		// Signed: negative = plunge past Tool Down (paper-slip Full).
		const float lift = paths.pathZOffsets[pi].front();
		const float dirUp = (tool.toolUpZ >= tool.toolDownZ) ? 1.f : -1.f;
		return tool.toolDownZ + dirUp * lift;
	}
	return stampPressZ(tool, step);
}

/**
 * @brief Gradation opacity faded by pressure mix for on-screen preview.
 * @details Full pressure keeps @p gradationOpacity; lightest multiplies by
 * @ref kStampPressurePreviewFade.
 */
inline float stampPreviewOpacity(const ecs::CStamp& stamp, int step, float gradationOpacity) {
	const float mix = stampPressureMix(stamp, step);
	const float fade = 1.f + (kStampPressurePreviewFade - 1.f) * mix;
	return std::clamp(gradationOpacity, 0.f, 1.f) * fade;
}

/**
 * @brief Sanitized overstamp makeup for @p stamp (darkest gradient first).
 * @details Drops presses outside `gradation` and empty gradient steps. An
 * empty stored makeup falls back to one gradient per base stamp (the old
 * single-press behaviour), so pre-makeup tools keep printing.
 */
inline std::vector<std::vector<int>> stampGradientMakeup(const ecs::CStamp& stamp) {
	const int bases = static_cast<int>(stamp.gradation.size());
	std::vector<std::vector<int>> out;
	for (const auto& level : stamp.gradientMakeup) {
		std::vector<int> presses;
		for (const int step : level) {
			if (step >= 0 && step < bases) {
				presses.push_back(step);
			}
		}
		if (!presses.empty()) {
			out.push_back(std::move(presses));
		}
	}
	if (out.empty()) {
		for (int step = 0; step < bases; ++step) {
			out.push_back({step});
		}
	}
	return out;
}

/**
 * @brief Combined opacity of one gradient step under multiply-on-white.
 * @details Presses stack as `1 - prod(1 - a_i)` over the base opacities -
 * the same stacking the bed preview uses for co-located presses.
 */
inline float stampGradientOpacity(const ecs::CStamp& stamp, const std::vector<int>& presses) {
	float paper = 1.f;
	for (const int step : presses) {
		if (step >= 0 && step < static_cast<int>(stamp.gradation.size())) {
			paper *= 1.f - std::clamp(stamp.gradation[static_cast<size_t>(step)], 0.f, 1.f);
		}
	}
	return std::clamp(1.f - paper, 0.f, 1.f);
}

/** @brief Combined opacity per gradient step (darkest first). */
inline std::vector<float> stampGradientOpacities(const ecs::CStamp& stamp) {
	std::vector<float> out;
	for (const auto& level : stampGradientMakeup(stamp)) {
		out.push_back(stampGradientOpacity(stamp, level));
	}
	return out;
}

/**
 * @brief Quantize a stamp centre (mm) so co-located presses share a preview cell.
 * @details 0.01 mm bins — enough to merge overstamp stacks, not neighbouring dies.
 */
inline uint64_t stampPreviewCellKey(float xMm, float yMm) {
	const auto xi =
		static_cast<uint32_t>(static_cast<int>(std::lround(static_cast<double>(xMm) * 100.0)));
	const auto yi =
		static_cast<uint32_t>(static_cast<int>(std::lround(static_cast<double>(yMm) * 100.0)));
	return (static_cast<uint64_t>(xi) << 32) | static_cast<uint64_t>(yi);
}

/**
 * @brief Running preview density for stacked presses on one cell.
 * @details Starts on white paper and multiplies each press as
 * `paper *= mix(1, ink, a)` — stacks saturate toward the ink (print-like),
 * not toward black and not via alpha-over blow-out on a dark bed.
 */
struct StampPreviewDensity {
	glm::vec3 paper{1.f, 1.f, 1.f};
	int presses = 0;

	void add(float opacity, const glm::vec3& ink) {
		const float a = std::clamp(opacity, 0.f, 1.f);
		paper.x *= (1.f - a) + a * ink.x;
		paper.y *= (1.f - a) + a * ink.y;
		paper.z *= (1.f - a) + a * ink.z;
		++presses;
	}

	/** @brief Opaque multiply result (already composited on white). */
	glm::vec4 color() const { return {paper.x, paper.y, paper.z, 1.f}; }
};

/**
 * @brief Preview colour for @p presses of one ink/opacity stacked on a cell.
 */
inline glm::vec4 stampPreviewStackedColor(const glm::vec3& ink, float opacity, int presses) {
	StampPreviewDensity d;
	const int n = std::max(1, presses);
	for (int i = 0; i < n; ++i) {
		d.add(opacity, ink);
	}
	return d.color();
}

/** @brief Offset toward Tool Up (mm) for an even row of a pressure test grid. */
inline float stampPressureTestLiftMm(const ecs::CStamp& stamp, int row, int rows) {
	const float full = stamp.pressureFullMm;
	const float light = std::max(full, std::abs(stamp.pressureLightMm));
	if (rows <= 1) {
		return full;
	}
	const float t = static_cast<float>(std::clamp(row, 0, rows - 1)) / static_cast<float>(rows - 1);
	return full + (light - full) * t;
}

} // namespace plot
} // namespace rigkit
