#pragma once

#include <glm/glm.hpp>
#include <limits>
#include <vector>

#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/**
 * @file ToolLeadMotion.h
 * @brief Geometry and feed math for smooth lead in / lead out tool motion.
 * @details Pure math over CToolSettings: no G-code, no rendering. rigGCode uses
 * it to emit the moves and rigPlotter uses it to build the 3D preview, so both
 * describe exactly the same motion.
 */

bool leadInEnabled(const ecs::CToolSettings& tool);

bool leadOutEnabled(const ecs::CToolSettings& tool);

/** @brief Copy of @p tool with Travel Fillet set to @p radiusMm for one hop. */
ecs::CToolSettings withTravelFilletMm(const ecs::CToolSettings& tool, float radiusMm);

/** @brief Half-cosine ease: 0 at t=0, 1 at t=1, zero derivative at both ends. */
float sineEase01(float t);

/**
 * @brief Power curve used for the tangential lead: t^p.
 * @details With p >= 2 the derivative is zero at t = 0, so the curve is tangent
 * to the paper at touchdown - the tool lands moving along the stroke.
 */
float leadCurve01(float t, float p);

glm::vec2 unitOrFallback(glm::vec2 d);

// ── Feeds ────────────────────────────────────────────────────────────────────

/** @brief Ease-in / ease-out lengths after the short-stroke shrink. */
void easeWindowsMm(const ecs::CToolSettings& tool, float strokeLenMm, float& inMm,
						  float& outMm);

/**
 * @brief Split points in (fromMm, toMm] so a long G1 does not wear ease-out F
 * for the whole run. Cruise stays one move; only the ease windows are stepped.
 */
void appendDrawFeedBreaks(const ecs::CToolSettings& tool, float fromMm, float toMm,
								 float strokeLenMm, std::vector<float>& dists);

/**
 * @brief Programmed draw feed (mm/min) with optional sine ease at both ends.
 * @param distFromStart Arc-length along the tool-down path (mm).
 * @param distFromEnd Remaining arc-length to the stroke end (mm).
 * @param strokeLenMm Total stroke length - shrinks the windows on short strokes.
 */
float easedDrawFeed(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
						   float strokeLenMm);

/** @brief Same windows as easedDrawFeed, but relative to travelSpeed. */
float easedTravelFeed(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
							 float travelLenMm);

int easedDrawFeedInt(const ecs::CToolSettings& tool, float distFromStart, float distFromEnd,
							float strokeLenMm);

int easedTravelFeedInt(const ecs::CToolSettings& tool, float distFromStart,
							  float distFromEnd, float travelLenMm);

/**
 * @brief Plunger step and GRBL F for one drawn move of XY length @p xyLenMm.
 * @details Even keeps paint per mm (`dA` from cruise `drawSpeed`). Steady holds
 * plunger mm/s (`dA` from the local XY feed). F is the combined XYZ+A length
 * per minute so the head still travels at @p fxy. Zero extrude speed returns
 * `dA` 0 and the uncompensated feed.
 */
struct ExtrudeStep {
	float dA = 0.f;
	int feed = 1;
};

/** @brief True when the plunger is on. None or zero speed leaves the axis out of G-code. */
bool extrudeEnabled(const ecs::CToolSettings& tool);

/** @brief Clamp a plunger mm/s to Max Speed. 0 Max Speed leaves @p speedMmS. */
float clampAxisSpeed(const ecs::CToolSettings& tool, float speedMmS);

/** @brief mm before the end where retract begins. */
float retractStartBeforeEndMm(const ecs::CToolSettings& tool);

/** @brief mm before the end where retract finishes and coast starts. */
float retractFinishBeforeEndMm(const ecs::CToolSettings& tool);

/** @brief True when retract runs over a non-zero start-to-finish window. */
bool retractEnabled(const ecs::CToolSettings& tool);

/** @brief Derived plunger mm/s that finishes retractMm between Start and Finish. */
float retractRateMmS(const ecs::CToolSettings& tool);

