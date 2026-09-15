#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "CBrush.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Machine tool / feed settings - data only.
 * @details Covers the tool Z heights and feeds, the optional smooth lead
 * in / lead out motion, and the physical brush (`brush`) whose mark width
 * is driven by plunge depth (thinner at the tip, fatter at deeper
 * penetration). `presetName` tracks the last loaded/saved tool preset stem.
 * `color` is the preset's display / preview colour (saved with the preset).
 */
struct CToolSettings {
	std::string presetName;
	glm::vec4 color{0.2f, 0.2f, 0.2f, 1.f};

	float toolDownZ = 0.0f;
	float toolUpZ = 5.0f;
	float drawSpeed = 3000.0f;
	float travelSpeed = 6000.0f;
	bool slowTravels = false; ///< Prefer G1+F over G0 for travels (no rapid).
	bool visibleLayersOnly = true;
	/// Extra height (mm toward Tool Up) at stroke landing. 0 = land at Tool Down.
	float strokeDropMm = 0.f;
	/// XY length (mm) over which @ref strokeDropMm ramps to 0. Then Z holds Tool Down.
	float strokeDropDistanceMm = 0.f;

	/// Z at which the tip just touches the surface (zero penetration).
	float toolContactZ = 0.0f;
	/// Hair in the holder. Width-vs-depth lives here; mounting Z stays above.
	CBrush brush;
	/// Keep every stroke in the same direction so lead-ins sit together
	/// and lead-outs sit together. Merge/sort will not reverse to shorten
	/// hops. S Fill drops its joins so each row can lift and get fed.
	bool backToBack = false;
	/// Warp the emitted tool center ahead of the contact path by lag(z).
	/// Off leaves the machine on the artwork; the mark then trails.
	bool lagCompensation = false;

	/// Replace the square tool-up / travel / tool-down corner with a curved XYZ
	/// approach so the tool is already moving along the stroke when Z lands.
	bool smoothLeads = false;
	float leadInMm = 5.f;  ///< XY lead-in before the true stroke start (mm).
	float leadOutMm = 5.f; ///< XY lead-out past the true stroke end (mm).
	/// Positive: slide both lead curves INTO the stroke by this many mm so the
	/// landing touches down after the start and lift-off starts before the end.
	/// Negative: extend the painted run past both ends by |mm| (capped at half
	/// the stroke per side) so neighbouring strokes overlap in the gap. Zero
	/// leaves the mark bleeding past the endpoints with the full lead overshoot.
	float leadOverlapMm = 0.f;
	/// Ceiling on lead-curve / feed-easing subdivisions. Curve quality itself is
	/// driven by @ref leadTolMm - a straight ramp (curve power 1) collapses to
	/// one move regardless of this ceiling.
	int leadSteps = 32;
	/// How far a lead-curve chord may stray from the true power curve (mm).
	float leadTolMm = 0.05f;
	/// Low hover height (mm above tool-down) where the landing curve begins.
	/// Decoupled from toolUpZ, which only clears obstacles / the paint reservoir.
	float leadHeightMm = 8.f;
	/// Landing curve exponent: 1 = straight ramp, 2 = parabola (tangent "kiss"
	/// with zero vertical velocity at touchdown), > 2 = flatter still.
	float leadInCurvePow = 2.f;
	/// Release curve exponent, same scale as @ref leadInCurvePow. Separate
	/// because a tool that must settle gently often wants to leave briskly.
	float leadOutCurvePow = 2.f;
	/// How hard a hop that turns away shortens the lead overshoot: 0 keeps the
	/// full Lead In / Lead Out wherever the neighbour sits. Any value above 0
	/// collapses a 90° or reverse hop fully; higher values also shrink partial
	/// turns earlier. Keeps the tool from running past a stroke end into a hook.
	float leadHopCompensation = 1.f;
	/// Fillet radius (mm) where a hop turns between vertical and level: the top
	/// of the rise off a stroke and the top of the drop into the next. The
	/// corner lies in the VERTICAL plane through the hop, so it is chorded G1
	/// rather than a G17 arc. Level clearance XY stays G0 unless No Rapid.
	/// Shrinks to whatever the rise and the hop can host. Zero climbs square.
	float travelFilletMm = 0.f;

	/// Emit curved strokes as G2/G3 arcs instead of a run of short chords. The
	/// controller interpolates an arc in firmware and holds feed through it,
	/// where a chord run makes it decelerate into every vertex. Off for
	/// controllers with weak arc support.
	bool arcOutput = false;
	/// How far a fitted arc may stray from the true curve (mm).
	float arcTolMm = 0.05f;

