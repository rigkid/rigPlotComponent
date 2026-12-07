#include "PlotPathFlatten.h"

namespace rigkit {
namespace plot {
namespace {

float polylineLength(const std::vector<glm::vec2>& pts) {
	float sum = 0.f;
	for (size_t i = 1; i < pts.size(); ++i) {
		sum += glm::length(pts[i] - pts[i - 1]);
	}
	return sum;
}

} // namespace

std::vector<std::vector<glm::vec2>> flattenPaths(const ecs::CPaths& paths, float tolMm) {
	std::vector<std::vector<glm::vec2>> out;
	out.reserve(paths.paths.size());
	for (const auto& p : paths.paths) {
		out.push_back(path::flattenPath(p, tolMm));
	}
	return out;
}

PathTravelStats measurePaths(const ecs::CPaths& paths, float flattenTolMm) {
	PathTravelStats s;
	s.pathCount = static_cast<int>(paths.paths.size());
	glm::vec2 prevTip{0.f, 0.f};
	bool haveTip = false;
	for (size_t i = 0; i < paths.paths.size(); ++i) {
		const auto poly = path::flattenPath(paths.paths[i], flattenTolMm);
		if (poly.empty()) {
			continue;
		}
		if (haveTip) {
			s.travelMm += glm::length(poly.front() - prevTip);
		}
		const float len = polylineLength(poly);
		if (paths.isTravel(i)) {
			s.travelMm += len;
		} else {
			s.drawMm += len;
			++s.drawPathCount;
		}
		prevTip = poly.back();
		haveTip = true;
	}
	return s;
}

} // namespace plot
} // namespace rigkit
