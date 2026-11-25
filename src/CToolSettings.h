#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "CBrush.h"
#include "CKnife.h"
#include "CStamp.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Which tip profile the tool holds. Brush / Stamp / Knife stay on the tool together. */
enum class ToolProfileKind : int { Brush = 0, Stamp = 1, Knife = 2 };

inline constexpr const char* kToolProfileKindNames[] = {"Brush", "Stamp", "Knife"};
inline constexpr const char* kToolProfileKindIds[] = {"brush", "stamp", "knife"};
inline constexpr int kToolProfileKindCount = 3;

inline const char* toolProfileKindId(int kind) {
	if (kind < 0 || kind >= kToolProfileKindCount) {
		return kToolProfileKindIds[0];
	}
	return kToolProfileKindIds[kind];
}

inline int toolProfileKindFromId(const std::string& id) {
	for (int i = 0; i < kToolProfileKindCount; ++i) {
		if (id == kToolProfileKindIds[i]) {
			return i;
		}
	}
	return static_cast<int>(ToolProfileKind::Brush);
}

/** @brief How A-axis plunger speed follows the head while the stroke is down. */
enum class ExtrudeMode : int { Even = 0, Steady = 1 };

inline constexpr const char* kExtrudeModeNames[] = {"Even", "Steady"};
inline constexpr const char* kExtrudeModeIds[] = {"even", "steady"};
inline constexpr int kExtrudeModeCount = 2;

/** @brief Schema / JSON literal for @p mode; falls back to `even`. */
inline const char* extrudeModeId(int mode) {
	if (mode < 0 || mode >= kExtrudeModeCount) {
		return kExtrudeModeIds[0];
	}
	return kExtrudeModeIds[mode];
}

/** @brief Parse a kebab-case extrude mode id; unknown values become Even. */
inline int extrudeModeFromId(const std::string& id) {
	for (int i = 0; i < kExtrudeModeCount; ++i) {
		if (id == kExtrudeModeIds[i]) {
			return i;
		}
	}
	return static_cast<int>(ExtrudeMode::Even);
}

/** @brief Which extra axis the plunger is wired to. None leaves it out of G-code. */
enum class ExtrudeAxis : int { A = 0, B = 1, C = 2, None = 3 };

inline constexpr const char* kExtrudeAxisNames[] = {"A", "B", "C", "None"};
inline constexpr const char* kExtrudeAxisIds[] = {"A", "B", "C", "none"};
inline constexpr int kExtrudeAxisCount = 4;

/** @brief Schema / JSON literal for @p axis; falls back to `A`. */
inline const char* extrudeAxisId(int axis) {
	if (axis < 0 || axis >= kExtrudeAxisCount) {
		return kExtrudeAxisIds[0];
	}
	return kExtrudeAxisIds[axis];
}

/** @brief G-code word for @p axis; unknown values become A. None is unused. */
inline char extrudeAxisLetter(int axis) {
	if (axis == static_cast<int>(ExtrudeAxis::B)) {
		return 'B';
	}
	if (axis == static_cast<int>(ExtrudeAxis::C)) {
		return 'C';
	}
	return 'A';
}

/** @brief Parse an axis letter or name; unknown values become A. */
inline int extrudeAxisFromId(const std::string& id) {
	if (id == "B" || id == "b") {
		return static_cast<int>(ExtrudeAxis::B);
	}
	if (id == "C" || id == "c") {
		return static_cast<int>(ExtrudeAxis::C);
	}
	if (id == "none" || id == "None") {
		return static_cast<int>(ExtrudeAxis::None);
	}
	return static_cast<int>(ExtrudeAxis::A);
}

/** @brief What the plunger does at the start of the next stroke after a retract. */
enum class PrimeMode : int { Normal = 0, Makeup = 1 };

inline constexpr const char* kPrimeModeNames[] = {"Normal", "Make up"};
inline constexpr const char* kPrimeModeIds[] = {"normal", "makeup"};
inline constexpr int kPrimeModeCount = 2;

inline const char* primeModeId(int mode) {
	if (mode < 0 || mode >= kPrimeModeCount) {
		return kPrimeModeIds[0];
	}
	return kPrimeModeIds[mode];
}

inline int primeModeFromId(const std::string& id) {
	for (int i = 0; i < kPrimeModeCount; ++i) {
		if (id == kPrimeModeIds[i]) {
			return i;
		}
	}
	return static_cast<int>(PrimeMode::Normal);
}

/**
 * @brief Machine tool / feed settings - data only.
 * @details Covers the tool Z heights and feeds, the optional A-axis plunger
 * rate, the optional smooth lead in / lead out motion, and the tip profile
 * (`profileKind` + `brush` / `stamp` / `knife`). Brush mark width is driven
 * by plunge depth; stamp and knife use a constant footprint. `presetName`
 * tracks the last loaded/saved tool preset stem. `color` is the preset's
 * display / preview colour (saved with the preset).
 */