/** @brief Fast plunger mm/s for the kickstart burst. Uses Max Speed when set. */
float kickstartRateMmS(const ecs::CToolSettings& tool);

/** @brief XY length that consumes @p kickMm at the kickstart rate (Even). */
float kickstartXyMm(const ecs::CToolSettings& tool, float kickMm);

/** @brief Arc-length where the plunger switches from extrude to retract. */
float retractStartDist(const ecs::CToolSettings& tool, float strokeLenMm);

/** @brief Arc-length where retract is done and the rest of the stroke coasts. */
float retractCoastDist(const ecs::CToolSettings& tool, float strokeLenMm);

ExtrudeStep extrudeStepAt(const ecs::CToolSettings& tool, float xyLenMm, float fxy,
								 float speedMmS, bool even);

ExtrudeStep extrudeStep(const ecs::CToolSettings& tool, float xyLenMm, float fxy);

/** @brief Retract window: derived mm/s (Steady) so retractMm finishes by Finish. */
ExtrudeStep retractStep(const ecs::CToolSettings& tool, float xyLenMm, float fxy);

/** @brief True when corner extrusion ease is on. */
bool cornerExtrudeEnabled(const ecs::CToolSettings& tool);

/** @brief Turning angle at a vertex: 0 = straight, 180 = reverse. */
float turningAngleDeg(glm::vec2 incoming, glm::vec2 outgoing);

/** @brief Extrude scale for a turn: cruise at From, cornerExtrudeMmS / cruise at To. */
float cornerAngleScale(const ecs::CToolSettings& tool, float turnDeg);

/** @brief Interior vertex where the plunger eases: arc-length and scale at the kink. */
struct CornerCut {
	float dist = 0.f;
	float scale = 1.f;
};

/** @brief Interior turns of @p stroke that sit at or above Corner From. */
std::vector<CornerCut> strokeCornerCuts(const ecs::CToolSettings& tool,
											   const std::vector<glm::vec2>& stroke);

/** @brief Extrude scale at @p distMm: 1 outside every window, fading to the vertex scale. */
float cornerExtrudeScale(const ecs::CToolSettings& tool, const std::vector<CornerCut>& cuts,
								float distMm);

/** @brief True when a corner window overlaps (fromMm, toMm]. */
bool cornerWindowOverlaps(const std::vector<CornerCut>& cuts, float fromMm, float toMm,
								 float distanceMm);

// ── Heights ──────────────────────────────────────────────────────────────────

/** @brief Effective hover height above tool-down (mm), clamped to the up travel. */
float leadHoverHeightMm(const ecs::CToolSettings& tool);

/**
 * @brief Absolute hover Z, leadHeightMm above @p baseZ toward the tool-up side.
 * @details Where the delicate part of the landing begins; toolUpZ itself only
 * clears obstacles and the paint reservoir. Hop compensation shortens a lead's
 * LENGTH only - the hover height stays authored, so a shortened lead steepens
 * into a real curve instead of a long square drop onto a flat glide.
 */
float leadHoverZ(const ecs::CToolSettings& tool, float baseZ);

/**
 * @brief Landing angle read-out for the settings UI side-profile.
 * @details Angles come from the real curve derivative (z = h·(x/L)^p), not the
 * chord atan(h/L). entryDeg is the slope leaving hover (x = L); touchDeg is the
 * slope at the paper (x = 0), which is 0° for p > 1 - the tangential kiss. With
 * smooth leads off both are 90°, i.e. a square plunge.
 */
struct LeadAngleInfo {
	bool smooth = false;
	float L = 0.f;		///< lead-in length (mm)
	float h = 0.f;		///< effective hover height (mm)
	float p = 1.f;		///< curve power
	float upSpan = 0.f; ///< |toolUpZ − toolDownZ|
	float entryDeg = 90.f;
	float touchDeg = 90.f;
};

LeadAngleInfo leadAngleInfo(const ecs::CToolSettings& tool);

// ── Lead overlap ─────────────────────────────────────────────────────────────

