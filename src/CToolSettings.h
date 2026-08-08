#pragma once

#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Machine tool / feed settings — data only.
 * @details Covers the tool Z heights and feeds, the optional smooth lead
 * in / lead out motion, and a tapered brush width profile driven by plunge
 * depth (thinner at the tip, fatter at deeper penetration).
 */
struct CToolSettings {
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
	/// Curve exponent: 1 = straight ramp, 2 = parabola (tangent "kiss" landing
	/// with zero vertical velocity at touchdown), > 2 = flatter still.
	float leadCurvePow = 2.f;
	/// How hard a hop that doubles back shortens the lead overshoot: 0 keeps the
	/// full Lead In / Lead Out wherever the neighbouring stroke sits, 1 shrinks
	/// them toward a quarter of their length when the hop fully reverses. Keeps
	/// the tool from running past a stroke end only to turn round at safe Z.
	float leadHopCompensation = 1.f;
	/// Fillet radius (mm) on hop corners at safe Z between strokes. Zero keeps
	/// sharp corners. Needs feed-controlled travels (No Rapid) so G2/G3 carry F.
	/// With Smooth Leads this rounds the lead-out → next-entry corner; without
	/// leads it adds a short outbound spur past each stroke end then fillets.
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
		return {{0, "Tool Down Z", EPT_FLOAT, &toolDownZ},
				{1, "Tool Up Z", EPT_FLOAT, &toolUpZ},
				{2, "Draw Speed", EPT_FLOAT, &drawSpeed},
				{3, "Travel Speed", EPT_FLOAT, &travelSpeed},
				{4, "No Rapid", EPT_BOOL, &slowTravels},
				{5, "Visible Layers Only", EPT_BOOL, &visibleLayersOnly},
				{6, "Contact Z", EPT_FLOAT, &toolContactZ},
				{7, "Tip Width", EPT_FLOAT, &toolTipWidthMm},
				{8, "Max Width", EPT_FLOAT, &toolMaxWidthMm},
				{9, "Taper Height", EPT_FLOAT, &toolTaperHeightMm},
				{10, "Taper Curve", EPT_FLOAT, &toolTaperCurvePow},
				{11, "Taper Bulge", EPT_FLOAT, &toolTaperBulge},
				{12, "Smooth Leads", EPT_BOOL, &smoothLeads},
				{13, "Lead In", EPT_FLOAT, &leadInMm},
				{14, "Lead Out", EPT_FLOAT, &leadOutMm},
				{15, "Lead Overlap", EPT_FLOAT, &leadOverlapMm},
				{16, "Lead Steps", EPT_INT, &leadSteps},
				{17, "Lead Height", EPT_FLOAT, &leadHeightMm},
				{18, "Lead Curve", EPT_FLOAT, &leadCurvePow},
				{19, "Feed Easing", EPT_BOOL, &feedEasing},
				{20, "Ease In", EPT_FLOAT, &easeInMm},
				{21, "Ease Out", EPT_FLOAT, &easeOutMm},
				{22, "Ease Min Feed", EPT_FLOAT, &easeMinFeedFrac},
				{23, "Arc Output", EPT_BOOL, &arcOutput},
				{24, "Arc Tolerance", EPT_FLOAT, &arcTolMm},
				{25, "Lead Tolerance", EPT_FLOAT, &leadTolMm},
				{26, "Travel Fillet", EPT_FLOAT, &travelFilletMm},
				{27, "Lead Hop Comp", EPT_FLOAT, &leadHopCompensation}};
	}
};

} // namespace ecs
} // namespace rigkit
