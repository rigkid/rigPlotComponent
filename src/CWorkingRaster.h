#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Greyscale working image for finders - data only.
 * @details `grey` is w*h bytes (0 = black, 255 = white). Draw rect is mm for
 * pixel <-> world mapping. No GPU / window handles.
 */
struct CWorkingRaster {
	int w = 0;
	int h = 0;
	std::vector<uint8_t> grey;
	float drawX = 0.f;
	float drawY = 0.f;
	float drawW = 0.f;
	float drawH = 0.f;
	/** @brief Bumped when grey bytes change so stamp preview can invalidate. */
	uint32_t revision = 0;
	/// File the grey bytes were loaded from. Pixel bytes are not persisted in
	/// `.rig`, so a reopened document reloads them from here (or from the
	/// layer's placed `CImages` item). Empty when built in memory.
	std::string sourcePath;

	bool empty() const { return w <= 0 || h <= 0 || grey.size() < static_cast<size_t>(w * h); }

	uint8_t sample(int x, int y) const {
		if (empty() || x < 0 || y < 0 || x >= w || y >= h) {
			return 255;
		}
		return grey[static_cast<size_t>(y * w + x)];
	}

	/** @brief Sample with bilinear-ish nearest at mm position in draw rect. */
	uint8_t sampleMm(float mmX, float mmY) const {
		if (empty() || drawW <= 0.f || drawH <= 0.f) {
			return 255;
		}
		const float u = (mmX - drawX) / drawW;
		const float v = (mmY - drawY) / drawH;
		if (u < 0.f || v < 0.f || u > 1.f || v > 1.f) {
			return 255;
		}
		const int x = static_cast<int>(u * static_cast<float>(w - 1) + 0.5f);
		const int y = static_cast<int>(v * static_cast<float>(h - 1) + 0.5f);
		return sample(x, y);
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Width", EPT_INT, &w},		  {1, "Height", EPT_INT, &h},
				{2, "Draw X", EPT_FLOAT, &drawX}, {3, "Draw Y", EPT_FLOAT, &drawY},
				{4, "Draw W", EPT_FLOAT, &drawW}, {5, "Draw H", EPT_FLOAT, &drawH}};
	}
};

} // namespace ecs
} // namespace rigkit
