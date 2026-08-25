#pragma once

/**
 * @file
 * @brief G-code snippet POD plus its injection mode and trigger enums.
 * @details Data only — which file to run, where it lands, and when it fires.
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

/**
 * @brief Bed-level G-code snippet action (dip / wipe) — data only.
 * @details One POD: file path + zone target + trigger. No separate rule /
 * resource-entry indirection. Bed-scoped (no CPlotDocRef).
 */
struct CSnippet {
	int sortOrder = 0;
	bool enabled = true;
	std::string name;
	std::string path;
	InjectionMode mode = InjectionMode::Detour;
	InjectionWhen when = InjectionWhen::Interval;
	/// Interval: millimetres of counted motion between fires. 0 = every paint stroke.
	float intervalMm = 500.f;
	std::string zoneId;
	/// Land on a ZonePosition instead of the zone origin (local 0).
	bool useZonePosition = false;
	/// ZonePosition to land on when `useZonePosition` is set.
	int positionIndex = 0;
	bool countTravel = false;
	/** @brief Interval: fire at the next stroke end after intervalMm, not every stroke. */
	bool betweenStrokes = false;
	/** @brief Interval: also fire once before the first path. */
	bool startAtZero = false;
	int loopCount = 1;
	/// MidStroke: optional uniform on length (mm). 0 = use each path's dash.
	float onMmOverride = 0.f;
	/// MidStroke: optional uniform off/gap length (mm). 0 = use each path's dash.
	float offMmOverride = 0.f;

	std::vector<sProp> GetProperties() {
		return {{0, "Enabled", EPT_BOOL, &enabled},
				{1, "Name", EPT_STRING, &name},
				{2, "Path", EPT_STRING, &path},
				{3, "Interval (mm)", EPT_FLOAT, &intervalMm},
				{4, "Zone Id", EPT_STRING, &zoneId},
				{5, "Loop Count", EPT_INT, &loopCount},
				{6, "Start at 0", EPT_BOOL, &startAtZero},
				{7, "On (mm)", EPT_FLOAT, &onMmOverride},
				{8, "Off (mm)", EPT_FLOAT, &offMmOverride}};
	}
};

} // namespace ecs
} // namespace rigkit
