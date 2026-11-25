#pragma once

#include <cstdint>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Stamp-resolution finder preview - data only.
 * @details One cell per stamp die pitch after resample / tone / dither.
 * `bright` is cols*rows floats (0 = black, 1 = white). Draw rect mirrors the
 * source working raster frame in mm. Pixel buffer regenerates from
 * `CWorkingRaster` + process + die; not a second source of truth.
 */
struct CStampPreview {
	int cols = 0;
	int rows = 0;
	float cellW = 1.f;
	float cellH = 1.f;
	float drawX = 0.f;
	float drawY = 0.f;
	float drawW = 0.f;
	float drawH = 0.f;
	std::vector<float> bright;
	/** @brief Fingerprint of source + process + die used to build this buffer. */
	uint64_t inputKey = 0;

	bool empty() const {
		return cols <= 0 || rows <= 0 ||
			   bright.size() < static_cast<size_t>(cols) * static_cast<size_t>(rows);
	}

	float sample(int cx, int cy) const {
		if (empty() || cx < 0 || cy < 0 || cx >= cols || cy >= rows) {
			return 1.f;
		}
		return bright[static_cast<size_t>(cy * cols + cx)];
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Cols", EPT_INT, &cols},		 {1, "Rows", EPT_INT, &rows},
				{2, "Cell W", EPT_FLOAT, &cellW},	 {3, "Cell H", EPT_FLOAT, &cellH},
				{4, "Draw X", EPT_FLOAT, &drawX},	 {5, "Draw Y", EPT_FLOAT, &drawY},
				{6, "Draw W", EPT_FLOAT, &drawW},	 {7, "Draw H", EPT_FLOAT, &drawH}};
	}
};

} // namespace ecs
} // namespace rigkit
