#include "PlotterPresets.h"

#include <cmath>

namespace rigkit {
namespace plot {
namespace {

bool nearEq(float a, float b, float eps = 0.01f) {
	return std::abs(a - b) < eps;
}

} // namespace

const std::vector<PaperPreset>& builtinPaperPresets() {
	static const std::vector<PaperPreset> k = {
		{"A5 Portrait", 148.f, 210.f},
		{"A5 Landscape", 210.f, 148.f},
		{"A4 Portrait", 210.f, 297.f},
		{"A4 Landscape", 297.f, 210.f},
		{"A3 Portrait", 297.f, 420.f},
		{"A3 Landscape", 420.f, 297.f},
	};
	return k;
}

bool applyPaperPreset(std::size_t index, glm::vec2& sizeMM) {
	const auto& presets = builtinPaperPresets();
	if (index >= presets.size()) {
		return false;
	}
	const auto& p = presets[index];
	sizeMM = {p.w, p.h};
	return true;
}

std::size_t findPaperPresetIndex(const glm::vec2& sizeMM) {
	const auto& presets = builtinPaperPresets();
	for (std::size_t i = 0; i < presets.size(); ++i) {
		const auto& p = presets[i];
		if (nearEq(sizeMM.x, p.w) && nearEq(sizeMM.y, p.h)) {
			return i;
		}
	}
	return static_cast<std::size_t>(-1);
}

} // namespace plot
} // namespace rigkit
