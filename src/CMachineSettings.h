#pragma once

#include <string>
#include <vector>
#include "MachinePrefs.h"
#include "OriginAnchor.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Document-scoped machine snapshot — data only.
 * @details Portable geometry the document was authored for (envelope, artwork
 * origin cell). Serial port and baud stay host-local in MachinePrefs.
 * `presetName` tracks the last loaded/saved machine preset stem.
 */
struct CMachineSettings {
	std::string presetName;
	plot::Envelope envelope;
	plot::ArtworkZone artwork;

	std::vector<sProp> GetProperties() {
		return {{0, "Preset Name", EPT_STRING, &presetName},
				{1, "Min X", EPT_FLOAT, &envelope.minX},
				{2, "Min Y", EPT_FLOAT, &envelope.minY},
				{3, "Min Z", EPT_FLOAT, &envelope.minZ},
				{4, "Max X", EPT_FLOAT, &envelope.maxX},
				{5, "Max Y", EPT_FLOAT, &envelope.maxY},
				{6, "Max Z", EPT_FLOAT, &envelope.maxZ},
				{7, "Origin X", EPT_FLOAT, &artwork.originX},
				{8, "Origin Y", EPT_FLOAT, &artwork.originY},
				{9, "Origin Cell", EPT_INT, &artwork.originAnchor, plot::kOriginAnchorLabels,
				 plot::kOriginAnchorCount},
				{10, "Origin Height", EPT_INT, &artwork.originHeight,
				 plot::kOriginAnchorHeightLabels, plot::kOriginAnchorHeightCount}};
	}
};

} // namespace ecs
} // namespace rigkit
