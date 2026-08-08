#include "CPath.h"
#include "CPaths.h"
#include "CToolSettings.h"
#include "MachinePrefs.h"
#include "PathBounds.h"
#include "PathFlatten.h"
#include "ToolLeadMotion.h"
#include "ToolStrokeProfile.h"

#include <cmath>
#include <cstdio>

namespace {

bool nearEq(float a, float b, float tol = 1e-3f) {
	return std::abs(a - b) <= tol;
}

/**
 * @brief A hop fillet must be a real circular arc, not just a pair of points.
 * @details Both tangent points sit at @ref TravelFillet::radius from the centre,
 * the handedness follows the turn, and the sweep takes the short way round. A
 * mirrored centre still produces plausible endpoints, so checking only that a
 * fillet came back lets a near-full-circle loop through — and the controller
 * rejects the G2/G3 for a start/end radius mismatch.
 */
bool filletIsArc(glm::vec2 corner, glm::vec2 tin, glm::vec2 tout, float radius) {
	const auto f = rigkit::plot::fitTravelFillet(corner, tin, tout, radius, 1e9f, 1e9f);
	if (!f.ok) {
		return false;
	}
	if (!nearEq(glm::length(f.arcStart - f.center), f.radius, 1e-2f) ||
		!nearEq(glm::length(f.arcEnd - f.center), f.radius, 1e-2f)) {
		return false;
	}
	const float cross = tin.x * tout.y - tin.y * tout.x;
	if (f.clockwise != (cross < 0.f)) {
		return false;
	}
	constexpr float kPi = 3.14159265358979323846f;
	const glm::vec2 r0 = f.arcStart - f.center;
	const glm::vec2 r1 = f.arcEnd - f.center;
	float delta = std::atan2(r1.y, r1.x) - std::atan2(r0.y, r0.x);
	if (f.clockwise) {
		if (delta > 0.f) {
			delta -= 2.f * kPi;
		}
	} else if (delta < 0.f) {
		delta += 2.f * kPi;
	}
	// The arc turns by exactly as much as the travel direction does.
	const float turn = std::acos(std::clamp(glm::dot(tin, tout), -1.f, 1.f));
	return nearEq(std::abs(delta), turn, 1e-2f);
}

} // namespace

