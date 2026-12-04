#include "DocPlacement.h"

#include "CAnchor.h"
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CDocToMachine.h"
#include "CPage.h"
#include "Workzone.h"

namespace rigkit {
namespace plot {
namespace {

struct CornerInset {
	float ax = 0.f;
	float ay = 0.f;
};

CornerInset docCornerInset(MEcs& ecs, uint32_t docId) {
	glm::vec2 size{210.f, 297.f};
	ecs::CAnchor origin;
	for (auto e : ecs.view<ecs::CVectorDoc>()) {
		if (ecs.getComponent<ecs::CVectorDoc>(e).docId != docId) {
			continue;
		}
		if (ecs.hasComponent<ecs::CPage>(e)) {
			const auto& page = ecs.getComponent<ecs::CPage>(e);
			size = {page.width, page.height};
		}
		if (ecs.hasComponent<ecs::CAnchor>(e)) {
			origin = ecs.getComponent<ecs::CAnchor>(e);
		}
		break;
	}
	const glm::vec2 off = origin.faceOffsetMm(size) + origin.offset;
	return {off.x, off.y};
}

entt::entity plotDocEntity(MEcs& ecs, uint32_t docId) {
	for (auto e : ecs.view<ecs::CVectorDoc>()) {
		if (ecs.getComponent<ecs::CVectorDoc>(e).docId == docId) {
			return e;
		}
	}
	return entt::null;
}

entt::entity attachedZone(const MEcs& ecs, const std::string& workspaceId) {
	if (workspaceIsUnattached(workspaceId)) {
		return entt::null;
	}
	return findZoneById(ecs, workspaceId);
}

ecs::CDocToMachine readDocToMachine(MEcs& ecs, uint32_t docId) {
	const entt::entity e = plotDocEntity(ecs, docId);
	if (e != entt::null && ecs.hasComponent<ecs::CDocToMachine>(e)) {
		return ecs.getComponent<ecs::CDocToMachine>(e);
	}
	return {};
}

void writeDocToMachine(MEcs& ecs, uint32_t docId, const ecs::CDocToMachine& t) {
	const entt::entity e = plotDocEntity(ecs, docId);
	if (e == entt::null) {
		return;
	}
	ecs.registry().emplace_or_replace<ecs::CDocToMachine>(e, t);
}

glm::vec2 machineCornerFromCache(MEcs& ecs, uint32_t docId) {
	const auto inset = docCornerInset(ecs, docId);
	const auto t = readDocToMachine(ecs, docId);
	return {t.originX + inset.ax, t.originY + inset.ay};
}

void writeMachineOffsetsFromCache(ecs::CVectorDoc& meta, MEcs& ecs) {
	const glm::vec2 corner = machineCornerFromCache(ecs, meta.docId);
	const auto t = readDocToMachine(ecs, meta.docId);
	meta.offsetX = corner.x;
	meta.offsetY = corner.y;
	meta.offsetZ = t.originZ;
}

bool writeZoneOffsetsFromCache(ecs::CVectorDoc& meta, MEcs& ecs) {
	const entt::entity we = attachedZone(ecs, meta.workspaceId);
	if (we == entt::null) {
		return false;
	}
	const auto& board = ecs.getComponent<ecs::CArtboard>(we);
	const glm::vec2 anchor = board.originMm();
	const auto inset = docCornerInset(ecs, meta.docId);
	const auto t = readDocToMachine(ecs, meta.docId);
	meta.offsetX = (t.originX - anchor.x) + inset.ax;
	meta.offsetY = (t.originY - anchor.y) + inset.ay;
	if (ecs.hasComponent<ecs::CArtboardFixture>(we)) {
		const auto& fix = ecs.getComponent<ecs::CArtboardFixture>(we);
		meta.offsetZ = t.originZ - fix.originZ();
	}
	return true;
}

} // namespace

bool syncDocToMachineFromPlacement(ecs::CVectorDoc& meta, MEcs& ecs, uint32_t docId) {
	normalizeDocumentWorkspaceId(meta.workspaceId);
	const auto inset = docCornerInset(ecs, meta.docId);
	ecs::CDocToMachine t = readDocToMachine(ecs, docId);

	entt::entity we = attachedZone(ecs, meta.workspaceId);
	// Canvas is the sheet itself - attaching the document to it would chase its own origin.
	if (we != entt::null && ecs.getComponent<ecs::CArtboard>(we).id == kCanvasZoneId) {
		we = entt::null;
	}
	if (we == entt::null) {
		t.originX = meta.offsetX - inset.ax;
		t.originY = meta.offsetY - inset.ay;
		t.originZ = meta.offsetZ;
	} else {
		const auto& board = ecs.getComponent<ecs::CArtboard>(we);
		const glm::vec2 anchorMach = board.originMm();
		t.originX = anchorMach.x + meta.offsetX - inset.ax;
		t.originY = anchorMach.y + meta.offsetY - inset.ay;
		if (ecs.hasComponent<ecs::CArtboardFixture>(we)) {
			const auto& fix = ecs.getComponent<ecs::CArtboardFixture>(we);
			t.originZ = fix.originZ() + meta.offsetZ;
		}
	}
	writeDocToMachine(ecs, docId, t);

	float pageW = 210.f;
	float pageH = 297.f;
	for (auto e : ecs.view<ecs::CVectorDoc>()) {
		if (ecs.getComponent<ecs::CVectorDoc>(e).docId != docId) {
			continue;
		}
		if (ecs.hasComponent<ecs::CPage>(e)) {
			const auto& page = ecs.getComponent<ecs::CPage>(e);
			pageW = page.width > 1.f ? page.width : pageW;
			pageH = page.height > 1.f ? page.height : pageH;
		}
		break;
	}
	syncCanvasWorkzone(ecs, docId, pageW, pageH);
	return true;
}

bool writePlacementFromDocToMachine(ecs::CVectorDoc& meta, MEcs& ecs) {
	normalizeDocumentWorkspaceId(meta.workspaceId);
	if (workspaceIsUnattached(meta.workspaceId)) {
		writeMachineOffsetsFromCache(meta, ecs);
		return true;
	}
	return writeZoneOffsetsFromCache(meta, ecs);
}

bool syncDocumentsAttachedToZone(MEcs& ecs, const std::string& zoneId) {
	if (workspaceIsUnattached(zoneId)) {
		return false;
	}
	bool any = false;
	for (auto e : ecs.view<ecs::CVectorDoc>()) {
		auto& meta = ecs.getComponent<ecs::CVectorDoc>(e);
		if (meta.workspaceId != zoneId) {
			continue;
		}
		any |= syncDocToMachineFromPlacement(meta, ecs, meta.docId);
	}
	return any;
}

bool syncDocumentsUnderZone(MEcs& ecs, const std::string& zoneId) {
	if (workspaceIsUnattached(zoneId)) {
		return false;
	}
	bool any = syncDocumentsAttachedToZone(ecs, zoneId);
	for (auto e : ecs.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		const auto& board = ecs.getComponent<ecs::CArtboard>(e);
		if (board.parentId != zoneId) {
			continue;
		}
		any |= syncDocumentsUnderZone(ecs, board.id);
	}
	return any;
}

bool reexpressDocumentsAttachedToZone(MEcs& ecs, const std::string& zoneId) {
	if (workspaceIsUnattached(zoneId)) {
		return false;
	}
	bool any = false;
	for (auto e : ecs.view<ecs::CVectorDoc>()) {
		auto& meta = ecs.getComponent<ecs::CVectorDoc>(e);
		if (meta.workspaceId != zoneId) {
			continue;
		}
		any |= writePlacementFromDocToMachine(meta, ecs);
		any |= syncDocToMachineFromPlacement(meta, ecs, meta.docId);
	}
	return any;
}

void assignDocumentWorkzone(ecs::CVectorDoc& meta, MEcs& ecs, uint32_t docId,
							const std::string& zoneId) {
	std::string next = zoneId;
	normalizeDocumentWorkspaceId(next);
	normalizeDocumentWorkspaceId(meta.workspaceId);
	if (meta.workspaceId == next) {
		return;
	}
	syncDocToMachineFromPlacement(meta, ecs, docId);
	meta.workspaceId = next;
	if (workspaceIsUnattached(meta.workspaceId)) {
		writeMachineOffsetsFromCache(meta, ecs);
	} else if (!writeZoneOffsetsFromCache(meta, ecs)) {
		meta.workspaceId.clear();
		writeMachineOffsetsFromCache(meta, ecs);
	}
	syncDocToMachineFromPlacement(meta, ecs, docId);
}

void nudgeDocumentPlacement(ecs::CVectorDoc& meta, MEcs& ecs, uint32_t docId, float deltaDocX,
							float deltaDocY) {
	normalizeDocumentWorkspaceId(meta.workspaceId);
	meta.offsetX += deltaDocX;
	meta.offsetY += deltaDocY;
	syncDocToMachineFromPlacement(meta, ecs, docId);
}

void placeDocOriginAtMachine(ecs::CVectorDoc& meta, MEcs& ecs, glm::vec2 machineMm) {
	normalizeDocumentWorkspaceId(meta.workspaceId);
	const auto inset = docCornerInset(ecs, meta.docId);
	entt::entity we = attachedZone(ecs, meta.workspaceId);
	if (we != entt::null && ecs.getComponent<ecs::CArtboard>(we).id == kCanvasZoneId) {
		we = entt::null;
	}
	if (we == entt::null) {
		meta.offsetX = machineMm.x + inset.ax;
		meta.offsetY = machineMm.y + inset.ay;
	} else {
		const glm::vec2 anchor = ecs.getComponent<ecs::CArtboard>(we).originMm();
		meta.offsetX = machineMm.x - anchor.x + inset.ax;
		meta.offsetY = machineMm.y - anchor.y + inset.ay;
	}
	syncDocToMachineFromPlacement(meta, ecs, meta.docId);
}

void placeDocPlaneAtMachine(ecs::CVectorDoc& meta, MEcs& ecs, float machineZ) {
	normalizeDocumentWorkspaceId(meta.workspaceId);
	entt::entity we = attachedZone(ecs, meta.workspaceId);
	if (we != entt::null && ecs.getComponent<ecs::CArtboard>(we).id == kCanvasZoneId) {
		we = entt::null;
	}
	if (we != entt::null && ecs.hasComponent<ecs::CArtboardFixture>(we)) {
		const auto& fix = ecs.getComponent<ecs::CArtboardFixture>(we);
		meta.offsetZ = machineZ - fix.originZ();
	} else {
		meta.offsetZ = machineZ;
	}
	syncDocToMachineFromPlacement(meta, ecs, meta.docId);
}

void resizeDocumentPage(ecs::CVectorDoc& meta, MEcs& ecs, uint32_t docId, float widthMm,
						float heightMm) {
	normalizeDocumentWorkspaceId(meta.workspaceId);
	syncDocToMachineFromPlacement(meta, ecs, docId);
	const ecs::CDocToMachine kept = readDocToMachine(ecs, docId);
	const entt::entity e = plotDocEntity(ecs, docId);
	if (e == entt::null || !ecs.hasComponent<ecs::CPage>(e)) {
		return;
	}
	auto& page = ecs.getComponent<ecs::CPage>(e);
	page.width = widthMm < 1.f ? 1.f : widthMm;
	page.height = heightMm < 1.f ? 1.f : heightMm;
	placeDocOriginAtMachine(meta, ecs, {kept.originX, kept.originY});
}

void alignDocumentToDatum(ecs::CVectorDoc& meta, MEcs& ecs, uint32_t docId) {
	normalizeDocumentWorkspaceId(meta.workspaceId);
	entt::entity we = attachedZone(ecs, meta.workspaceId);
	if (we != entt::null && ecs.getComponent<ecs::CArtboard>(we).id == kCanvasZoneId) {
		we = entt::null;
	}
	if (we == entt::null) {
		placeDocOriginAtMachine(meta, ecs, {0.f, 0.f});
		return;
	}
	placeDocOriginAtMachine(meta, ecs, ecs.getComponent<ecs::CArtboard>(we).originMm());
	(void)docId;
}

} // namespace plot
} // namespace rigkit
