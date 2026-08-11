#pragma once

#include <entt/entt.hpp>
#include <string>
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CArtboardPage.h"
#include "CMachineZone.h"
#include "CPlotDoc.h"

namespace rigkit {
namespace plot {

/**
 * @brief Write composed artboard components from a flattened zone POD.
 * @details Also keeps `CMachineZone` on the entity, which UI call sites read.
 * Call after any zone edit that touched the flattened struct.
 */
inline void syncZoneComponents(entt::registry& reg, entt::entity e, const ecs::CMachineZone& z) {
	reg.emplace_or_replace<ecs::CMachineZone>(e, z);
	reg.emplace_or_replace<ecs::CArtboard>(e, z.toArtboard());
	reg.emplace_or_replace<ecs::CArtboardFixture>(e, z.toFixture());
}

/** @brief Rebuild the flattened `CMachineZone` from composed components (if both present). */
inline bool syncZoneFromComponents(entt::registry& reg, entt::entity e) {
	if (!reg.all_of<ecs::CArtboard, ecs::CArtboardFixture>(e)) {
		return false;
	}
	const auto& a = reg.get<ecs::CArtboard>(e);
	const auto& f = reg.get<ecs::CArtboardFixture>(e);
	reg.emplace_or_replace<ecs::CMachineZone>(e, ecs::CMachineZone::fromComponents(a, f));
	return true;
}

/**
 * @brief Ensure the doc entity has a page artboard mirroring `CPlotDoc` size/insets.
 * @details A document whose file carried no artboard block gets one built from
 * the doc's own size and margins.
 */
inline void ensurePageArtboard(entt::registry& reg, entt::entity docEntity, ecs::CPlotDoc& doc) {
	ecs::CArtboard board;
	if (reg.all_of<ecs::CArtboard>(docEntity) && !reg.all_of<ecs::CArtboardFixture>(docEntity)) {
		board = reg.get<ecs::CArtboard>(docEntity);
	} else {
		board.id = doc.workspaceId.empty() ? ("doc-" + std::to_string(doc.docId)) : doc.workspaceId;
		board.name = doc.name.empty() ? "Artboard 1" : doc.name;
		board.pos = {0.f, 0.f};
		board.size = doc.sizeMM;
		board.originCorner = doc.originCorner;
		board.margins = doc.margins;
		board.color = {1.f, 1.f, 1.f, 1.f};
	}
	board.size = doc.sizeMM;
	board.margins = doc.margins;
	if (board.name.empty()) {
		board.name = "Artboard 1";
	}
	if (board.id.empty()) {
		board.id = "doc-" + std::to_string(doc.docId);
	}

	ecs::CArtboardPage page;
	if (reg.all_of<ecs::CArtboardPage>(docEntity)) {
		page = reg.get<ecs::CArtboardPage>(docEntity);
	}
	page.bleed = doc.bleed;
	page.slug = doc.slug;

	reg.emplace_or_replace<ecs::CArtboard>(docEntity, std::move(board));
	reg.emplace_or_replace<ecs::CArtboardPage>(docEntity, std::move(page));
}

/** @brief Push page artboard size/insets back into `CPlotDoc` mirrors. */
inline void mirrorPageArtboardToDoc(entt::registry& reg, entt::entity docEntity, ecs::CPlotDoc& doc) {
	if (!reg.all_of<ecs::CArtboard>(docEntity)) {
		return;
	}
	const auto& a = reg.get<ecs::CArtboard>(docEntity);
	if (reg.all_of<ecs::CArtboardFixture>(docEntity)) {
		return; // fixture board, not the page
	}
	doc.sizeMM = a.size;
	doc.margins = a.margins;
	if (reg.all_of<ecs::CArtboardPage>(docEntity)) {
		const auto& p = reg.get<ecs::CArtboardPage>(docEntity);
		doc.bleed = p.bleed;
		doc.slug = p.slug;
	}
}

} // namespace plot
} // namespace rigkit
