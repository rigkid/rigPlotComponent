#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace rigkit {
namespace ecs {

/**
 * @brief One stop on a portable gradient - nested type of `rig.paint.gradient`.
 * @details Wire fields `t` / `rgba`. `intensity` is a host extension (HDR
 * authoring; SVG export bakes in linear light, then clamps to sRGB).
 */
struct CGradientStop {
	float t = 0.f;
	glm::vec4 rgba{0.f, 0.f, 0.f, 1.f};
	float intensity = 1.f; ///< Host extension; not on rig.paint.gradient
};

/**
 * @brief Portable gradient paint. Speaks `rig.paint.gradient` (Partial).
 * @details Contract: `kind`, `stops` (`t`/`rgba`), optional `p0`/`p1`.
 * Host extensions: `name`, `interp`, `spread`, `angle`/`center`/`innerRadius`/
 * `outerRadius` (authoring stand-in for `p0`/`p1`). Indices into
 * CPaintLibrary.gradients - not entity refs yet.
 */
struct CGradient {
	enum class Kind : uint8_t { Linear = 0, Radial };
	enum class Interp : uint8_t { RGB = 0, HSV, OkLab };
	enum class Spread : uint8_t { Pad = 0, Repeat, Mirror };

	std::string name = "Gradient"; ///< Host / UI label (rig.meta.named later)
	std::vector<CGradientStop> stops;
	Kind kind = Kind::Linear;
	Interp interp = Interp::RGB;  ///< Host extension
	Spread spread = Spread::Pad;  ///< `rig.paint.gradient` spread (pad / repeat / mirror)
	float angle = 90.f;			  ///< Linear host stand-in for p0/p1, degrees
	glm::vec2 center{0.5f, 0.5f}; ///< Radial host stand-in for p0
	float innerRadius = 0.f;	  ///< Radial host stand-in
	float outerRadius = 1.f;	  ///< Radial host stand-in for p1
};

} // namespace ecs
} // namespace rigkit
