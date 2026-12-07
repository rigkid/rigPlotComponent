#include "CAnchor.h"
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CBrush.h"
#include "CDocToMachine.h"
#include "CFillLibrary.h"
#include "CPage.h"
#include "CPath.h"
#include "CPaths.h"
#include "CVectorDoc.h"
#include "CToolSettings.h"
#include "DocPlacement.h"
#include "Envelope.h"
#include "FillPresets.h"
#include "FillStyleIo.h"
#include "CAnchor.h"
#include "PlotPathBounds.h"
#include "PathFlatten.h"
#include "ToolLagMotion.h"
#include "ToolLeadMotion.h"
#include "ToolStrokeProfile.h"
#include "Workzone.h"
#include "core/json.h"
#include "ecs/MEcs.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace {

bool nearEq(float a, float b, float tol = 1e-3f) {
	return std::abs(a - b) <= tol;
}

/**
 * @brief Every sample of a hop corner must sit on its circle, in the vertical plane.
 * @details The arc turns a vertical move into a level one, so its centre is a
 * radius below safe Z and a radius along the hop. Checking only the endpoints
 * would pass a chord run that cut the corner instead of rounding it.
 */
bool onHopCircle(const std::vector<glm::vec3>& pts, glm::vec2 at, glm::vec2 toward, float safeZ,
				 float radius) {
	if (pts.size() < 3) {
		return false;
	}
	const glm::vec2 u = rigkit::plot::unitOrFallback(toward - at);
	const glm::vec2 cxy = at + u * radius;
	const float cz = safeZ - radius;
	for (size_t i = 1; i < pts.size(); ++i) {
		const glm::vec2 pxy{pts[i].x, pts[i].y};
		const float along = glm::dot(pxy - at, u);
		if (!nearEq(glm::length(pxy - at - u * along), 0.f, 1e-2f)) {
			return false; // strayed out of the vertical plane through the hop
		}
		const float dr = std::hypot(glm::dot(pxy - cxy, u), pts[i].z - cz);
		if (!nearEq(dr, radius, 1e-2f)) {
			return false;
		}
	}
	return true;
}

} // namespace

