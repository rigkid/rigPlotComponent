#include "StampFootprint.h"

#include <algorithm>
#include <cmath>

namespace rigkit {
namespace ecs {

std::vector<glm::vec2> stampFootprint(const CStamp& stamp) {
	const float w = std::max(0.1f, stamp.widthMm);
	const float h = std::max(0.1f, stamp.heightMm);
	std::vector<glm::vec2> pts;
	if (stamp.shape == static_cast<int>(StampShape::Square)) {
		pts = {{-w * 0.5f, -h * 0.5f},
			   {w * 0.5f, -h * 0.5f},
			   {w * 0.5f, h * 0.5f},
			   {-w * 0.5f, h * 0.5f}};
	} else if (stamp.shape == static_cast<int>(StampShape::Custom) && stamp.outline.size() >= 3) {
		for (const auto& p : stamp.outline) {
			pts.push_back({(p.x - 0.5f) * w, (p.y - 0.5f) * h});
		}
		if (pts.size() > 3 && glm::length(pts.front() - pts.back()) < 1e-5f) {
			pts.pop_back();
		}
	} else {
		constexpr int kSegments = 32;
		for (int i = 0; i < kSegments; ++i) {
			const float a = 6.28318530718f * static_cast<float>(i) / static_cast<float>(kSegments);
			pts.push_back({std::cos(a) * w * 0.5f, std::sin(a) * h * 0.5f});
		}
	}
	return pts;
}

} // namespace ecs
} // namespace rigkit
