#pragma once

#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Machine tool / feed settings — data only.
 * @details Covers the tool Z heights and feeds, the optional smooth lead
 * in / lead out motion, and a tapered brush width profile driven by plunge
 * depth (thinner at the tip, fatter at deeper penetration).
 * `presetName` tracks the last loaded/saved tool preset stem.
 */
struct CToolSettings {
	std::string presetName;

	float toolDownZ = 0.0f;
	float toolUpZ = 5.0f;
	float drawSpeed = 3000.0f;
	float travelSpeed = 6000.0f;
	bool slowTravels = false; ///< Prefer G1+F over G0 for travels (no rapid).
	bool visibleLayersOnly = true;

	/// Z at which the tip just touches the surface (zero penetration).
	float toolContactZ = 0.0f;
	/// Mark width (mm) at zero penetration (tip just touching).
	float toolTipWidthMm = 0.3f;
	/// Mark width (mm) at full taper height (deepest penetration of the profile).
	float toolMaxWidthMm = 2.0f;
	/// Depth (mm below contact, in the plunge direction) over which tip widens to max.
	/// Zero reproduces a constant-width pen (legacy toolWidth / penWidth).
	float toolTaperHeightMm = 4.0f;
	/// Curve exponent on depth fraction: 1 = linear, >1 = slower initial widening,
	/// <1 = faster flare near the tip.
	float toolTaperCurvePow = 1.0f;
	/// Side bulge: 0 = power curve only, >0 bows the sides out (mid can exceed Max Width),
	/// <0 pinches concave. Endpoints stay Tip / Max Width.
	float toolTaperBulge = 0.0f;

	/// Replace the square tool-up / travel / tool-down corner with a curved XYZ
	/// approach so the tool is already moving along the stroke when Z lands.
	bool smoothLeads = false;
	float leadInMm = 5.f;  ///< XY lead-in before the true stroke start (mm).
	float leadOutMm = 5.f; ///< XY lead-out past the true stroke end (mm).
	/// Move both lead curves INTO the stroke by this many mm: the landing curve
	/// touches down this far AFTER the stroke start and the lift-off starts this
	/// far BEFORE the stroke end. The tool keeps marking while the curves hug the
	/// paper, so with 0 the mark bleeds past both ends; overlapping makes the
	/// fade-in / fade-out land ON the intended endpoints. Clamped to the lead
	/// lengths and to half the stroke per side.
	float leadOverlapMm = 0.f;
	/// Ceiling on lead-curve / feed-easing subdivisions. Curve quality itself is
	/// driven by @ref leadTolMm — a straight ramp (curve power 1) collapses to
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
	/// How hard a hop that doubles back shortens the lead overshoot: 0 keeps the
	/// full Lead In / Lead Out wherever the neighbouring stroke sits, 1 shrinks
	/// them toward a quarter of their length when the hop fully reverses. Keeps
	/// the tool from running past a stroke end only to turn round at safe Z.
	float leadHopCompensation = 1.f;
	/// Fillet radius (mm) where a hop turns between vertical and level: the top
	/// of the rise off a stroke and the top of the drop into the next. The
	/// corner lies in the VERTICAL plane through the hop, so it is chorded G1
	/// rather than a G17 arc, and hops carry a feed rate whenever this is set.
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
	float easeInMm = 5.f;          ///< Distance at move start to ramp F up.
	float easeOutMm = 5.f;         ///< Distance at move end to ramp F down.
	float easeMinFeedFrac = 0.25f; ///< Floor as a fraction of cruise feed (0.05–1).

	std::vector<sProp> GetProperties() {
		return {{0, "Preset Name", EPT_STRING, &presetName},
				{1, "Tool Down Z", EPT_FLOAT, &toolDownZ},
				{2, "Tool Up Z", EPT_FLOAT, &toolUpZ},
				{3, "Draw Speed", EPT_FLOAT, &drawSpeed},
				{4, "Travel Speed", EPT_FLOAT, &travelSpeed},
				{5, "No Rapid", EPT_BOOL, &slowTravels},
				{6, "Visible Layers Only", EPT_BOOL, &visibleLayersOnly},
				{7, "Contact Z", EPT_FLOAT, &toolContactZ},
				{8, "Tip Width", EPT_FLOAT, &toolTipWidthMm},
				{9, "Max Width", EPT_FLOAT, &toolMaxWidthMm},
				{10, "Taper Height", EPT_FLOAT, &toolTaperHeightMm},
				{11, "Taper Curve", EPT_FLOAT, &toolTaperCurvePow},
				{12, "Taper Bulge", EPT_FLOAT, &toolTaperBulge},
				{13, "Smooth Leads", EPT_BOOL, &smoothLeads},
				{14, "Lead In", EPT_FLOAT, &leadInMm},
				{15, "Lead Out", EPT_FLOAT, &leadOutMm},
				{16, "Lead Overlap", EPT_FLOAT, &leadOverlapMm},
				{17, "Lead Steps", EPT_INT, &leadSteps},
				{18, "Lead Height", EPT_FLOAT, &leadHeightMm},
				{19, "Lead In Curve", EPT_FLOAT, &leadInCurvePow},
				{20, "Feed Easing", EPT_BOOL, &feedEasing},
				{21, "Ease In", EPT_FLOAT, &easeInMm},
				{22, "Ease Out", EPT_FLOAT, &easeOutMm},
				{23, "Ease Min Feed", EPT_FLOAT, &easeMinFeedFrac},
				{24, "Arc Output", EPT_BOOL, &arcOutput},
				{25, "Arc Tolerance", EPT_FLOAT, &arcTolMm},
				{26, "Lead Tolerance", EPT_FLOAT, &leadTolMm},
				{27, "Travel Fillet", EPT_FLOAT, &travelFilletMm},
				{28, "Lead Hop Comp", EPT_FLOAT, &leadHopCompensation},
				{29, "Lead Out Curve", EPT_FLOAT, &leadOutCurvePow}};
	}
};

} // namespace ecs
} // namespace rigkit