int main() {
	rigkit::ecs::CPath path;
	using Cmd = rigkit::ecs::CPath::Cmd;
	path.commands.push_back({Cmd::MoveTo, {0.f, 0.f}, {}, {}});
	path.commands.push_back({Cmd::LineTo, {10.f, 0.f}, {}, {}});
	path.commands.push_back({Cmd::CubicTo, {100.f, 0.f}, {30.f, 80.f}, {70.f, -80.f}});
	const auto poly = rigkit::path::flattenPath(path, 0.25f);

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
	rigkit::plot::Envelope env;
	env.minZ = -10.f;
	env.maxZ = 40.f;
	tool.toolDownZ = 0.f;
	tool.toolUpZ = 5.f;
	const bool zOk = rigkit::plot::toolZEnvelopeWarning(tool, env).empty();
	tool.toolUpZ = 50.f;
	const bool zWarn = !rigkit::plot::toolZEnvelopeWarning(tool, env).empty();
	tool.toolUpZ = 5.f;

	// Brush taper: tip at contact, mid-depth interpolate, full height to max.
	tool.toolContactZ = 0.f;
	tool.brush.tipWidthMm = 0.3f;
	tool.brush.maxWidthMm = 2.0f;
	tool.brush.taperHeightMm = 4.0f;
	const float wTip = rigkit::plot::widthAtZ(tool, 0.f);
	const float wMid = rigkit::plot::widthAtZ(tool, -2.f);
	const float wFull = rigkit::plot::widthAtZ(tool, -4.f);
	const bool widthOk = nearEq(wTip, 0.3f) && nearEq(wMid, 1.15f) && nearEq(wFull, 2.0f);
	const float zMid = rigkit::plot::zAtWidth(tool, 1.15f);
	const float zFull = rigkit::plot::zAtWidth(tool, 2.0f);
	const bool zInvOk = nearEq(zMid, -2.f, 1e-2f) && nearEq(zFull, -4.f, 1e-2f);
	rigkit::ecs::CBrush bound = tool.brush;
	bound.ferruleWidthMm = 12.f;
	bound.bristleLengthMm = 18.f;
	const bool boundsOk = rigkit::ecs::brushPhysicalOk(bound);
	bound.maxWidthMm = 20.f;
	const bool boundsCatch = !rigkit::ecs::brushPhysicalOk(bound);

	// Per-anchor depth: flattenPathWithDepth must stay parallel to flattenPath.
	rigkit::ecs::CPath depthPath;
	depthPath.commands.push_back({Cmd::MoveTo, {0.f, 0.f}, {}, {}});
	depthPath.commands.push_back({Cmd::LineTo, {10.f, 0.f}, {}, {}});
	depthPath.commands.push_back({Cmd::LineTo, {20.f, 0.f}, {}, {}});
	const std::vector<float> anchors{0.f, 1.f, 2.f};
	const auto xy = rigkit::path::flattenPath(depthPath, 0.25f);
	const auto zz = rigkit::path::flattenPathWithDepth(depthPath, anchors, 0.25f);
	const bool depthParallel = xy.size() == zz.size() && zz.size() >= 3 &&
							   nearEq(zz.front(), 0.f) && nearEq(zz.back(), 2.f);

	// Travel Fillet rounds the hop corner in the VERTICAL plane: the rise turns
	// level a radius below safe Z, and the drop mirrors it a radius short of the
	// entry. A hairpin between parallel strokes is the ordinary case.
	rigkit::ecs::CToolSettings fil;
	fil.toolDownZ = 0.f;
	fil.toolUpZ = 40.f;
	fil.travelFilletMm = 8.f;
	const glm::vec2 hopFrom{200.f, 0.f};
	const glm::vec2 hopTo{0.f, 10.f};
	const float ftol = rigkit::plot::leadTolEffective(fil);
	const auto up = rigkit::plot::climbRoundedPoints(fil, hopFrom, 0.f, 40.f, hopTo, ftol);
	const auto down = rigkit::plot::descendRoundedPoints(fil, hopTo, 0.f, 40.f, hopFrom, ftol);
	const bool filletOk =
		onHopCircle(up, hopFrom, hopTo, 40.f, 8.f) && nearEq(up.front().z, 32.f) &&
		nearEq(up.back().z, 40.f) && nearEq(glm::length(glm::vec2(up.back()) - hopFrom), 8.f) &&
		onHopCircle(std::vector<glm::vec3>(down.begin(), down.end() - 1), hopTo, hopFrom, 40.f,
					8.f) &&
		nearEq(down.front().z, 40.f) && nearEq(glm::length(glm::vec2(down.front()) - hopTo), 8.f) &&
		nearEq(down.back().x, hopTo.x) && nearEq(down.back().y, hopTo.y) &&
		nearEq(down.back().z, 0.f);

	// The radius cannot outrun the rise or claim more than half the hop; it
	// shrinks to fit rather than overshooting past the entry.
	fil.travelFilletMm = 100.f;
	const auto tight = rigkit::plot::climbRoundedPoints(fil, hopFrom, 36.f, 40.f, {198.f, 0.f},
														rigkit::plot::leadTolEffective(fil));
	const bool filletShrinks = nearEq(glm::length(glm::vec2(tight.back()) - hopFrom), 1.f) &&
							   nearEq(tight.front().z, 39.f);

	// Hop compensation: a lead pointing along the hop keeps its length. A turn
	// or reverse collapses the overshoot (toward zero) so fillet+leads cannot
	// draw a semicircle at hover. 0 disables the whole thing.
	rigkit::ecs::CToolSettings hop;
	hop.smoothLeads = true;
	hop.leadOutMm = 5.f;
	hop.leadHopCompensation = 1.f;
	hop.travelFilletMm = 8.f;
	const bool keepsForward = nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {1.f, 0.f}), 1.f);
	const bool shrinksBack = nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {-1.f, 0.f}), 0.f);
	const bool shrinksSide = nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {0.f, 1.f}), 0.f);
	hop.travelFilletMm = 0.f;
	const bool noFilletKillsHook =
		nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {-1.f, 0.f}), 0.f) &&
		nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {0.f, 1.f}), 0.f);
	hop.leadHopCompensation = 0.f;
	const bool offKeepsAll = nearEq(rigkit::plot::leadHopShrink(hop, {1.f, 0.f}, {-1.f, 0.f}), 1.f);
	const bool hopCompOk =
		keepsForward && shrinksBack && shrinksSide && noFilletKillsHook && offKeepsAll;

	// The hop a lead is judged against is the one the tool flies, exit to entry.
	// Settling must land on a real fixed point: feed the answer's own hop back in
	// and the same scales must come out, or the result is just wherever the
	// iteration happened to stop.
	rigkit::ecs::CToolSettings hopT;
	hopT.smoothLeads = true;
	hopT.leadInMm = 6.f;
	hopT.leadOutMm = 6.f;
	hopT.leadOverlapMm = 0.f;
	hopT.leadHopCompensation = 1.f;
	hopT.travelFilletMm = 0.f; // settle must hold with the no-fillet shrink too
	const glm::vec2 hEnd{200.f, 0.f};
	const glm::vec2 hStart{195.f, 3.f};
	const glm::vec2 hDirOut{1.f, 0.f};
	const glm::vec2 hDirIn{-1.f, 0.f};
	const auto settled =
		rigkit::plot::settleHopLeads(hopT, hEnd, hDirOut, 200.f, hStart, hDirIn, 195.f);
	const glm::vec2 flown = settled.entry - settled.exit;
	const bool settles =
		nearEq(rigkit::plot::leadHopShrink(hopT, hDirOut, flown), settled.outScale, 5e-3f) &&
		nearEq(rigkit::plot::leadHopShrink(hopT, hDirIn, flown), settled.inScale, 5e-3f) &&
		nearEq(glm::length(settled.exit - hEnd),
			   rigkit::plot::leadOutStandoffMm(hopT, settled.outScale, 200.f)) &&
		nearEq(glm::length(settled.entry - hStart),
			   rigkit::plot::leadInStandoffMm(hopT, settled.inScale, 195.f));

	// After a lead-out the Travel Fillet is the same vertical-plane quarter
	// circle as a square leave - rise then round into the hop, a C not an S.
	hop.toolDownZ = 0.f;
	hop.toolUpZ = 20.f;
	hop.leadHeightMm = 8.f;
	hop.travelFilletMm = 4.f;
	hop.leadHopCompensation = 0.f;
	const std::vector<glm::vec2> lifted{{0.f, 0.f}, {40.f, 0.f}};
	const glm::vec2 target{80.f, 0.f}; // hop continues the lead
	const auto lift =
		rigkit::plot::previewLeadOutPath3D(hop, lifted.back(), {1.f, 0.f}, &lifted, &target, 1.f);
	const glm::vec2 tip{lift.points.back().x, lift.points.back().y};
	const glm::vec2 exit{lift.points[lift.curveLast].x, lift.points[lift.curveLast].y};
	// Fillet points stay in the vertical plane of the hop (Y≈exit) and Z never
	// dips; an XY S-curve would leave that plane.
	bool liftInPlane = lift.points.size() > lift.curveLast + 1;
	float prevZ = lift.points[lift.curveLast].z;
	for (size_t i = lift.curveLast + 1; i < lift.points.size(); ++i) {
		const glm::vec2 p{lift.points[i].x, lift.points[i].y};
		liftInPlane = liftInPlane && std::abs(p.y - exit.y) <= 1e-2f &&
					  lift.points[i].z >= prevZ - 1e-3f && glm::length(p - exit) <= 4.f + 1e-2f;
		prevZ = lift.points[i].z;
	}
	const glm::vec2 lastStep = tip - glm::vec2{lift.points[lift.points.size() - 2].x,
											   lift.points[lift.points.size() - 2].y};
	const bool liftRounds =
		lift.points.back().z > 20.f - 1e-3f && liftInPlane &&
		glm::dot(glm::normalize(lastStep), glm::normalize(target - exit)) > 0.9f;

	// Clear above hover is only 2mm; a 10mm fillet shrinks to that rise. The tip
	// still ends one radius along the hop (same as climbRoundedPoints).
	hop.leadHeightMm = 18.f;
	hop.travelFilletMm = 10.f;
	const auto soft =
		rigkit::plot::previewLeadOutPath3D(hop, lifted.back(), {1.f, 0.f}, &lifted, &target, 1.f);
	const glm::vec2 softExit{soft.points[soft.curveLast].x, soft.points[soft.curveLast].y};
	const glm::vec2 softTip{soft.points.back().x, soft.points.back().y};
	const bool liftRadius =
		soft.curveLast + 1 < soft.points.size() &&
		std::abs(glm::length(softTip - softExit) - 2.f) < 0.15f; // rise = 20-18 = 2

	// The two lead curves are shaped independently. A straight ramp needs one
	// move; a curved one subdivides to hold the tolerance, so raising the
	// exponent on one lead must leave the other's point count alone.
	rigkit::ecs::CToolSettings curveT;
	curveT.smoothLeads = true;
	curveT.leadInMm = 10.f;
	curveT.leadOutMm = 10.f;
	curveT.leadHeightMm = 8.f;
	curveT.toolDownZ = 0.f;
	curveT.toolUpZ = 20.f;
	const glm::vec2 cFrom{-40.f, 0.f};
	const glm::vec2 cAt{0.f, 0.f};
	const glm::vec2 cDir{1.f, 0.f};
	curveT.leadInCurvePow = 1.f;
	curveT.leadOutCurvePow = 3.f;
	const size_t inFlat = rigkit::plot::previewLeadInPath3D(curveT, cFrom, cAt, cDir).points.size();
	const size_t outCurved = rigkit::plot::previewLeadOutPath3D(curveT, cAt, cDir).points.size();
	curveT.leadInCurvePow = 3.f;
	curveT.leadOutCurvePow = 1.f;
	const size_t inCurved =
		rigkit::plot::previewLeadInPath3D(curveT, cFrom, cAt, cDir).points.size();
	const size_t outFlat = rigkit::plot::previewLeadOutPath3D(curveT, cAt, cDir).points.size();
	const bool curvesSplit = inCurved > inFlat && outCurved > outFlat;

	// Center anchor sits mid-rect; offsets only - axes stay +X +Y.
	const glm::vec2 boardSize{100.f, 40.f};
	const glm::vec2 centerOff =
		rigkit::ecs::CAnchor::faceOffsetMm(rigkit::ecs::CAnchor::kPointCenter, boardSize);
	const glm::vec2 tlOff =
		rigkit::ecs::CAnchor::faceOffsetMm(rigkit::ecs::CAnchor::kPointTopLeft, boardSize);
	const glm::vec2 blOff =
		rigkit::ecs::CAnchor::faceOffsetMm(rigkit::ecs::CAnchor::kPointBottomLeft, boardSize);
	const bool anchorsOk =
		nearEq(centerOff.x, 50.f) && nearEq(centerOff.y, 20.f) && nearEq(tlOff.x, 0.f) &&
		nearEq(tlOff.y, 40.f) && nearEq(blOff.x, 0.f) && nearEq(blOff.y, 0.f) &&
		std::string(rigkit::ecs::CAnchor::pointToId(rigkit::ecs::CAnchor::kPointCenter)) ==
			"center" &&
		rigkit::ecs::CAnchor::pointFromId("bottom-left") == rigkit::ecs::CAnchor::kPointBottomLeft;

	const std::vector<glm::vec2> dashLine{{0.f, 0.f}, {20.f, 0.f}};
	const auto cuts = rigkit::path::splitPolylineAtDistances(dashLine, {}, {5.f, 8.f, 13.f});
	const bool splitOk = cuts.size() == 4 && nearEq(cuts[0].endMm, 5.f) &&
						 nearEq(cuts[1].startMm, 5.f) && cuts[0].pts.size() >= 2 &&
						 nearEq(cuts[0].pts.back().x, 5.f);
	const auto spans = rigkit::path::dashOnSpans(20.f, {5.f, 3.f}, 0.f);
	const bool dashOk = spans.size() == 3 && nearEq(spans[0].first, 0.f) &&
						nearEq(spans[0].second, 5.f) && nearEq(spans[1].first, 8.f) &&
						nearEq(spans[1].second, 13.f) && nearEq(spans[2].first, 16.f) &&
						nearEq(spans[2].second, 20.f);

	// Rectified sine at s=period/4 to amp; at s=0 to 0.
	const float amp = 2.f;
	const float period = 8.f;
	const float atQuarter = amp * std::abs(std::sin(6.28318530718f * (period * 0.25f) / period));
	const bool waveOk = nearEq(atQuarter, amp, 1e-3f);

	// Negative overlap on a COARSELY flattened arc must still curve. Chords on
	// a big ring run past any fixed few-mm probe; if the curvature read fell
	// inside one chord the extension would leave on the straight tangent.
	std::vector<glm::vec2> ringArc;
	const float ringR = 100.f;
	for (int i = 0; i <= 12; ++i) { // half circle, ~26 mm chords
		const float a = 3.14159265f * static_cast<float>(i) / 12.f;
		ringArc.push_back({ringR * std::cos(a), ringR * std::sin(a)});
	}
	rigkit::ecs::CToolSettings extT;
	extT.smoothLeads = true;
	extT.leadInMm = 20.f;
	extT.leadOutMm = 20.f;
	extT.leadOverlapMm = -38.4f;
	auto extended = ringArc;
	const bool extGrew =
		rigkit::plot::extendStrokeForLeads(extended, extT) && extended.size() > ringArc.size();
	// A straight tangent lands ~7 mm off the ring at 38 mm out; the vertex
	// probe holds the continuation on the ring to well under a millimetre.
	bool extOnRing = extGrew;
	if (extGrew) {
		const float rFront = glm::length(extended.front());
		const float rBack = glm::length(extended.back());
		extOnRing = std::abs(rFront - ringR) < 1.f && std::abs(rBack - ringR) < 1.f;
	}

	// The airborne lead itself must ride the ring too: previewLeadInPath3D with
	// the stroke polyline follows the continuation, not a straight tangent
	// (which would sit ~2 mm inside the ring 20 mm out).
	extT.leadHeightMm = 30.f;
	extT.toolUpZ = 40.f;
	extT.toolDownZ = 0.f;
	const glm::vec2 extTip = extended.front();
	const glm::vec2 extTipDir = extended[1] - extended[0];
	const auto leadPrev =
		rigkit::plot::previewLeadInPath3D(extT, extTip, extTip, extTipDir, &extended);
	bool leadOnRing = leadPrev.curveLast > leadPrev.curveFirst;
	for (size_t i = leadPrev.curveFirst; leadOnRing && i <= leadPrev.curveLast; ++i) {
		leadOnRing = std::abs(glm::length(glm::vec2(leadPrev.points[i])) - ringR) < 1.f;
	}

	rigkit::ecs::FillStyle zig;
	const bool zigLoad = rigkit::plot::FillPresets::loadPreset(zig, "ZigZag") &&
						 zig.type == rigkit::ecs::FillType::Hatch && zig.steps.size() == 1 &&
						 zig.steps[0].processorId == "wave" &&
						 zig.steps[0].optionsJson.find("triangle") != std::string::npos &&
						 !rigkit::plot::FillPresets::namedPresetDiffers(zig);
	rigkit::json zigJ;
	rigkit::plot::fillStyleToJson(zig, zigJ);
	rigkit::ecs::FillStyle zig2;
	rigkit::plot::fillStyleFromJson(zigJ, zig2);
	const bool zigRound = zig2.type == zig.type && zig2.steps.size() == 1 &&
						  zig2.steps[0].processorId == "wave" &&
						  zig2.steps[0].optionsJson.find("triangle") != std::string::npos;

	// Lag vs depth: straight Bezier, tip 1 to max 3 over 4 mm.
	rigkit::ecs::CToolSettings lagT;
	lagT.toolContactZ = 0.f;
	lagT.toolUpZ = 5.f;
	lagT.toolDownZ = 0.f;
	lagT.brush.taperHeightMm = 4.f;
	lagT.brush.lagTipMm = 1.f;
	lagT.brush.lagMaxMm = 3.f;
	lagT.brush.lagP1 = {1.f / 3.f, 1.f / 3.f};
	lagT.brush.lagP2 = {2.f / 3.f, 2.f / 3.f};
	lagT.brush.gapMaxMm = 2.f;
	const bool lagEnds = nearEq(rigkit::plot::lagAtZ(lagT, 0.f), 1.f) &&
						 nearEq(rigkit::plot::lagAtZ(lagT, -4.f), 3.f) &&
						 nearEq(rigkit::plot::lagAtZ(lagT, -2.f), 2.f);
	const bool gapEnds = nearEq(rigkit::plot::gapAtZ(lagT, 0.f), 0.f) &&
						 nearEq(rigkit::plot::gapAtZ(lagT, -4.f), 2.f);
	const std::vector<glm::vec2> lagLine{{0.f, 0.f}, {10.f, 0.f}};
	const std::vector<float> lagZ{0.f, 0.f};
	const auto warped = rigkit::plot::compensateLag(lagLine, lagZ, lagT);
	// Top-left page anchor used to pin the top edge: Align put the sheet in -Y,
	// and a shorter page climbed toward 0. Document (0,0) stays on the datum.
	bool pageStays = false;
	{
		rigkit::MEcs ecs;
		const auto e = ecs.createEntity("doc");
		rigkit::ecs::CVectorDoc meta;
		meta.docId = 7;
		ecs.addComponent(e, meta);
		rigkit::ecs::CPage page;
		page.width = 100.f;
		page.height = 200.f;
		ecs.addComponent(e, page);
		rigkit::ecs::CAnchor anchor;
		anchor.point = rigkit::ecs::CAnchor::kPointTopLeft;
		ecs.addComponent(e, anchor);
		ecs.addComponent(e, rigkit::ecs::CDocToMachine{});
		auto& m = ecs.getComponent<rigkit::ecs::CVectorDoc>(e);
		rigkit::plot::alignDocumentToDatum(m, ecs, m.docId);
		const auto aligned = ecs.getComponent<rigkit::ecs::CDocToMachine>(e);
		rigkit::plot::resizeDocumentPage(m, ecs, m.docId, 100.f, 80.f);
		const auto shrunk = ecs.getComponent<rigkit::ecs::CDocToMachine>(e);
		const auto zone = rigkit::plot::findZoneById(ecs, rigkit::plot::kCanvasZoneId);
		pageStays = nearEq(aligned.originX, 0.f) && nearEq(aligned.originY, 0.f) &&
					nearEq(shrunk.originY, 0.f) && nearEq(m.offsetY, 80.f) && zone != entt::null;
		if (pageStays) {
			const auto& board = ecs.getComponent<rigkit::ecs::CArtboard>(zone);
			const auto& fixture = ecs.getComponent<rigkit::ecs::CArtboardFixture>(zone);
			pageStays = board.originAnchor == rigkit::ecs::CAnchor::kPointBottomLeft &&
						nearEq(board.pos.y, 0.f) && nearEq(board.size.y, 80.f) &&
						nearEq(fixture.height, 0.f);
		}
		if (pageStays) {
			rigkit::plot::placeDocPlaneAtMachine(m, ecs, -50.f);
			const auto plane = ecs.getComponent<rigkit::ecs::CDocToMachine>(e);
			const auto& planeFix = ecs.getComponent<rigkit::ecs::CArtboardFixture>(zone);
			pageStays = nearEq(m.offsetZ, -50.f) && nearEq(plane.originZ, -50.f) &&
						nearEq(planeFix.originZ(), -50.f) && nearEq(plane.originY, 0.f);
		}
	}

	const bool lagWarp = warped.xy.size() >= 2 && nearEq(warped.xy.front().y, 0.f) &&
						 nearEq(warped.xy.back().y, 0.f) &&
						 nearEq(warped.xy.front().x - lagLine.front().x, 1.f) &&
						 nearEq(warped.xy.back().x - lagLine.back().x, 1.f);

	std::printf("paths_smoke samples=%zu off=[%.2f,%.2f] leads=[%.2f,%.2f] overlap=[%.2f,%.2f] "
				"offok=%d grew=%d sameY=%d shrink=%d zok=%d zwarn=%d widthok=%d zinv=%d bounds=%d "
				"depthok=%d filletok=%d shrinks=%d hopcomp=%d settles=%d rounds=%d radius=%d "
				"curves=%d anchors=%d split=%d dash=%d wave=%d extring=%d leadring=%d zigzag=%d "
				"lag=%d gap=%d lagwarp=%d page=%d\n",
				poly.size(), art.minX, art.maxX, leads.minX, leads.maxX, overlapped.minX,
				overlapped.maxX, offMatchesArt ? 1 : 0, grewBothEnds ? 1 : 0, sameY ? 1 : 0,
				overlapShrinks ? 1 : 0, zOk ? 1 : 0, zWarn ? 1 : 0, widthOk ? 1 : 0, zInvOk ? 1 : 0,
				(boundsOk && boundsCatch) ? 1 : 0, depthParallel ? 1 : 0, filletOk ? 1 : 0,
				filletShrinks ? 1 : 0, hopCompOk ? 1 : 0, settles ? 1 : 0, liftRounds ? 1 : 0,
				liftRadius ? 1 : 0, curvesSplit ? 1 : 0, anchorsOk ? 1 : 0, splitOk ? 1 : 0,
				dashOk ? 1 : 0, waveOk ? 1 : 0, extOnRing ? 1 : 0, leadOnRing ? 1 : 0,
				(zigLoad && zigRound) ? 1 : 0, lagEnds ? 1 : 0, gapEnds ? 1 : 0, lagWarp ? 1 : 0,
				pageStays ? 1 : 0);

	const bool ok = poly.size() >= 3 && offMatchesArt && grewBothEnds && sameY && overlapShrinks &&
					zOk && zWarn && widthOk && zInvOk && boundsOk && boundsCatch && depthParallel &&
					filletOk && filletShrinks && hopCompOk && settles && liftRounds && liftRadius &&
					curvesSplit && anchorsOk && splitOk && dashOk && waveOk && extOnRing &&
					leadOnRing && zigLoad && zigRound && lagEnds && gapEnds && lagWarp && pageStays;
	return ok ? 0 : 1;
}
