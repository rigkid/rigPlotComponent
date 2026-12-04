#pragma once

/**
 * @file Workzone.h
 * @brief Workzone queries over `CArtboard` + `CArtboardFixture`.
 * @details A workzone is an artboard that also has a fixture. Roots have no
 * parent. Page artboards (bleed/slug, no fixture) are not workzones.
 */

#include <string>
#include <vector>

#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CVectorDoc.h"
#include "Envelope.h"
#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

/**
 * @brief Leftover id for "no workzone / machine frame".
 * @details Zone `parentId` still maps this to the first root (bed tree).
 * Documents do not: empty / `"machine"` means unattached machine mm, not a
 * child of the envelope.
 */
inline constexpr const char* kLegacyWorkspaceId = "machine";

/** @brief Artwork sheet on the bed - size tracks `CPage`, pose tracks document placement. */
inline constexpr const char* kCanvasZoneId = "canvas";

/** @brief True when the entity has both artboard and fixture. */
inline bool isWorkzone(const MEcs& ecs, entt::entity e) {
	return e != entt::null && ecs.registry().all_of<ecs::CArtboard>(e) &&
		   ecs.registry().all_of<ecs::CArtboardFixture>(e);
}

/** @brief Snapshot of one workzone's two components. */
struct WorkzoneSnap {
	ecs::CArtboard board;
	ecs::CArtboardFixture fixture;
};

inline WorkzoneSnap captureWorkzone(const MEcs& ecs, entt::entity e) {
	return {ecs.registry().get<ecs::CArtboard>(e), ecs.registry().get<ecs::CArtboardFixture>(e)};
}

inline void writeWorkzone(MEcs& ecs, entt::entity e, const ecs::CArtboard& board,
						  const ecs::CArtboardFixture& fixture) {
	auto& reg = ecs.registry();
	reg.emplace_or_replace<ecs::CArtboard>(e, board);
	reg.emplace_or_replace<ecs::CArtboardFixture>(e, fixture);
}

inline void writeWorkzone(MEcs& ecs, entt::entity e, const WorkzoneSnap& snap) {
	writeWorkzone(ecs, e, snap.board, snap.fixture);
}

/** @brief Find a workzone by `CArtboard::id`, or null. Empty id to null. */
entt::entity findZoneById(const MEcs& ecs, const std::string& zoneId);

/** @brief True when @p board has no parent (or the parent entity is missing). */
bool isRootZone(const MEcs& ecs, const ecs::CArtboard& board);

/** @brief Root workzones (empty/missing parent), sorted by sortOrder. */
std::vector<entt::entity> rootZones(MEcs& ecs);
std::vector<entt::entity> rootZones(const MEcs& ecs);

/** @brief First root by sortOrder, or null. */
entt::entity firstRootZone(MEcs& ecs);
entt::entity firstRootZone(const MEcs& ecs);

/**
 * @brief Resolve a **zone** parent id (bed tree), not a document Place.
 * @details Empty or `"machine"` to first root's `id`. Do not call this on
 * `CVectorDoc::workspaceId` - that empty token is unattached machine mm.
 */
std::string resolveWorkspaceId(const MEcs& ecs, const std::string& workspaceId);

/** @brief Envelope box implied by a workzone rect + zMin/height. */
Envelope envelopeFromZone(const ecs::CArtboard& board, const ecs::CArtboardFixture& fixture);

/** @brief Outer envelope shrunk by fixture face margins (safe keep-in volume). */
Envelope safeEnvelopeFromZone(const ecs::CArtboard& board, const ecs::CArtboardFixture& fixture);

/** @brief Write envelope min/max into a workzone's rect and Z span. */
void applyEnvelopeToZone(ecs::CArtboard& board, ecs::CArtboardFixture& fixture,
						 const Envelope& env);

/** @brief Union of all root envelopes. Returns false when there are no roots. */
bool unionRootEnvelopes(const MEcs& ecs, Envelope& out);

