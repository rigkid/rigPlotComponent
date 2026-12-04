#include "ToolStampPressure.h"

#include <algorithm>
#include <cmath>

namespace rigkit {
namespace plot {

float stampPressureMix(const ecs::CStamp& stamp, int step) {
	if (step < 0 || stamp.pressureMix.empty()) {
		return 0.f;
	}
	const size_t i = static_cast<size_t>(step);
	if (i >= stamp.pressureMix.size()) {
		return 0.f;
	}
	return std::clamp(stamp.pressureMix[i], 0.f, 1.f);
}

float stampLiftMm(const ecs::CStamp& stamp, float mix) {
	const float full = stamp.pressureFullMm;
	const float light = std::max(full, std::abs(stamp.pressureLightMm));
	return full + (light - full) * std::clamp(mix, 0.f, 1.f);
}

void clampStampPressure(ecs::CStamp& stamp) {
	stamp.pressureLightMm = std::abs(stamp.pressureLightMm);
	if (stamp.pressureLightMm < stamp.pressureFullMm) {
		stamp.pressureLightMm = stamp.pressureFullMm;
	}
}

float stampPressZ(const ecs::CToolSettings& tool, int step) {
	const float lift = stampLiftMm(tool.stamp, stampPressureMix(tool.stamp, step));
	const float dirUp = (tool.toolUpZ >= tool.toolDownZ) ? 1.f : -1.f;
	return tool.toolDownZ + dirUp * lift;
}

float stampPressZForPath(const ecs::CToolSettings& tool, const ecs::CPaths& paths, size_t pi) {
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

float stampPreviewOpacity(const ecs::CStamp& stamp, int step, float gradationOpacity) {
	const float mix = stampPressureMix(stamp, step);
	const float fade = 1.f + (kStampPressurePreviewFade - 1.f) * mix;
	return std::clamp(gradationOpacity, 0.f, 1.f) * fade;
}

std::vector<std::vector<int>> stampGradientMakeup(const ecs::CStamp& stamp) {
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

float stampGradientOpacity(const ecs::CStamp& stamp, const std::vector<int>& presses) {
	float paper = 1.f;
	for (const int step : presses) {
		if (step >= 0 && step < static_cast<int>(stamp.gradation.size())) {
			paper *= 1.f - std::clamp(stamp.gradation[static_cast<size_t>(step)], 0.f, 1.f);
		}
	}
	return std::clamp(1.f - paper, 0.f, 1.f);
}

std::vector<float> stampGradientOpacities(const ecs::CStamp& stamp) {
	std::vector<float> out;
	for (const auto& level : stampGradientMakeup(stamp)) {
		out.push_back(stampGradientOpacity(stamp, level));
	}
	return out;
}

uint64_t stampPreviewCellKey(float xMm, float yMm) {
	const auto xi =
		static_cast<uint32_t>(static_cast<int>(std::lround(static_cast<double>(xMm) * 100.0)));
	const auto yi =
		static_cast<uint32_t>(static_cast<int>(std::lround(static_cast<double>(yMm) * 100.0)));
	return (static_cast<uint64_t>(xi) << 32) | static_cast<uint64_t>(yi);
}

void StampPreviewDensity::add(float opacity, const glm::vec3& ink) {
	const float a = std::clamp(opacity, 0.f, 1.f);
	paper.x *= (1.f - a) + a * ink.x;
	paper.y *= (1.f - a) + a * ink.y;
	paper.z *= (1.f - a) + a * ink.z;
	++presses;
}

glm::vec4 StampPreviewDensity::color() const {
	return {paper.x, paper.y, paper.z, 1.f};
}

glm::vec4 stampPreviewStackedColor(const glm::vec3& ink, float opacity, int presses) {
	StampPreviewDensity d;
	const int n = std::max(1, presses);
	for (int i = 0; i < n; ++i) {
		d.add(opacity, ink);
	}
	return d.color();
}

float stampPressureTestLiftMm(const ecs::CStamp& stamp, int row, int rows) {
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
