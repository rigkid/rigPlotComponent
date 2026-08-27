#pragma once

/**
 * @file Envelope.h
 * @brief Soft machine work envelope in machine millimetres (data only).
 */

namespace rigkit {
namespace plot {

/**
 * @brief Software work envelope in machine coordinates (mm).
 * @details Not GRBL $130-132 - used to clamp / soft-check outbound paths.
 * Root workzone rect + zMin/height express the same box.
 */
struct Envelope {
	float minX = 0.f;
	float minY = 0.f;
	float minZ = -10.f;
	float maxX = 420.f;
	float maxY = 297.f;
	float maxZ = 40.f;

	float spanX() const { return maxX - minX; }
	float spanY() const { return maxY - minY; }
};

} // namespace plot
} // namespace rigkit