	/// Sine-ramp the programmed feed at stroke and travel ends so F does not jump
	/// straight to cruise (machine acceleration still applies on top).
	bool feedEasing = false;
	float easeInMm = 5.f;		   ///< Distance at move start to ramp F up.
	float easeOutMm = 5.f;		   ///< Distance at move end to ramp F down.
	float easeMinFeedFrac = 0.25f; ///< Floor as a fraction of cruise feed (0.05-1).

	std::vector<sProp> GetProperties() {
		return {{0, "Preset Name", EPT_STRING, &presetName},
				{1, "Color", EPT_COLOR, &color},
				{2, "Tool Down Z", EPT_FLOAT, &toolDownZ},
				{3, "Tool Up Z", EPT_FLOAT, &toolUpZ},
				{4, "Draw Speed", EPT_FLOAT, &drawSpeed},
				{5, "Travel Speed", EPT_FLOAT, &travelSpeed},
				{6, "No Rapid", EPT_BOOL, &slowTravels},
				{7, "Visible Layers Only", EPT_BOOL, &visibleLayersOnly},
				{8, "Contact Z", EPT_FLOAT, &toolContactZ},
				{9, "Tip Width", EPT_FLOAT, &brush.tipWidthMm},
				{10, "Max Width", EPT_FLOAT, &brush.maxWidthMm},
				{11, "Taper Height", EPT_FLOAT, &brush.taperHeightMm},
				{12, "Taper P1 X", EPT_FLOAT, &brush.taperP1.x},
				{13, "Taper P1 Y", EPT_FLOAT, &brush.taperP1.y},
				{14, "Smooth Leads", EPT_BOOL, &smoothLeads},
				{15, "Lead In", EPT_FLOAT, &leadInMm},
				{16, "Lead Out", EPT_FLOAT, &leadOutMm},
				{17, "Lead Overlap", EPT_FLOAT, &leadOverlapMm},
				{18, "Lead Steps", EPT_INT, &leadSteps},
				{19, "Lead Height", EPT_FLOAT, &leadHeightMm},
				{20, "Lead In Curve", EPT_FLOAT, &leadInCurvePow},
				{21, "Feed Easing", EPT_BOOL, &feedEasing},
				{22, "Ease In", EPT_FLOAT, &easeInMm},
				{23, "Ease Out", EPT_FLOAT, &easeOutMm},
				{24, "Ease Min Feed", EPT_FLOAT, &easeMinFeedFrac},
				{25, "Arc Output", EPT_BOOL, &arcOutput},
				{26, "Arc Tolerance", EPT_FLOAT, &arcTolMm},
				{27, "Lead Tolerance", EPT_FLOAT, &leadTolMm},
				{28, "Travel Fillet", EPT_FLOAT, &travelFilletMm},
				{29, "Lead Hop Comp", EPT_FLOAT, &leadHopCompensation},
				{30, "Lead Out Curve", EPT_FLOAT, &leadOutCurvePow},
				{31, "Taper P2 X", EPT_FLOAT, &brush.taperP2.x},
				{32, "Taper P2 Y", EPT_FLOAT, &brush.taperP2.y},
				{33, "Back to back", EPT_BOOL, &backToBack},
				{34, "Drop", EPT_FLOAT, &strokeDropMm},
				{35, "Distance", EPT_FLOAT, &strokeDropDistanceMm},
				{36, "Shape", EPT_ENUM, &brush.shape, kBrushShapeNames, kBrushShapeCount},
				{37, "Ferrule Width", EPT_FLOAT, &brush.ferruleWidthMm},
				{38, "Bristle Length", EPT_FLOAT, &brush.bristleLengthMm},
				{39, "Load Capacity", EPT_FLOAT, &brush.loadCapacityMm},
				{40, "Lag Compensation", EPT_BOOL, &lagCompensation},
				{41, "Lag Tip", EPT_FLOAT, &brush.lagTipMm},
				{42, "Lag Max", EPT_FLOAT, &brush.lagMaxMm},
				{43, "Lag P1 X", EPT_FLOAT, &brush.lagP1.x},
				{44, "Lag P1 Y", EPT_FLOAT, &brush.lagP1.y},
				{45, "Lag P2 X", EPT_FLOAT, &brush.lagP2.x},
				{46, "Lag P2 Y", EPT_FLOAT, &brush.lagP2.y},
				{47, "Gap Max", EPT_FLOAT, &brush.gapMaxMm}};
	}
};

} // namespace ecs
} // namespace rigkit