/**
 * @brief Shortest a compensated lead may get, as a fraction of its set length.
 * @details Only meaningful while a Travel Fillet can still turn a leftover
 * overshoot onto a hop that mostly continues the lead. The floor is unused when
 * the hop turns away - that overshoot would need a wide XY arc, which loops.
 */
constexpr float kLeadHopFloor = 0.25f;

/**
 * @brief Shrink factor for a lead overshoot that fights the hop to its neighbour.
 * @param leadDir Stroke direction the lead follows - at the end for a lead-out,
 * at the start for a lead-in.
 * @param hopDir Previous stroke end toward next stroke start.
 * @details Keep overshoot only while the hop continues the lead. A hop that
 * turns 90° or more (along = 0) collapses the overshoot fully whenever Hop
 * Compensation is on - c shapes how early that shrink kicks in on partial
 * turns, not a leftover stub on reverse. That leftover was the hook / extra
 * vertex on serpentine hatches. `kLeadHopFloor` is a soft residual only when
 * a fillet is on and the hop still has a forward component.
 */
float leadHopShrink(const ecs::CToolSettings& tool, glm::vec2 leadDir, glm::vec2 hopDir);

/** @brief Overlap on the lift-off side, clamped to leadOutMm and half the stroke. */
float leadOverlapOutEffective(const ecs::CToolSettings& tool, float strokeLenMm);

/** @brief Overlap on the touchdown side, clamped to leadInMm and half the stroke. */
float leadOverlapInEffective(const ecs::CToolSettings& tool, float strokeLenMm);

/**
 * @brief How far a negative Lead Overlap extends the painted run past each end.
 * @details Positive overlap slides the lead curves onto the stroke; negative
 * overlap does the opposite - the mark continues past the authored endpoints
 * so neighbouring strokes meet in the gap. Capped at half the stroke per side.
 */
float leadOverlapExtendMm(const ecs::CToolSettings& tool, float strokeLenMm);

// Hop compensation scales the lead's whole XY footprint - standoff AND overlap
// - so a shrunken lead is the authored shape drawn smaller, not a lead whose
// pre-touchdown run got eaten first. Eating the standoff alone turns a heavily
// compensated lead into pure overlap, which rides every wiggle of the stroke
// body while still metres in the air.

/** @brief Overlap the lift-off actually keeps at @p scale. */
float leadOverlapOutScaledMm(const ecs::CToolSettings& tool, float scale,
									float strokeLenMm);

/** @brief Overlap the touchdown actually keeps at @p scale. */
float leadOverlapInScaledMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm);

/** @brief How far past the stroke end a lead-out at @p scale leaves the tool. */
float leadOutStandoffMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm);

/** @brief How far before the stroke start a lead-in at @p scale takes the tool. */
float leadInStandoffMm(const ecs::CToolSettings& tool, float scale, float strokeLenMm);

/** @brief The two leads either side of one hop, and the points they leave behind. */
struct HopLeads {
	float outScale = 1.f; ///< Lead-out scale for the stroke the hop leaves
	float inScale = 1.f;  ///< Lead-in scale for the stroke the hop reaches
	glm::vec2 exit{0.f};  ///< Where the lead-out tops out - the real hop origin
	glm::vec2 entry{0.f}; ///< Where the lead-in starts down - the real hop target
};

/**
 * @brief Settle both leads of a hop against the points the leads themselves make.
 * @details A lead-out ends past its stroke and a lead-in starts before the next,
 * so the hop the tool really flies runs exit to entry, not end to start. Judging
 * the overshoot against the raw endpoints reads the wrong direction and leaves a
 * lead pointing into a hop that turns straight back out of it. Each scale needs
 * the hop and the hop needs both scales, so the pair is settled by iteration.
 *
 * The step is halved each pass because the two fight: a lead that grows swings
 * the hop further away from it, which shrinks it again. Taken whole, that seesaw
 * never lands and the answer depends on how many passes were run.
 * @param dirOut Stroke direction at the end the hop leaves from.
 * @param dirIn Stroke direction at the start the hop arrives at.
 * @param startTakesLead False when the hop ends somewhere no lead-in runs - a
 * plain travel path, which the tool flies to as authored.
 */
