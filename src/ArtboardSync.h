#pragma once

#include <entt/entt.hpp>
#include <string>
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CArtboardPage.h"
#include "CMachineZone.h"
#include "CPage.h"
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

/** @brief Copy Contract page fields onto the plot-doc runtime mirrors. */
inline void applyPageToDoc(const ecs::CPage& layout, ecs::CPlotDoc& doc) {
	doc.sizeMM = {layout.width, layout.height};
	doc.margins = {layout.marginTop, layout.marginRight, layout.marginBottom, layout.marginLeft};
	doc.bleed = {layout.bleedTop, layout.bleedRight, layout.bleedBottom, layout.bleedLeft};
	doc.slug = {layout.slugTop, layout.slugRight, layout.slugBottom, layout.slugLeft};
	doc.originAnchor = layout.originAnchor;
}

/**
 * @brief Push `CPlotDoc` page mirrors onto the artboard + `CPage` (`rig.layout.page`).
 * @details Plotter UI edits `CPlotDoc`. Call this before save so the Contract
 * page matches. On load of a file that already carried `CPage` and no legacy
 * page fields on `x.rigkit.plot_doc`, call `applyPageToDoc` first.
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
		board.originAnchor = doc.originAnchor;
		board.margins = doc.margins;
		board.color = {1.f, 1.f, 1.f, 1.f};
	}
	board.size = doc.sizeMM;
	board.margins = doc.margins;
	board.originAnchor = doc.originAnchor;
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

	ecs::CPage layout;
	if (reg.all_of<ecs::CPage>(docEntity)) {
		layout = reg.get<ecs::CPage>(docEntity);
	}
	layout.index = 0;
	layout.unit = "mm";
	layout.width = board.size.x;
	layout.height = board.size.y;
	layout.marginTop = board.margins.top;
	layout.marginRight = board.margins.right;
	layout.marginBottom = board.margins.bottom;
	layout.marginLeft = board.margins.left;
	layout.bleedTop = page.bleed.top;
	layout.bleedRight = page.bleed.right;
	layout.bleedBottom = page.bleed.bottom;
	layout.bleedLeft = page.bleed.left;
	layout.slugTop = page.slug.top;
	layout.slugRight = page.slug.right;
	layout.slugBottom = page.slug.bottom;
	layout.slugLeft = page.slug.left;
	layout.originAnchor = board.originAnchor;
	if (layout.name.empty() || layout.name == "Page") {
		layout.name = board.name;
	}

	reg.emplace_or_replace<ecs::CArtboard>(docEntity, std::move(board));
	reg.emplace_or_replace<ecs::CArtboardPage>(docEntity, std::move(page));
	reg.emplace_or_replace<ecs::CPage>(docEntity, std::move(layout));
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
	doc.originAnchor = a.originAnchor;
	if (reg.all_of<ecs::CArtboardPage>(docEntity)) {
		const auto& p = reg.get<ecs::CArtboardPage>(docEntity);
		doc.bleed = p.bleed;
		doc.slug = p.slug;
	}
}

} // namespace plot
} // namespace rigkit
