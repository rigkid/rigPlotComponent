#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <vector>

#include "CFillLibrary.h"
#include "CPaintLibrary.h"
#include "CPath.h"
#include "CPath3d.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Layer stroke bag (one path is a bag of one).
 * @details Paint hangs on the bag: empty `pathColors` means use layer colour;
 * per-path slots override. Parallel arrays align with `paths`.
 * Paint indices: `kPaintSolid` (−1) or index into the doc `CPaintLibrary`.
 */
struct CPaths {
	static constexpr bool kNoProperties = true;

	std::vector<CPath> paths;
	std::vector<glm::vec4> pathColors;
	std::vector<uint8_t> pathFilled;
	std::vector<uint8_t> pathStroked;
	std::vector<glm::vec4> pathStrokeColors;
	std::vector<float> pathStrokeWidths;
	std::vector<int32_t> pathFillPaint;
	std::vector<int32_t> pathStrokePaint;
	/// Per-path index into the doc `CFillLibrary` (`kFillStyleNone` = none).
	std::vector<int32_t> pathFillStyle;
	/// Per-path depth offsets (mm), one value per non-Close command anchor.
	/// Empty inner = uniform Tool Down Z. Positive lifts toward tool-up; the
	/// emitter adds these to toolDownZ (and lead-overlap offsets on top).
	std::vector<std::vector<float>> pathZOffsets;
	/// 1 = pen-up travel only (injections / reposition); empty = all draw strokes.
	std::vector<uint8_t> pathTravel;
	/// 1 = drawn with whatever paint the brush still carries (fill Clean
	/// Outline pass). Interval pickups ignore it: length never accrues, the
	/// stroke is never split, and no pickup fires between the previous stroke
	/// and it. Emit-time only - never persisted.
	std::vector<uint8_t> pathNoPickup;
	/// Stamp load step for StampGrid paths (-1 = not a stamp).
	/// 0 = first impression after pad re-ink; higher = later in the same load.
	/// Serialized - without it a reload traces the die outline instead of pressing
	/// once at the centre.
	std::vector<int8_t> pathStampStep;
	/// 1 = follow authored XYZ (snippet G-code preview). No Smooth Leads / hop
	/// fillets - export dumps that body verbatim, so preview must not invent
	/// approach curves around it.
	std::vector<uint8_t> pathLiteral;
	/// 1 = painting direction is meaningful (touch-up lead-in strokes). Order,
	/// merge, and back-to-back must not reverse it.
	std::vector<uint8_t> pathNoFlip;
	/// True 3-space commands for a path. Empty inner / missing slot = planar
	/// `paths[i]` (artwork). Snippet preview writes here so G1 XY and G1 Z stay
	/// separate segments; Z is absolute machine mm, not a toolDownZ offset.
	std::vector<CPath3d> path3d;
	/// Hop fillet (mm) into this travel (climb off the previous stroke). Missing
	/// or negative = use tool Travel Fillet; 0 = square; > 0 = that radius.
	std::vector<float> pathFilletOutMm;
	/// Hop fillet (mm) out of this travel into the next drawn stroke (descend).
	std::vector<float> pathFilletInMm;
	/// 1 = EvenOdd fill of compound subpaths; empty/0 = NonZero (the SVG default).
	std::vector<uint8_t> pathFillRule;
	/// Per-path dash on/off lengths (mm). Empty inner / missing slot = solid.
	/// Odd-count patterns repeat doubled (SVG stroke-dasharray).
	std::vector<std::vector<float>> pathDash;
	/// Pattern start offset (mm). Missing slot = 0.
	std::vector<float> pathDashOffset;
	/// 0 = butt, 1 = square, 2 = round. Missing slot = butt.
	std::vector<uint8_t> pathStrokeCap;
	/// 0 = miter, 1 = bevel, 2 = round. Missing slot = miter.
	std::vector<uint8_t> pathStrokeJoin;
	/// Miter limit. Missing slot = 4.
	std::vector<float> pathMiterLimit;
	/// Clip contour id (empty = none). Parallel to paths.
	std::vector<std::string> pathClipId;
	/// SVG / document path id (empty = none). Parallel to paths.
	std::vector<std::string> pathId;