HopLeads settleHopLeads(const ecs::CToolSettings& tool, glm::vec2 end, glm::vec2 dirOut,
							   float outStrokeLenMm, glm::vec2 start, glm::vec2 dirIn,
							   float inStrokeLenMm, bool startTakesLead = true);

/**
 * @brief Lead-in scale when nothing leads out of the far end of the hop.
 * @details The case after an authored travel path: the tool arrives from wherever
 * the travel left it, so only this lead has a say in the hop. Damped for the same
 * reason as @ref rigkit::plot::settleHopLeads - the lead swings the hop it is
 * judged against.
 */
float settleLeadInScale(const ecs::CToolSettings& tool, glm::vec2 from, glm::vec2 start,
							   glm::vec2 dirIn, float strokeLenMm);

/**
 * @brief Extra Z above Tool Down at stroke arc-length @p dist.
 * @details Lead-in lands at dist 0 (full Drop). The extra height ramps linearly
 * to 0 over Distance, then holds. Drop or Distance <= 0 is a no-op.
 */
float strokeDropOffsetZ(const ecs::CToolSettings& tool, float downZ, float dist);

/** @brief Landing Z: Tool Down plus the drop at the start of the stroke. */
float strokeLandingZ(const ecs::CToolSettings& tool, float downZ);

/**
 * @brief Z offset of the landing curve @p s mm BEFORE touchdown.
 * @param curveL Lead length the approach used (`leadInMm * inScale`). The
 *        overlap zone may be shorter; @p s is still mm before touchdown.
 * @details Must match emitLeadIn / previewLeadInPath3D: the curve length is
 *        the scaled @p curveL but the hover height stays authored. Evaluating
 *        against full `leadInMm` after a shortened hop dumps the first body
 *        chord several mm below hover at draw feed.
 */
float leadInDropOffsetZ(const ecs::CToolSettings& tool, float downZ, float s, float curveL);

/** @brief Z offset of the lift-off curve @p s mm after the climb start. */
float leadOutClimbOffsetZ(const ecs::CToolSettings& tool, float downZ, float s,
								 float curveL);

/**
 * @brief Combined overlap Z offset at stroke arc-length @p dist.
 * @param leadInCurveL / leadOutCurveL Same scaled lengths emitLeadIn / emitLeadOut
 *        used (`lead*Mm * scale`). Defaults to the unscaled leads.
 */
float leadOverlapOffsetZAt(const ecs::CToolSettings& tool, float downZ, float dist,
								  float strokeLen, float landLate, float liftEarly,
								  float leadInCurveL = -1.f, float leadOutCurveL = -1.f);

// ── Polyline arc-length helpers (machine mm) ─────────────────────────────────

float polylineLength(const std::vector<glm::vec2>& pts);

/**
 * @brief Continue a closed stroke past the seam along its own wrap.
 * @details Positive overlap: lead-in thins the start and lead-out thins the end.
 * On a closed path those two ends are the same point, so the mark pinches.
 * Extending by `landLate + liftEarly` moves the lift-off window onto the wrap,
 * where the first pass already painted full width. Negative overlap: the mark
 * keeps painting past the seam by that amount, following the ring, so the end
 * overlaps the start at full width. Open strokes and zero overlap are left
 * unchanged.
 * @return true when points were appended.
 */
bool extendClosedStrokeForLeads(std::vector<glm::vec2>& poly,
									   const ecs::CToolSettings& tool);

/** @brief Point at arc-length @p s along @p pts, clamped to the polyline. */
glm::vec2 pointAtArcLength(const std::vector<glm::vec2>& pts, float s);

/**
 * @brief The stretch of @p pts between arc-lengths @p s0 and @p s1.
 * @details Endpoints are interpolated, interior vertices kept, so a curved
 * stroke stays curved. Returns fewer than 2 points for an empty range.
 */
std::vector<glm::vec2> subPolyline(const std::vector<glm::vec2>& pts, float s0, float s1);