int main() {
	rigkit::ecs::CPath path;
	using Cmd = rigkit::ecs::CPath::Cmd;
	path.commands.push_back({Cmd::MoveTo, {0.f, 0.f}, {}, {}});
	path.commands.push_back({Cmd::LineTo, {10.f, 0.f}, {}, {}});
	path.commands.push_back({Cmd::CubicTo, {100.f, 0.f}, {30.f, 80.f}, {70.f, -80.f}});
	const auto poly = rigkit::plot::flattenPath(path, 0.25f);

	// Lead overshoot must widen the job footprint, or the envelope check will
	// clear a job that drives the head past a machine limit.
	rigkit::ecs::CPaths bag;
	rigkit::ecs::CPath line;
	line.commands.push_back({Cmd::MoveTo, {10.f, 5.f}, {}, {}});
	line.commands.push_back({Cmd::LineTo, {40.f, 5.f}, {}, {}});
	bag.paths.push_back(std::move(line));

	rigkit::ecs::CToolSettings tool;
	const auto art = rigkit::plot::boundsWithLeads(bag, tool);
	const bool offMatchesArt = nearEq(art.minX, 10.f) && nearEq(art.maxX, 40.f);

	tool.smoothLeads = true;
	tool.leadInMm = 4.f;
	tool.leadOutMm = 6.f;
	const auto leads = rigkit::plot::boundsWithLeads(bag, tool);
	const bool grewBothEnds = nearEq(leads.minX, 6.f) && nearEq(leads.maxX, 46.f);
	const bool sameY = nearEq(leads.minY, 5.f) && nearEq(leads.maxY, 5.f);

	// Overlap pulls the curves back onto the stroke, shrinking the footprint.
	tool.leadOverlapMm = 3.f;
	const auto overlapped = rigkit::plot::boundsWithLeads(bag, tool);
	const bool overlapShrinks = nearEq(overlapped.minX, 9.f) && nearEq(overlapped.maxX, 43.f);

	// Z envelope: clear when tool span fits, warn when Tool Up exceeds Max Z.
	rigkit::plot::MachinePrefs prefs;
	prefs.envelope.minZ = -10.f;
	prefs.envelope.maxZ = 40.f;
	tool.toolDownZ = 0.f;
	tool.toolUpZ = 5.f;
	const bool zOk = rigkit::plot::toolZEnvelopeWarning(tool, prefs).empty();
	tool.toolUpZ = 50.f;
	const bool zWarn = !rigkit::plot::toolZEnvelopeWarning(tool, prefs).empty();
	tool.toolUpZ = 5.f;

	// Brush taper: tip at contact, mid-depth interpolate, full height → max.
	tool.toolContactZ = 0.f;
	tool.toolTipWidthMm = 0.3f;
	tool.toolMaxWidthMm = 2.0f;
	tool.toolTaperHeightMm = 4.0f;
	tool.toolTaperCurvePow = 1.0f;
	const float wTip = rigkit::plot::widthAtZ(tool, 0.f);
	const float wMid = rigkit::plot::widthAtZ(tool, -2.f);
	const float wFull = rigkit::plot::widthAtZ(tool, -4.f);
	const bool widthOk =
		nearEq(wTip, 0.3f) && nearEq(wMid, 1.15f) && nearEq(wFull, 2.0f);

	// Per-anchor depth: flattenPathWithDepth must stay parallel to flattenPath.
	rigkit::ecs::CPath depthPath;
	depthPath.commands.push_back({Cmd::MoveTo, {0.f, 0.f}, {}, {}});
	depthPath.commands.push_back({Cmd::LineTo, {10.f, 0.f}, {}, {}});
	depthPath.commands.push_back({Cmd::LineTo, {20.f, 0.f}, {}, {}});
	const std::vector<float> anchors{0.f, 1.f, 2.f};
	const auto xy = rigkit::plot::flattenPath(depthPath, 0.25f);
	const auto zz = rigkit::plot::flattenPathWithDepth(depthPath, anchors, 0.25f);
	const bool depthParallel = xy.size() == zz.size() && zz.size() >= 3 && nearEq(zz.front(), 0.f) &&
							   nearEq(zz.back(), 2.f);

	// Hop fillets, both handednesses and a shallow turn.
	const bool filletOk = filletIsArc({0.f, 0.f}, {1.f, 0.f}, {0.f, 1.f}, 3.f) &&
						  filletIsArc({0.f, 0.f}, {1.f, 0.f}, {0.f, -1.f}, 3.f) &&
						  filletIsArc({0.f, 0.f}, {0.f, 1.f}, {-1.f, 0.f}, 3.f) &&
						  filletIsArc({12.f, -4.f}, {0.866f, 0.5f}, {0.866f, -0.5f}, 2.f);

	// A hop that almost doubles back needs many times the radius in run. Rather
	// than shrink to a speck it must decline, leaving the lead-out whole.
	const bool filletDeclines =
		!rigkit::plot::fitTravelFillet({0.f, 0.f}, {1.f, 0.f}, {-0.98f, 0.196f}, 4.f, 5.f, 20.f).ok;

	// Hop compensation: a lead pointing along the hop keeps its length, one that
	// doubles back shrinks to the floor, and 0 disables the whole thing.
	rigkit::ecs::CToolSettings hop;
	hop.smoothLeads = true;
	hop.leadOutMm = 5.f;
	hop.leadHopCompensation = 1.f;
	const bool keepsForward = nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {1.f, 0.f}), 1.f);
	const bool shrinksBack = nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {-1.f, 0.f}),
									rigkit::plot::kLeadHopFloor);
	hop.leadHopCompensation = 0.f;
	const bool offKeepsAll = nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {-1.f, 0.f}), 1.f);
	const bool hopCompOk = keepsForward && shrinksBack && offKeepsAll;

	// The lift must reach safe Z already heading at the next entry, not straight
	// up over the tip of the overshoot.
	hop.toolDownZ = 0.f;
	hop.toolUpZ = 20.f;
	hop.leadHeightMm = 8.f;
	const std::vector<glm::vec2> lifted{{0.f, 0.f}, {40.f, 0.f}};
	const glm::vec2 target{0.f, 10.f};
	const auto lift =
		rigkit::plot::previewLeadOutPath3D(hop, lifted.back(), {1.f, 0.f}, &lifted, &target, 1.f);
	const glm::vec2 tip{lift.points.back().x, lift.points.back().y};
	const bool liftSlants = glm::length(tip - target) < glm::length(lifted.back() - target);

	std::printf("paths_smoke samples=%zu off=[%.2f,%.2f] leads=[%.2f,%.2f] overlap=[%.2f,%.2f] "
				"offok=%d grew=%d sameY=%d shrink=%d zok=%d zwarn=%d widthok=%d depthok=%d "
				"filletok=%d declines=%d hopcomp=%d slants=%d\n",
				poly.size(), art.minX, art.maxX, leads.minX, leads.maxX, overlapped.minX,
				overlapped.maxX, offMatchesArt ? 1 : 0, grewBothEnds ? 1 : 0, sameY ? 1 : 0,
				overlapShrinks ? 1 : 0, zOk ? 1 : 0, zWarn ? 1 : 0, widthOk ? 1 : 0,
				depthParallel ? 1 : 0, filletOk ? 1 : 0, filletDeclines ? 1 : 0, hopCompOk ? 1 : 0,
				liftSlants ? 1 : 0);

	const bool ok = poly.size() >= 3 && offMatchesArt && grewBothEnds && sameY && overlapShrinks &&
					zOk && zWarn && widthOk && depthParallel && filletOk && filletDeclines &&
					hopCompOk && liftSlants;
	return ok ? 0 : 1;
}