/** @brief Envelope of an attached zone, or the union of root envelopes. */
Envelope envelopeForDocument(const MEcs& ecs, const ecs::CVectorDoc& meta);

/** @brief Attached workzone, or null when Place is unattached machine mm. */
entt::entity attachedZoneEntity(const MEcs& ecs, const ecs::CVectorDoc& meta);

/** @brief Default top-level envelope zone (name Machine, id `envelope`). */
void defaultRootWorkzone(ecs::CArtboard& board, ecs::CArtboardFixture& fixture,
						 const Envelope& env = {});

/**
 * @brief Ensure at least one root workzone exists.
 * @details Created from @p seed when missing. Existing roots are left alone.
 */
entt::entity ensureRootEnvelope(MEcs& ecs, const Envelope& seed = {});

/**
 * @brief Keep the Canvas workzone locked to the white artwork sheet.
 * @details Size = page mm. Machine position = document (0,0) on the bed
 * (`CDocToMachine`), including the sheet plane Z. Parent is the Machine root
 * when present. Creates the zone when missing.
 */
entt::entity syncCanvasWorkzone(MEcs& ecs, uint32_t docId, float pageWMm, float pageHMm);

/** @brief True if setting @p childId's parent to @p parentId would cycle. */
bool wouldCreateParentCycle(MEcs& ecs, const std::string& childId, const std::string& parentId);

/**
 * @brief Recursively offset child zones (and their positions) by @p dx/@p dy/@p dz.
 * @details Absolute machine-mm storage - children ride when the parent moves.
 * Also moves any zone-bound `CImages` (and their working raster / stamp preview)
 * riding on each child zone.
 */
void rideChildZones(MEcs& ecs, const std::string& parentId, float dx, float dy, float dz = 0.f,
					int depth = 0);

/**
 * @brief Offset placed images (and their working raster / stamp preview frames)
 * assigned to @p zoneId by (@p dx, @p dy) in document/machine mm.
 * @details Called whenever a workzone translates (drag, panel edit, parent ride,
 * undo) so images placed inside a zone travel with that zone.
 */
void rideZoneImages(MEcs& ecs, const std::string& zoneId, float dx, float dy);

/** @brief Align a child zone's rect inside its parent. Axes: -1 / 0 / +1; 99 = leave. */
void alignZoneInParent(ecs::CArtboard& child, ecs::CArtboardFixture& childFix,
					   const ecs::CArtboard& parent, const ecs::CArtboardFixture& parentFix,
					   int axisX, int axisY, int axisZ = 99);

/** @brief 3×3 face the child currently matches, or -1. */
int alignedFaceInParent(const ecs::CArtboard& child, const ecs::CArtboard& parent,
						float eps = 0.5f);

/** @brief Height cell (0 min / 1 center / 2 max) the child matches, or -1. */
int alignedHeightInParent(const ecs::CArtboardFixture& child, const ecs::CArtboardFixture& parent,
						  float eps = 0.5f);

/** @brief True if child's XY or Z volume sticks out of parent (epsilon mm). */
bool zoneOverflowsParent(const ecs::CArtboard& child, const ecs::CArtboardFixture& childFix,
						 const ecs::CArtboard& parent, const ecs::CArtboardFixture& parentFix,
						 float eps = 0.5f);

/** @brief Warning for one overflowing child, or empty. */
std::string zoneOverflowWarning(const ecs::CArtboard& child, const ecs::CArtboardFixture& childFix,
								const ecs::CArtboard& parent,
								const ecs::CArtboardFixture& parentFix, float eps = 0.5f);

/** @brief All child-overflow warnings, joined with newlines. */
std::string zoneOverflowWarnings(const MEcs& ecs, float eps = 0.5f);

/**
 * @brief Document-space AABB of workzone @p zoneId using @p docEntity's CDocToMachine.
 * @return False when @p zoneId is missing or has zero area.
 */
bool workzoneDocumentRect(const MEcs& ecs, entt::entity docEntity, const std::string& zoneId,
						  float& minX, float& minY, float& maxX, float& maxY);

} // namespace plot
} // namespace rigkit