/**
 * @brief Travel direction at the START of a stroke, averaged over a short arc.
 * @details Looking ahead keeps a degenerate first segment from sending the
 * lead-in off along a noisy chord.
 */
glm::vec2 polylineTangentAtStart(const std::vector<glm::vec2>& pts, float lookMm = 2.f);

/** @brief Travel direction at the END of a stroke, averaged over a short arc back. */
glm::vec2 polylineTangentAtEnd(const std::vector<glm::vec2>& pts, float lookMm = 2.f);

/** @brief Curvature where a stroke ends, and how fast it is changing. */
struct PolylineCurvatureTrend {
	float k = 0.f;	  ///< signed curvature (1/mm) at the last point; left turn positive
	float rate = 0.f; ///< change in k per mm of further travel
};

/**
 * @brief Curvature and its trend at the END of @p pts, for continuing the stroke.
 * @details Menger circles through VERTICES: flattening emits vertices on the
 * source curve, while arc-length interpolated probe points sit on chords below
 * it, which biases the read at coarse tolerances. Each window spans ~@p lookMm
 * of arc; a second window further back gives the trend, so an ellipse ring or
 * a spiral turn keeps tightening through the continuation. Extend off the
 * START by probing the reversed polyline. Short or straight tails return 0s.
 */
PolylineCurvatureTrend polylineCurvatureTrendAtEnd(const std::vector<glm::vec2>& pts,
														  float lookMm);

/**
 * @brief Continue past @p at along a clothoid: curvature @p k, changing @p kRate per mm.
 * @details Appends @p extra mm to @p out (excluding @p at itself). @p kRate = 0
 * sweeps a plain circular arc; a non-zero rate keeps tracking shapes whose
 * curvature drifts, like an ellipse ring or a spiral turn. The total turn is
 * capped at a half circle so a long overlap on a tight curl cannot loop back
 * over the stroke.
 */
void appendArcExtension(std::vector<glm::vec2>& out, glm::vec2 at, glm::vec2 dir, float k,
							   float extra, float kRate = 0.f);

/**
 * @brief Continuation of a stroke past one end, following its own curvature.
 * @details Returns a polyline that STARTS at the endpoint and sweeps
 * @p lengthMm outward along the clothoid the end curvature and its trend
 * describe - the same shape the negative-overlap extension draws. The probe
 * spans the continuation length, not a fixed few mm: flattened chords on a
 * large ring run well past 5 mm, and a shorter probe sits inside one straight
 * chord, reads zero, and degrades to the straight tangent this replaces. The
 * departure tangent is rotated back by half the end chord's turn, or the
 * continuation leaves skewed and drifts off the curve. Empty when @p poly is
 * degenerate or @p lengthMm is nothing.
 */
std::vector<glm::vec2> strokeContinuation(const std::vector<glm::vec2>& poly, bool atStart,
												 float lengthMm);

/**
 * @brief Extend an open stroke past both ends when Lead Overlap is negative.
 * @details The extra run is real polyline, drawn at tool-down, so the lead
 * curves attach at the new ends with effective (positive) overlap 0. Each
 * extension continues the stroke's own end curvature AND its trend (a
 * clothoid, not a straight tangent), so a curved stroke keeps curving through
 * the overlap and an ellipse or spiral keeps tightening. Closed strokes use
 * @ref extendClosedStrokeForLeads instead.
 * @return true when points were prepended or appended.
 */
bool extendOpenStrokeForLeads(std::vector<glm::vec2>& poly, const ecs::CToolSettings& tool);

/** @brief Closed wrap or open extension, whichever the stroke and overlap ask for. */
bool extendStrokeForLeads(std::vector<glm::vec2>& poly, const ecs::CToolSettings& tool);

// ── Lead curve sampling ──────────────────────────────────────────────────────

/**
 * @brief Max segments a lead curve may be split into.
 * @details leadSteps remains the feed-easing subdivision count too; for the
 * curve itself it is only a ceiling. Quality comes from leadTolMm.
 */
int leadMaxSteps(const ecs::CToolSettings& tool);

float leadTolEffective(const ecs::CToolSettings& tool);

