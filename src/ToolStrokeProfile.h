#pragma once

#include <glm/glm.hpp>
#include <vector>

#include "CToolSettings.h"
#include "ToolLeadMotion.h"

namespace rigkit {
namespace plot {

/**
 * @file ToolStrokeProfile.h
 * @brief Mark width from plunge depth, and per-sample stroke profiles.
 * @details The brush is thinner at the tip and fatter deeper - widthAtZ is the
 * single place that answers "how wide is the mark at this Z". sampleStrokeProfile
 * walks a flattened polyline and returns {point, z, width} using the same lead
 * overlap Z the G-code emitter produces, so the bed preview and the machine
 * describe the same taper.
 */

struct StrokeSample {
	glm::vec2 point{0.f};
	float z = 0.f;		 ///< Absolute machine Z (toolDownZ + lead/depth offsets).
	float widthMm = 0.f; ///< Mark width at this sample.
};

/**
 * @brief Cubic Bézier through P0(0,0), P1(x1,y1), P2(x2,y2), P3(1,1).
 * @details Evaluated as y for a given x, the way a CSS timing function is:
 * invert x(t) then read y(t). Clamping the x controls to 0..1 keeps x(t)
 * monotonic, so there is exactly one y per x. y is deliberately unclamped  -
 * above 1 the brush sides bow out past Max Width, below 0 they pinch inside
 * the tip.
 */
float bezierShape01(float x, float x1, float y1, float x2, float y2);

/** @brief Unit side profile at depth fraction @p t, from the brush Bézier handles. */
float taperShape01(const ecs::CBrush& brush, float t);

/** @brief Unit side profile at depth fraction @p t, from the tool's brush. */
float taperShape01(const ecs::CToolSettings& tool, float t);

/**
 * @brief Plunge depth (mm below contact) at absolute machine Z.
 * @details Positive when the tip is into the paper. Zero at or above contact.
 */
float plungeDepthMm(const ecs::CToolSettings& tool, float z);

/**
 * @brief Depth fraction 0..1 over taper height. 0 above contact or with no taper.
 */
float taperFraction01(const ecs::CToolSettings& tool, float z);

/** @brief Unit lag profile at depth fraction @p t, from the brush lag handles. */
float lagShape01(const ecs::CBrush& brush, float t);

/**
 * @brief Contact-patch lag (mm) at absolute machine Z.
 * @details Trails the handle axis. Zero taper height holds @c lagTipMm.
 * Stamp and knife have no lag.
 */
float lagAtZ(const ecs::CToolSettings& tool, float z);

/**
 * @brief Tip-to-patch-center gap (mm) at absolute machine Z.
 * @details Zero at contact, linear to @c gapMaxMm at full taper depth.
 * Stamp and knife have no gap.
 */
float gapAtZ(const ecs::CToolSettings& tool, float z);

/**
 * @brief Mark width (mm) at absolute machine Z.
 * @details Brush: depth below toolContactZ in the plunge direction
 * (toward toolDownZ from toolUpZ). Zero taper height reproduces a constant-width
 * pen. Above contact the width clamps to tip width. Stamp: constant die width.
 * Knife: constant kerf.
 */
float widthAtZ(const ecs::CToolSettings& tool, float z);

/**
 * @brief Absolute machine Z that produces @p widthMm on this tool's brush.
 * @details Inverse of @ref widthAtZ. Bisects plunge depth over 0 to taper
 * height. Widths outside the tip-to-max range clamp to that range. A zero
 * taper (constant-width pen) returns Tool Down Z. Stamp and knife return
 * Tool Down Z (constant mark width).
 */
float zAtWidth(const ecs::CToolSettings& tool, float widthMm);

/** @brief Width at the job's Tool Down Z (uniform depth, no per-vertex offsets). */
float effectiveToolWidthMm(const ecs::CToolSettings& tool);

/**
 * @brief Sample a flattened stroke: one entry per polyline vertex.
 * @param poly Flattened stroke in machine / document XY (mm).
 * @param tool Tool settings (leads + brush taper).
 * @param vertexZ Optional absolute Z per poly vertex (same size as poly). When
 * null, Z is toolDownZ plus the lead-overlap offset at that arc length.
 */
std::vector<StrokeSample> sampleStrokeProfile(const std::vector<glm::vec2>& poly,
													 const ecs::CToolSettings& tool,
													 const std::vector<float>* vertexZ = nullptr);

/**
 * @brief Expand a stroke profile into a triangle strip (mm space).
 * @details Each vertex is a left/right pair. Gentle turns stay one mitered
 * pair. Sharper turns sweep the normal (round join) so the outer edge does
 * not notch. Open ends get a half-circle of pairs (round cap). A contour
 * whose first and last points coincide is treated as closed (join, no caps).
 * Output is L0,R0,L1,R1,... for a triangle strip / indexed quads.
 */
std::vector<glm::vec2> expandStrokeStrip(const std::vector<StrokeSample>& samples,
												float miterLimit = 4.f);

} // namespace plot
} // namespace rigkit
