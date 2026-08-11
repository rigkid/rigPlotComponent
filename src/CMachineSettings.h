#pragma once

#include <string>
#include <vector>
#include "MachinePrefs.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Document-scoped machine snapshot — data only.
 * @details Portable geometry the document was authored for (envelope, artwork
 * origin/corner, Z sign). Serial port and baud stay host-local in MachinePrefs.
 * `presetName` tracks the last loaded/saved machine preset stem.
 */
struct CMachineSettings {
	std::string presetName;
	plot::Envelope envelope;
	plot::ArtworkZone artwork;
	float signZ = 1.f; ///< XY signs derive from artwork.corner

	std::vector<sProp> GetProperties() {
		static const char* const kOriginCorners[] = {"Top Left", "Top Right", "Bottom Left",
													 "Bottom Right"};
		return {{0, "Preset Name", EPT_STRING, &presetName},
				{1, "Min X", EPT_FLOAT, &envelope.minX},
				{2, "Min Y", EPT_FLOAT, &envelope.minY},
				{3, "Min Z", EPT_FLOAT, &envelope.minZ},
				{4, "Max X", EPT_FLOAT, &envelope.maxX},
				{5, "Max Y", EPT_FLOAT, &envelope.maxY},
				{6, "Max Z", EPT_FLOAT, &envelope.maxZ},
				{7, "Origin X", EPT_FLOAT, &artwork.originX},
				{8, "Origin Y", EPT_FLOAT, &artwork.originY},
				{9, "Origin Corner", EPT_ENUM, &artwork.corner, kOriginCorners, 4},
				{10, "Sign Z", EPT_FLOAT, &signZ}};
	}
};

} // namespace ecs
} // namespace rigkit