/**
 * @brief Sample a lead-curve span by remaining-to-touchdown distance x.
 * @details z = h·(x/L)^p. Returns x values from @p xStart down to @p xEnd
 * (inclusive), spaced so consecutive chords stay within @p tol of the curve.
 * A straight ramp (p ≈ 1) collapses to the two endpoints.
 */
std::vector<float> sampleLeadX(float L, float h, float p, float xStart, float xEnd,
									  float tol, int maxSteps);

/**
 * @brief Sample a lead-out span by distance-since-climb-start s (ascending).
 * @details z = h·(s/L)^p - the mirror of sampleLeadX. Same collapse rules.
 */
std::vector<float> sampleLeadS(float L, float h, float p, float sStart, float sEnd,
									  float tol, int maxSteps);

/** @brief Does @p mid sit on the straight run from @p from to @p to? */
bool onWayTo(glm::vec2 from, glm::vec2 mid, glm::vec2 to);

/**
 * @brief First point of a travel the hop should head for.
 * @details A snippet detour starts on the lead-out / fillet handover, which sits
 * a standoff away from the stroke end. Aiming there makes the hop the standoff
 * itself - often zero once the lead has already left - so the way out of the
 * stroke stays square while the return still has a real landing to descend
 * into. Skip anything within a lead+fillet of @p from, and anything already on
 * the way to the point after it, so the climb leans at the zone (or the first
 * real waypoint) instead.
 * @param tool Must carry the hop's fillet radius - pass the per-travel override
 * tool, not the base tool, or a wide zone fillet stops short of its handover.
 */
glm::vec2 travelAimPoint(const ecs::CToolSettings& tool, glm::vec2 from,
								const std::vector<glm::vec2>& poly);

/** @brief Lead + fillet span a handover may sit beside the flown hop. */
float hopHandoffMm(const ecs::CToolSettings& tool);

/**
 * @brief Is @p p on the hop already flown from @p origin to @p here?
 * @details The climb ends a radius along the run. The detour travel still
 * starts on that handover, and replaying it jogs back then forward - a little
 * Z at the top of the fillet. Anything on the flown span, or within a handoff
 * of it, has already been covered.
 */
bool hopAlreadyPassed(glm::vec2 origin, glm::vec2 here, glm::vec2 p, float besideMm);

// ── Hop corner rounding (vertical plane) ─────────────────────────────────────
// A hop is a rise, a run at safe Z, and a drop. Its corners live in the VERTICAL
// plane through the hop, not in XY, so no G17 arc describes them - they are
// chorded, the way the lead curve is. G18/G19 would only serve a hop that ran
// along X or Y exactly.

/**
 * @brief Radius a hop corner can take, cut down to what the rise and run host.
 * @details Needs @p radius of vertical below safe Z and @p radius of horizontal
 * along the hop, so @p runMm is the horizontal the corner may claim. The rise
 * comes first and leaves half the hop for the drop; the drop then measures what
 * is left and may claim all of it, so both ends round by the same amount.
 */
float hopRoundRadiusMm(const ecs::CToolSettings& tool, float riseMm, float runMm);

/** @brief Chords for a quarter turn of @p radius held within @p tol of the arc. */
int hopArcSteps(float radius, float tol);

/**
 * @brief Rise from @p at / @p fromZ to @p safeZ, rounding over into the hop.
 * @details Climbs to a radius short of safe Z, then turns through a quarter of a
 * circle in the vertical plane so the tool leaves level, pointed at @p toward.
 * Excludes the point at @p at; the last point sits one radius along the hop.
 *
 * Use after a square (vertical) leave. After a smooth lead-out the tool is already
 * level at hover - @ref rigkit::plot::climbFromHoverPoints keeps that flat
 * tangent.
 */
std::vector<glm::vec3> climbRoundedPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												 float fromZ, float safeZ, glm::vec2 toward,
												 float tol);

