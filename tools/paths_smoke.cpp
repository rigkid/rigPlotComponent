#include "CPath.h"
#include "CPaths.h"
#include "CToolSettings.h"
#include "MachinePrefs.h"
#include "PathBounds.h"
#include "PathFlatten.h"
#include "ToolStrokeProfile.h"

#include <cmath>
#include <cstdio>

namespace {

bool nearEq(float a, float b, float tol = 1e-3f) {
	return std::abs(a - b) <= tol;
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

	std::printf("paths_smoke samples=%zu off=[%.2f,%.2f] leads=[%.2f,%.2f] overlap=[%.2f,%.2f] "
				"offok=%d grew=%d sameY=%d shrink=%d zok=%d zwarn=%d widthok=%d depthok=%d\n",
				poly.size(), art.minX, art.maxX, leads.minX, leads.maxX, overlapped.minX,
				overlapped.maxX, offMatchesArt ? 1 : 0, grewBothEnds ? 1 : 0, sameY ? 1 : 0,
				overlapShrinks ? 1 : 0, zOk ? 1 : 0, zWarn ? 1 : 0, widthOk ? 1 : 0,
				depthParallel ? 1 : 0);

	const bool ok = poly.size() >= 3 && offMatchesArt && grewBothEnds && sameY &&
					overlapShrinks && zOk && zWarn && widthOk && depthParallel;
	return ok ? 0 : 1;
}
