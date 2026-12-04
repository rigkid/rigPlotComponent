#pragma once

/**
 * @file
 * @brief G-code snippet POD plus its injection mode and trigger enums.
 * @details Data only - which file to run, where it lands, and when it fires.
 * Splicing it into the output stream is a processor.
 */

#include <cstdint>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/// Whether the snippet travels to a zone and back, or runs where the tool stands.
enum class InjectionMode : uint8_t { Detour, Inline };
/// Point in the job where a snippet fires.
enum class InjectionWhen : uint8_t { Interval, AtStart, AtEnd, MidStroke };

/// Where an Interval snippet's fires land along the job.
enum class IntervalFire : uint8_t {
	/// Cut mid-stroke at the exact counted distance.
	SplitStroke = 0,
	/// Dip after every stroke; ignore the counted distance.
	EveryStroke = 1,
	/// Dip at the boundary before a stroke that would exceed the gap.
	/// Over-length strokes still split mid-stroke at the exact distance.
	StrokeEnd = 2,
	/// StrokeEnd, but over-length strokes split at even fractions instead.
	AutoDivide = 3,
};

/// AutoDivide cut scheme on a stroke longer than the gap.
enum class DivideScheme : uint8_t {
	/// Halves, then quarters, then eighths - smallest power of two that fits.
	Binary = 0,
	/// Smallest N equal pieces that each fit the gap.
	Equal = 1,
};

/// Where a detour lands in the target workzone (XY only; Z is Origin Height).
enum class ZoneLanding : uint8_t {
	/// Zone local 0 (Origin anchor XY).
	Origin = 0,
	/// Named fixture position (`positionIndex`).
	Position = 1,
	/// Uniform random XY inside the margin-inset AABB.
	RandomMargin = 2,
};

/**
 * @brief Map a stored Interval fire, or the older betweenStrokes flag.
 * @param hasIntervalFire True when the document wrote `intervalFire`.
 * @param intervalFire Stored enum ordinal when @p hasIntervalFire is set.
 * @param betweenStrokes Legacy flag; true maps to EveryStroke.
 */
inline IntervalFire readIntervalFire(bool hasIntervalFire, int intervalFire, bool betweenStrokes) {
	if (hasIntervalFire) {
		if (intervalFire < 0 || intervalFire > static_cast<int>(IntervalFire::AutoDivide)) {
			return IntervalFire::SplitStroke;
		}
		return static_cast<IntervalFire>(intervalFire);
	}
	return betweenStrokes ? IntervalFire::EveryStroke : IntervalFire::SplitStroke;
}

/**
 * @brief Bed-level G-code snippet action (dip / wipe) - data only.
 * @details One POD: file path + zone target + trigger. No separate rule /
 * resource-entry indirection. Bed-scoped (no CVectorDocRef).
 */
struct CSnippet {
	int sortOrder = 0;
	bool enabled = true;
	std::string name;
	std::string path;
	InjectionMode mode = InjectionMode::Detour;
	InjectionWhen when = InjectionWhen::Interval;
	/// Interval: low end of counted motion (mm) between fires. Equal to max = fixed gap.
	float intervalMinMm = 500.f;
	/// Interval: high end of counted motion (mm) between fires.
	float intervalMaxMm = 500.f;
	std::string zoneId;
	/// XY land mode on the target workzone.
	ZoneLanding zoneLanding = ZoneLanding::Origin;
	/// ZonePosition to land on when `zoneLanding` is Position.
	int positionIndex = 0;
	bool countTravel = false;
	/// Interval: where fires land (mid-stroke, every stroke, lookahead, auto-divide).
	IntervalFire fire = IntervalFire::SplitStroke;
	/// AutoDivide: binary halves/quarters, or equal parts.
	DivideScheme divideScheme = DivideScheme::Binary;
	/** @brief Interval: also fire once before the first path. */
	bool startAtZero = false;
	int loopCount = 1;
	/// MidStroke: optional uniform on length (mm). 0 = use each path's dash.
	float onMmOverride = 0.f;
	/// MidStroke: optional uniform off/gap length (mm). 0 = use each path's dash.
	float offMmOverride = 0.f;

	std::vector<sProp> GetProperties() {
		static constexpr const char* kFireNames[] = {"Mid Stroke", "Every Stroke",
													 "Between Strokes", "Auto Interval"};
		static constexpr const char* kDivideNames[] = {"Halves/Quarters", "Equal Parts"};
		static constexpr const char* kLandingNames[] = {"Origin", "Position", "Random (margins)"};
		return {{0, "Enabled", EPT_BOOL, &enabled},
				{1, "Name", EPT_STRING, &name},
				{2, "Path", EPT_STRING, &path},
				{3, "Interval Min (mm)", EPT_FLOAT, &intervalMinMm},
				{4, "Interval Max (mm)", EPT_FLOAT, &intervalMaxMm},
				{5, "Zone Id", EPT_STRING, &zoneId},
				{6, "Landing", EPT_ENUM, reinterpret_cast<int*>(&zoneLanding), kLandingNames, 3},
				{7, "Position Index", EPT_INT, &positionIndex},
				{8, "Loop Count", EPT_INT, &loopCount},
				{9, "Start at 0", EPT_BOOL, &startAtZero},
				{10, "Count Travel", EPT_BOOL, &countTravel},
				{11, "Fire", EPT_ENUM, reinterpret_cast<int*>(&fire), kFireNames, 4},
				{12, "Divide", EPT_ENUM, reinterpret_cast<int*>(&divideScheme), kDivideNames, 2},
				{13, "On (mm)", EPT_FLOAT, &onMmOverride},
				{14, "Off (mm)", EPT_FLOAT, &offMmOverride}};
	}
};

} // namespace ecs
} // namespace rigkit