/**
 * @brief Rise from hover onto the hop after a smooth lead-out.
 * @details Same vertical-plane quarter-circle as
 * @ref rigkit::plot::climbRoundedPoints - the
 * Travel Fillet shape with Smooth Leads off. The lead already left the tool
 * level at @p fromZ; a straight rise to the fillet height then the same top
 * rounding into @p toward keeps the corner a C, not an S. @p fromDir is unused
 * (kept so call sites stay stable); hop compensation collapses overshoot when
 * the hop turns, so this rise does not need an XY turn at hover.
 */
std::vector<glm::vec3> climbFromHoverPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												   float fromZ, float safeZ, glm::vec2 toward,
												   glm::vec2 /*fromDir*/, float tol);

/**
 * @brief Drop to @p at / @p toZ from @p safeZ, rounding out of the hop from @p fromPt.
 * @details Mirror of @ref rigkit::plot::climbRoundedPoints - the tool leaves the
 * run level, turns
 * a quarter circle in the vertical plane, and finishes falling straight. The first
 * point is where the arc begins, one radius short of @p at - travel to it first.
 */
std::vector<glm::vec3> descendRoundedPoints(const ecs::CToolSettings& tool, glm::vec2 at,
												   float toZ, float safeZ, glm::vec2 fromPt,
												   float tol);

// ── XYZ preview paths ────────────────────────────────────────────────────────
// Machine-mm XYZ polylines matching the phases the emitter produces, so a 3D
// preview shows exactly what the tool does.

/** @brief Lead XYZ path plus the index range that runs at draw feed. */
struct LeadPreview3D {
	std::vector<glm::vec3> points;
	size_t curveFirst = 0; ///< First point index belonging to the tangential curve
	size_t curveLast = 0;  ///< Last point index belonging to the tangential curve
};

/**
 * @brief Lead-in as XYZ: cross at safe Z, drop into hover, then curve down.
 * @details Mirror of the emitter's lead-in, so the preview shows the same motion.
 * Touchdown is the LAST point.
 * @param strokePath Optional stroke polyline so the overlap stretch follows the
 * real curve and the airborne stretch follows the stroke's continuation
 * (@ref rigkit::plot::strokeContinuation) instead of a straight tangent.
 * @param leadScale Hop compensation from @ref rigkit::plot::leadHopShrink,
 * applied to the set
 * lead length. Everything downstream reads the scaled length, so the curve, the
 * overlap clamp and the entry point stay one consistent shape.
 */
LeadPreview3D previewLeadInPath3D(const ecs::CToolSettings& tool, glm::vec2 from,
										 glm::vec2 start, glm::vec2 dir,
										 const std::vector<glm::vec2>* strokePath = nullptr,
										 float leadScale = 1.f);

/**
 * @brief Lead-out as XYZ: curve up from the climb start, then rise at the exit.
 * @details Climb start is the FIRST point; it sits leadOverlapMm before @p end.
 * Travel Fillet after the lead uses the same vertical-plane quarter circle as a
 * square leave (@ref rigkit::plot::climbRoundedPoints), so Smooth Leads does not
 * turn fillets
 * into S-curves.
 * @param nextEntry Aims the rounding; without it the rise ends square at safe Z.
 * @param leadScale Hop compensation from @ref rigkit::plot::leadHopShrink.
 * @param fromZ Stroke-end Z including leftover Drop. NaN uses Tool Down.
 */
LeadPreview3D previewLeadOutPath3D(const ecs::CToolSettings& tool, glm::vec2 end,
										  glm::vec2 dir,
										  const std::vector<glm::vec2>* strokePath = nullptr,
										  const glm::vec2* nextEntry = nullptr,
										  float leadScale = 1.f,
										  float fromZ = std::numeric_limits<float>::quiet_NaN());

// ── Lead-aware bounds ────────────────────────────────────────────────────────

/** @brief XY length of the lead-in that extends OUTSIDE the stroke start. */
float leadInOutsideMm(const ecs::CToolSettings& tool, float strokeLenMm);

/** @brief XY length of the lead-out that extends OUTSIDE the stroke end. */
float leadOutOutsideMm(const ecs::CToolSettings& tool, float strokeLenMm);

} // namespace plot
} // namespace rigkit
