#pragma once

/**
 * @file ToolStampPressure.h
 * @brief Stamp press Z from the die pressure range and load-step mix.
 * @details Tool Down is the zero. Full may go negative (plunge past Tool
 * Down); Max offset is ≥ 0 lift toward Tool Up. Machine sign follows Tool
 * Up vs Tool Down. Path `pathZOffsets` (when set on a stamp) win over the
 * curve so a pressure-test grid can pin each row.
 */

#include <cstddef>
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "CPaths.h"
#include "CStamp.h"
#include "CToolSettings.h"

namespace rigkit {
namespace plot {

/** @brief Preview alpha scale at lightest pressure (stand-in, not measured ink). */
inline constexpr float kStampPressurePreviewFade = 0.35f;

/** @brief 0 = full pressure, 1 = light. Missing mix slots are 0. */
float stampPressureMix(const ecs::CStamp& stamp, int step);

/**
 * @brief Offset toward Tool Up (mm) for a 0..1 mix.
 * @details Full is signed (negative = plunge). Max offset is abs; light end
 * is at least Full. Old negative Max JSON is taken as abs.
 */
float stampLiftMm(const ecs::CStamp& stamp, float mix);

/**
 * @brief Clamp Full / Max offset on @p stamp after edit or JSON load.
 * @details Max offset is abs lift ≥ 0 and ≥ Full (signed).
 */
void clampStampPressure(ecs::CStamp& stamp);

/** @brief Absolute machine Z for a load step from the pressure curve. */
float stampPressZ(const ecs::CToolSettings& tool, int step);

/**
 * @brief Absolute press Z for one stamp path.
 * @details Non-empty `pathZOffsets` supply the lift (first anchor); else the
 * pressure curve for `stampStep`. Non-stamp paths return Tool Down.
 */
float stampPressZForPath(const ecs::CToolSettings& tool, const ecs::CPaths& paths, size_t pi);

/**
 * @brief Gradation opacity faded by pressure mix for on-screen preview.
 * @details Full pressure keeps @p gradationOpacity; lightest multiplies by
 * @ref kStampPressurePreviewFade.
 */
float stampPreviewOpacity(const ecs::CStamp& stamp, int step, float gradationOpacity);

/**
 * @brief Sanitized overstamp makeup for @p stamp (darkest gradient first).
 * @details Drops presses outside `gradation` and empty gradient steps. An
 * empty stored makeup falls back to one gradient per base stamp (the old
 * single-press behaviour), so pre-makeup tools keep printing.
 */
std::vector<std::vector<int>> stampGradientMakeup(const ecs::CStamp& stamp);

/**
 * @brief Combined opacity of one gradient step under multiply-on-white.
 * @details Presses stack as `1 - prod(1 - a_i)` over the base opacities -
 * the same stacking the bed preview uses for co-located presses.
 */
float stampGradientOpacity(const ecs::CStamp& stamp, const std::vector<int>& presses);

/** @brief Combined opacity per gradient step (darkest first). */
std::vector<float> stampGradientOpacities(const ecs::CStamp& stamp);

/**
 * @brief Quantize a stamp centre (mm) so co-located presses share a preview cell.
 * @details 0.01 mm bins - enough to merge overstamp stacks, not neighbouring dies.
 */
uint64_t stampPreviewCellKey(float xMm, float yMm);

/**
 * @brief Running preview density for stacked presses on one cell.
 * @details Starts on white paper and multiplies each press as
 * `paper *= mix(1, ink, a)` - stacks saturate toward the ink (print-like),
 * not toward black and not via alpha-over blow-out on a dark bed.
 */
struct StampPreviewDensity {
	glm::vec3 paper{1.f, 1.f, 1.f};
	int presses = 0;

	void add(float opacity, const glm::vec3& ink);
	/** @brief Opaque multiply result (already composited on white). */
	glm::vec4 color() const;
};

/**
 * @brief Preview colour for @p presses of one ink/opacity stacked on a cell.
 */
glm::vec4 stampPreviewStackedColor(const glm::vec3& ink, float opacity, int presses);

/**
 * @brief Offset toward Tool Up (mm) for an even row of a pressure test grid.
 * @details Used by finders `emitPressureTestGrid`; stays next to the pressure
 * curve so Full / Max math has one owner.
 */
float stampPressureTestLiftMm(const ecs::CStamp& stamp, int row, int rows);

} // namespace plot
} // namespace rigkit