struct CToolSettings {
	std::string presetName;
	glm::vec4 color{0.2f, 0.2f, 0.2f, 1.f};
	/// Active tip family. All three profile objects stay filled for presets.
	int profileKind = static_cast<int>(ToolProfileKind::Brush);

	float toolDownZ = 0.0f;
	float toolUpZ = 5.0f;
	float drawSpeed = 3000.0f;
	float travelSpeed = 6000.0f;
	/// Plunger cruise (mm/s) while the stroke is down. 0 emits no axis words.
	/// Negative reverses the plunger.
	float extrudeSpeedMmS = 0.f;
	/// Even keeps paint per mm; Steady holds this mm/s as the head slows.
	int extrudeMode = static_cast<int>(ExtrudeMode::Even);
	/// Extra axis the plunger is on. A is the usual GRBL fourth axis. None = off.
	int extrudeAxis = static_cast<int>(ExtrudeAxis::A);
	/// Ceiling on plunger mm/s (kickstart, cruise, retract). 0 = no software cap.
	float axisMaxMmS = 0.f;
	/// Fast plunger travel (mm) at the start of every stroke, while XY moves. 0 = off.
	float kickstartMm = 0.f;
	/// XY length (mm) before stroke end where retract begins.
	float retractStartMm = 0.f;
	/// XY length (mm) before stroke end where retract finishes; after that, no extrude.
	float retractFinishMm = 0.f;
	/// Plunger travel (mm) over the start-to-finish window. Speed is derived. 0 = off.
	float retractMm = 0.f;
	/// After a retract: start the next stroke as usual, or push a make-up first.
	int primeMode = static_cast<int>(PrimeMode::Normal);
	/// Make-up plunger travel (mm) at the next stroke start. Signed; calibrate this.
	float primeMm = 0.f;
	/// Turn angle (deg) where the plunger starts easing off. 0 = straight.
	float cornerFromDeg = 0.f;
	/// Turn angle (deg) that reaches @ref cornerExtrudeMmS. 180 = reverse.
	float cornerToDeg = 170.f;
	/// Plunger rate (mm/s) at a turn of Corner To. Signed like Extrude. 0 = stop.
	float cornerExtrudeMmS = 0.f;
	/// Path length (mm) before and after a vertex the ease covers.
	float cornerDistanceMm = 0.f;
	/// Off leaves every corner at Extrude, whatever Dist says.
	bool cornerEnabled = false;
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
	/// Fixed die footprint and pad-load opacities.
	CStamp stamp;
	/// Kerf and blade geometry. Offset does not move G-code XY by itself.
	CKnife knife;
	/// Keep every stroke in the same direction so lead-ins sit together
	/// and lead-outs sit together. Merge/sort will not reverse to shorten
	/// hops. S Fill drops its joins so each row can lift and get fed.
	bool backToBack = false;
	/// Warp the emitted tool center ahead of the contact path by lag(z).
	/// Off leaves the machine on the artwork; the mark then trails.
	/// Brush-only; stamp and knife ignore lag.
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
				{47, "Gap Max", EPT_FLOAT, &brush.gapMaxMm},
				{48, "Extrude", EPT_FLOAT, &extrudeSpeedMmS},
				{49, "Extrude Mode", EPT_ENUM, &extrudeMode, kExtrudeModeNames, kExtrudeModeCount},
				{50, "Extra Axis", EPT_ENUM, &extrudeAxis, kExtrudeAxisNames, kExtrudeAxisCount},
				{51, "Max Speed", EPT_FLOAT, &axisMaxMmS},
				{52, "Kickstart", EPT_FLOAT, &kickstartMm},
				{53, "Retract Start", EPT_FLOAT, &retractStartMm},
				{54, "Retract Finish", EPT_FLOAT, &retractFinishMm},
				{55, "Retract", EPT_FLOAT, &retractMm},
				{56, "Restart", EPT_ENUM, &primeMode, kPrimeModeNames, kPrimeModeCount},
				{57, "Make up", EPT_FLOAT, &primeMm},
				{58, "Corner From", EPT_FLOAT, &cornerFromDeg},
				{59, "Corner To", EPT_FLOAT, &cornerToDeg},
				{60, "Corner Extrude", EPT_FLOAT, &cornerExtrudeMmS},
				{61, "Corner Dist", EPT_FLOAT, &cornerDistanceMm},
				{62, "Corners", EPT_BOOL, &cornerEnabled},
				{63, "Profile", EPT_ENUM, &profileKind, kToolProfileKindNames,
				 kToolProfileKindCount},
				{64, "Stamp Width", EPT_FLOAT, &stamp.widthMm},
				{65, "Stamp Height", EPT_FLOAT, &stamp.heightMm},
				{66, "Stamp Shape", EPT_ENUM, &stamp.shape, kStampShapeNames, kStampShapeCount},
				{67, "Kerf", EPT_FLOAT, &knife.kerfMm},
				{68, "Knife Offset", EPT_FLOAT, &knife.offsetMm},
				{69, "Blade Angle", EPT_FLOAT, &knife.angleDeg}};
	}
};

} // namespace ecs
} // namespace rigkit
