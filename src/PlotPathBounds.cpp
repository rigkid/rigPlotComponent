#include "PlotPathBounds.h"

#include "PathFlatten.h"
#include "ToolLeadMotion.h"

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <limits>
#include <sstream>

namespace rigkit {
namespace plot {
namespace {

/** @brief Running min/max that yields a path::PathBounds once anything was added. */
struct BoundsAccum {
	float minX = std::numeric_limits<float>::max();
	float minY = std::numeric_limits<float>::max();
	float maxX = -std::numeric_limits<float>::max();
	float maxY = -std::numeric_limits<float>::max();
	bool any = false;

	void include(const glm::vec2& p) {
		minX = std::min(minX, p.x);
		minY = std::min(minY, p.y);
		maxX = std::max(maxX, p.x);
		maxY = std::max(maxY, p.y);
		any = true;
	}

	path::PathBounds result() const {
		path::PathBounds b;
		if (!any) {
			return b;
		}
		b.minX = minX;
		b.minY = minY;
		b.maxX = maxX;
		b.maxY = maxY;
		b.empty = false;
		return b;
	}
};

} // namespace

path::PathBounds boundsOfPaths(const ecs::CPaths& paths, float flattenTolMm) {
	path::PathBounds b;
	float minX = std::numeric_limits<float>::max();
	float minY = std::numeric_limits<float>::max();
	float maxX = -std::numeric_limits<float>::max();
	float maxY = -std::numeric_limits<float>::max();
	bool any = false;
	for (const auto& p : paths.paths) {
		const path::PathBounds pb = path::boundsOfPath(p, flattenTolMm);
		if (pb.empty) {
			continue;
		}
		minX = std::min(minX, pb.minX);
		minY = std::min(minY, pb.minY);
		maxX = std::max(maxX, pb.maxX);
		maxY = std::max(maxY, pb.maxY);
		any = true;
	}
	if (!any) {
		return b;
	}
	b.minX = minX;
	b.minY = minY;
	b.maxX = maxX;
	b.maxY = maxY;
	b.empty = false;
	return b;
}

path::PathBounds boundsWithLeads(const ecs::CPaths& paths, const ecs::CToolSettings& tool,
								 float flattenTolMm) {
	const bool leads = leadInEnabled(tool) || leadOutEnabled(tool);
	BoundsAccum acc;

	for (size_t i = 0; i < paths.paths.size(); ++i) {
		auto poly = path::flattenPath(paths.paths[i], flattenTolMm);
		if (!paths.isTravel(i)) {
			extendStrokeForLeads(poly, tool);
		}
		for (const auto& p : poly) {
			acc.include(p);
		}
		if (!leads || paths.isTravel(i) || poly.size() < 2) {
			continue;
		}

		const float strokeLen = polylineLength(poly);
		const float outsideIn = leadInOutsideMm(tool, strokeLen);
		const float outsideOut = leadOutOutsideMm(tool, strokeLen);
		if (outsideIn > 1e-4f) {
			acc.include(poly.front() - polylineTangentAtStart(poly) * outsideIn);
		}
		if (outsideOut > 1e-4f) {
			acc.include(poly.back() + polylineTangentAtEnd(poly) * outsideOut);
		}
	}
	return acc.result();
}

std::string docEnvelopeWarning(const path::PathBounds& b, const glm::vec2& sizeMM) {
	if (b.empty) {
		return {};
	}
	const float w = std::max(1.f, sizeMM.x);
	const float h = std::max(1.f, sizeMM.y);
	const float pad = 0.05f;
	if (b.minX >= -pad && b.minY >= -pad && b.maxX <= w + pad && b.maxY <= h + pad) {
		return {};
	}
	std::ostringstream ss;
	ss << "Paths outside paper " << w << "x" << h << " mm (bounds " << b.minX << "," << b.minY
	   << " .. " << b.maxX << "," << b.maxY << ")";
	return ss.str();
}

std::string machineEnvelopeWarning(const path::PathBounds& docBounds, const Envelope& env,
								   glm::vec2 origin) {
	if (docBounds.empty) {
		return {};
	}
	const glm::vec2 c00{origin.x + docBounds.minX, origin.y + docBounds.minY};
	const glm::vec2 c10{origin.x + docBounds.maxX, origin.y + docBounds.minY};
	const glm::vec2 c01{origin.x + docBounds.minX, origin.y + docBounds.maxY};
	const glm::vec2 c11{origin.x + docBounds.maxX, origin.y + docBounds.maxY};
	const float mx0 = std::min({c00.x, c10.x, c01.x, c11.x});
	const float my0 = std::min({c00.y, c10.y, c01.y, c11.y});
	const float mx1 = std::max({c00.x, c10.x, c01.x, c11.x});
	const float my1 = std::max({c00.y, c10.y, c01.y, c11.y});
	const float pad = 0.05f;
	if (mx0 >= env.minX - pad && my0 >= env.minY - pad && mx1 <= env.maxX + pad &&
		my1 <= env.maxY + pad) {
		return {};
	}
	std::ostringstream ss;
	ss << "Paths outside machine envelope " << env.minX << "," << env.minY << " .. " << env.maxX
	   << "," << env.maxY << " mm (machine bounds " << mx0 << "," << my0 << " .. " << mx1 << ","
	   << my1 << ")";
	return ss.str();
}

std::string toolZEnvelopeWarning(const ecs::CToolSettings& tool, const Envelope& env,
								 float originZ) {
	const float zLo = std::min(tool.toolDownZ, tool.toolUpZ) + originZ;
	const float zHi = std::max(tool.toolDownZ, tool.toolUpZ) + originZ;
	const float pad = 0.05f;
	if (zLo >= env.minZ - pad && zHi <= env.maxZ + pad) {
		return {};
	}
	std::ostringstream ss;
	ss << "Tool Z outside machine envelope " << env.minZ << " .. " << env.maxZ << " mm (tool span "
	   << zLo << " .. " << zHi << " - Tool Down " << tool.toolDownZ << ", Tool Up " << tool.toolUpZ;
	if (originZ != 0.f) {
		ss << " + artboard Z " << originZ;
	}
	ss << ")";
	return ss.str();
}

} // namespace plot
} // namespace rigkit
