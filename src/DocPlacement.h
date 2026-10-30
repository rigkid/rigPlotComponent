#pragma once

#include <glm/glm.hpp>
#include <string>

#include "CPlotDoc.h"
#include "Workzone.h"
#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

/** @brief Empty or leftover `"machine"` - not a workzone parent. */
inline bool workspaceIsUnattached(const std::string& workspaceId) {
	return workspaceId.empty() || workspaceId == kLegacyWorkspaceId;
}

/** @brief `"machine"` to empty. Does not attach to the first root. */
inline void normalizeDocumentWorkspaceId(std::string& workspaceId) {
	if (workspaceIsUnattached(workspaceId)) {
		workspaceId.clear();
	}
}

/**
 * @brief Fill `CDocToMachine` from Place fields (`CPlotDoc` + `CPage` origin).
 * @details Place is the authority. The cache is emit/canvas convenience only.
 */
bool syncDocToMachineFromPlacement(ecs::CPlotDoc& meta, MEcs& ecs, uint32_t docId);

/** @brief Nudge Place in the active frame (machine mm or zone-local), then sync. */
void nudgeDocumentPlacement(ecs::CPlotDoc& meta, MEcs& ecs, uint32_t docId, float deltaDocX,
							float deltaDocY);

/**
 * @brief Attach/detach a workzone without jumping the paper.
 * @details Empty @p zoneId = unattached machine mm. Does not parent the
 * document to the first root.
 */
void assignDocumentWorkzone(ecs::CPlotDoc& meta, MEcs& ecs, uint32_t docId,
							const std::string& zoneId);

/**
 * @brief Bake current cache origin into Place (attach/detach / origin-cell).
 * @return false when attached to a missing zone (fields untouched).
 */
bool writePlacementFromDocToMachine(ecs::CPlotDoc& meta, MEcs& ecs);

/** @brief Re-derive cache for documents whose Place rides @p zoneId. */
bool syncDocumentsAttachedToZone(MEcs& ecs, const std::string& zoneId);

/**
 * @brief Sync documents on @p zoneId and every descendant workzone.
 * @details After a parent origin/rect ride moves children, each child's
 * attached documents must rebuild `CDocToMachine` from the new zone origin.
 */
bool syncDocumentsUnderZone(MEcs& ecs, const std::string& zoneId);

/**
 * @brief Rewrite zone-local Place so paper stays in machine mm after the zone Origin moves.
 * @details Inverse of riding (`syncDocumentsAttachedToZone`). Origin-cell UI rides
 * attached documents; use this when the sheet must not jump.
 */
bool reexpressDocumentsAttachedToZone(MEcs& ecs, const std::string& zoneId);

/**
 * @brief Set Place so document (0,0) sits at @p machineMm, then sync.
 * @details Keeps the current attach mode. Does not parent to a root zone.
 */
void placeDocOriginAtMachine(ecs::CPlotDoc& meta, MEcs& ecs, glm::vec2 machineMm);

} // namespace plot
} // namespace rigkit