	bool empty() const { return paths.empty(); }
	bool isTravel(size_t i) const { return i < pathTravel.size() && pathTravel[i] != 0; }
	bool isLiteral(size_t i) const { return i < pathLiteral.size() && pathLiteral[i] != 0; }
	bool isNoPickup(size_t i) const { return i < pathNoPickup.size() && pathNoPickup[i] != 0; }
	/** @brief Gradation step for path @p i, or -1 when unset / not a stamp. */
	int stampStep(size_t i) const {
		return i < pathStampStep.size() ? static_cast<int>(pathStampStep[i]) : -1;
	}
	bool isNoFlip(size_t i) const { return i < pathNoFlip.size() && pathNoFlip[i] != 0; }
	bool hasPath3d(size_t i) const { return i < path3d.size() && path3d[i].commands.size() >= 2; }
	bool isFilled(size_t i) const { return i < pathFilled.size() && pathFilled[i] != 0; }
	bool isStroked(size_t i) const {
		if (i < pathStroked.size()) {
			return pathStroked[i] != 0;
		}
		// Unset pathStroked: stroke when not filled (or always when neither array set).
		return pathFilled.empty() || !isFilled(i);
	}
	float strokeWidth(size_t i, float fallback = 1.f) const {
		return i < pathStrokeWidths.size() ? pathStrokeWidths[i] : fallback;
	}
	int32_t fillPaint(size_t i) const {
		return i < pathFillPaint.size() ? pathFillPaint[i] : kPaintSolid;
	}
	int32_t strokePaint(size_t i) const {
		return i < pathStrokePaint.size() ? pathStrokePaint[i] : kPaintSolid;
	}
	int32_t fillStyle(size_t i) const {
		return i < pathFillStyle.size() ? pathFillStyle[i] : kFillStyleNone;
	}
	bool isEvenOdd(size_t i) const { return i < pathFillRule.size() && pathFillRule[i] != 0; }
	/** @brief True when this path carries a usable dash pattern. */
	bool isDashed(size_t i) const {
		if (i >= pathDash.size()) {
			return false;
		}
		for (float v : pathDash[i]) {
			if (v > 0.f) {
				return true;
			}
		}
		return false;
	}
	float dashOffset(size_t i) const { return i < pathDashOffset.size() ? pathDashOffset[i] : 0.f; }
	/** @brief Stroke cap: 0 = butt, 1 = square, 2 = round (default butt). */
	uint8_t strokeCap(size_t i) const { return i < pathStrokeCap.size() ? pathStrokeCap[i] : 0; }
	/** @brief Stroke join: 0 = miter, 1 = bevel, 2 = round (default miter). */
	uint8_t strokeJoin(size_t i) const { return i < pathStrokeJoin.size() ? pathStrokeJoin[i] : 0; }
	/** @brief Stroke miter limit (default 4). */
	float miterLimit(size_t i) const {
		return (i < pathMiterLimit.size() && pathMiterLimit[i] > 0.f) ? pathMiterLimit[i] : 4.f;
	}
	/** @brief Climb fillet into travel @p i; @p fallback when the slot is unset. */
	float hopFilletOutMm(size_t i, float fallback) const {
		if (i >= pathFilletOutMm.size() || pathFilletOutMm[i] < 0.f) {
			return fallback;
		}
		return pathFilletOutMm[i];
	}
	/** @brief Descend fillet out of travel @p i; @p fallback when the slot is unset. */
	float hopFilletInMm(size_t i, float fallback) const {
		if (i >= pathFilletInMm.size() || pathFilletInMm[i] < 0.f) {
			return fallback;
		}
		return pathFilletInMm[i];
	}
	void clear() {
		paths.clear();
		pathColors.clear();
		pathFilled.clear();
		pathStroked.clear();
		pathStrokeColors.clear();
		pathStrokeWidths.clear();
		pathFillPaint.clear();
		pathStrokePaint.clear();
		pathFillStyle.clear();
		pathZOffsets.clear();
		pathTravel.clear();
		pathNoPickup.clear();
		pathStampStep.clear();
		pathLiteral.clear();
		pathNoFlip.clear();
		path3d.clear();
		pathFilletOutMm.clear();
		pathFilletInMm.clear();
		pathFillRule.clear();
		pathDash.clear();
		pathDashOffset.clear();
		pathStrokeCap.clear();
		pathStrokeJoin.clear();
		pathMiterLimit.clear();
		pathClipId.clear();
		pathId.clear();
	}
};

} // namespace ecs
} // namespace rigkit
