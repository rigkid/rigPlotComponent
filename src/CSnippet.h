#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

enum class InjectionMode : uint8_t { Detour, Inline };
enum class InjectionWhen : uint8_t { Interval, AtStart, AtEnd };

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
	float intervalMm = 500.f;
	std::string zoneId;
	/// Land on a ZonePosition instead of the zone origin (local 0).
	bool useZonePosition = false;
	/// ZonePosition to land on when `useZonePosition` is set.
	int positionIndex = 0;
	bool countTravel = false;
	bool betweenStrokes = false;
	int loopCount = 1;

	std::vector<sProp> GetProperties() {
		return {{0, "Enabled", EPT_BOOL, &enabled},
				{1, "Name", EPT_STRING, &name},
				{2, "Path", EPT_STRING, &path},
				{3, "Interval (mm)", EPT_FLOAT, &intervalMm},
				{4, "Zone Id", EPT_STRING, &zoneId},
				{5, "Loop Count", EPT_INT, &loopCount}};
	}
};

} // namespace ecs
} // namespace rigkit
