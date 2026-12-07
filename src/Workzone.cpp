#include "Workzone.h"

#include "CAnchor.h"
#include "CDocToMachine.h"
#include "CImages.h"
#include "CStampPreview.h"
#include "CWorkingRaster.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace rigkit {
namespace plot {
namespace {

std::vector<entt::entity> collectRoots(const MEcs& ecs) {
	std::vector<entt::entity> roots;
	const auto& reg = ecs.registry();
	for (auto e : reg.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		if (isRootZone(ecs, reg.get<ecs::CArtboard>(e))) {
			roots.push_back(e);
		}
	}
	std::sort(roots.begin(), roots.end(), [&](entt::entity a, entt::entity b) {
		return reg.get<ecs::CArtboard>(a).sortOrder < reg.get<ecs::CArtboard>(b).sortOrder;
	});
	return roots;
}

} // namespace

entt::entity findZoneById(const MEcs& ecs, const std::string& zoneId) {
	if (zoneId.empty()) {
		return entt::null;
	}
	const auto& reg = ecs.registry();
	for (auto e : reg.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		if (reg.get<ecs::CArtboard>(e).id == zoneId) {
			return e;
		}
	}
	return entt::null;
}

bool isRootZone(const MEcs& ecs, const ecs::CArtboard& board) {
	if (board.parentId.empty()) {
		return true;
	}
	return findZoneById(ecs, board.parentId) == entt::null;
}

std::vector<entt::entity> rootZones(MEcs& ecs) {
	return collectRoots(ecs);
}

std::vector<entt::entity> rootZones(const MEcs& ecs) {
	return collectRoots(ecs);
}

entt::entity firstRootZone(MEcs& ecs) {
	const auto roots = collectRoots(ecs);
	return roots.empty() ? entt::null : roots.front();
}

entt::entity firstRootZone(const MEcs& ecs) {
	const auto roots = collectRoots(ecs);
	return roots.empty() ? entt::null : roots.front();
}

std::string resolveWorkspaceId(const MEcs& ecs, const std::string& workspaceId) {
	if (!workspaceId.empty() && workspaceId != kLegacyWorkspaceId) {
		return workspaceId;
	}
	if (workspaceId == kLegacyWorkspaceId) {
		if (findZoneById(ecs, kLegacyWorkspaceId) != entt::null) {
			return kLegacyWorkspaceId;
		}
	}
	const entt::entity root = firstRootZone(ecs);
	if (root == entt::null) {
		return {};
	}
	return ecs.registry().get<ecs::CArtboard>(root).id;
}

Envelope envelopeFromZone(const ecs::CArtboard& board, const ecs::CArtboardFixture& fixture) {
	Envelope e;
	e.minX = board.pos.x;
	e.minY = board.pos.y;
	e.maxX = board.pos.x + board.size.x;
	e.maxY = board.pos.y + board.size.y;
	e.minZ = fixture.zMin;
	e.maxZ = fixture.zMin + fixture.height;
	return e;
}

Envelope safeEnvelopeFromZone(const ecs::CArtboard& board, const ecs::CArtboardFixture& fixture) {
	Envelope e = envelopeFromZone(board, fixture);
	const auto& m = fixture.margins;
	e.minX += m.left;
	e.maxX -= m.right;
	e.minY += m.bottom;
	e.maxY -= m.top;
	e.minZ += m.floor;
	e.maxZ -= m.ceiling;
	if (e.maxX < e.minX) {
		e.maxX = e.minX;
	}
	if (e.maxY < e.minY) {
		e.maxY = e.minY;
	}
	if (e.maxZ < e.minZ) {
		e.maxZ = e.minZ;
	}
	return e;
}

void applyEnvelopeToZone(ecs::CArtboard& board, ecs::CArtboardFixture& fixture,
						 const Envelope& env) {
	board.pos.x = env.minX;
	board.pos.y = env.minY;
	board.size.x = std::max(1.f, env.maxX - env.minX);
	board.size.y = std::max(1.f, env.maxY - env.minY);
	fixture.zMin = env.minZ;
	fixture.height = std::max(0.f, env.maxZ - env.minZ);
}

bool unionRootEnvelopes(const MEcs& ecs, Envelope& out) {
	const auto roots = collectRoots(ecs);
	if (roots.empty()) {
		return false;
	}
	const auto& reg = ecs.registry();
	out = envelopeFromZone(reg.get<ecs::CArtboard>(roots.front()),
						   reg.get<ecs::CArtboardFixture>(roots.front()));
	for (size_t i = 1; i < roots.size(); ++i) {
		const Envelope e = envelopeFromZone(reg.get<ecs::CArtboard>(roots[i]),
											reg.get<ecs::CArtboardFixture>(roots[i]));
		out.minX = std::min(out.minX, e.minX);
		out.minY = std::min(out.minY, e.minY);
		out.minZ = std::min(out.minZ, e.minZ);
		out.maxX = std::max(out.maxX, e.maxX);
		out.maxY = std::max(out.maxY, e.maxY);
		out.maxZ = std::max(out.maxZ, e.maxZ);
	}
	return true;
}

entt::entity attachedZoneEntity(const MEcs& ecs, const ecs::CVectorDoc& meta) {
	if (meta.workspaceId.empty() || meta.workspaceId == kLegacyWorkspaceId) {
		return entt::null;
	}
	return findZoneById(ecs, meta.workspaceId);
}

Envelope envelopeForDocument(const MEcs& ecs, const ecs::CVectorDoc& meta) {
	if (const entt::entity e = attachedZoneEntity(ecs, meta); e != entt::null) {
		return envelopeFromZone(ecs.registry().get<ecs::CArtboard>(e),
								ecs.registry().get<ecs::CArtboardFixture>(e));
	}
	Envelope env;
	unionRootEnvelopes(ecs, env);
	return env;
}

void defaultRootWorkzone(ecs::CArtboard& board, ecs::CArtboardFixture& fixture,
						 const Envelope& env) {
	board = {};
	fixture = {};
	board.id = "envelope";
	board.parentId.clear();
	board.name = "Machine";
	board.sortOrder = 0;
	board.originAnchor = ecs::CAnchor::kPointBottomLeft;
	fixture.margins.setUniformXy(5.f);
	board.color = {0.31f, 0.71f, 0.86f, 0.18f};
	fixture.originHeight = ecs::CAnchor::kHeightMin;
	applyEnvelopeToZone(board, fixture, env);
	if (board.size.x < 1.f || board.size.y < 1.f) {
		applyEnvelopeToZone(board, fixture, Envelope{});
	}
}

entt::entity ensureRootEnvelope(MEcs& ecs, const Envelope& seed) {
	if (const entt::entity existing = firstRootZone(ecs); existing != entt::null) {
		return existing;
	}
	auto e = ecs.createEntity("workzone-envelope");
	ecs::CArtboard board;
	ecs::CArtboardFixture fixture;
	defaultRootWorkzone(board, fixture, seed);
	writeWorkzone(ecs, e, board, fixture);
	return e;
}

entt::entity syncCanvasWorkzone(MEcs& ecs, uint32_t docId, float pageWMm, float pageHMm) {
	ensureRootEnvelope(ecs);
	const float w = std::max(1.f, pageWMm);
	const float h = std::max(1.f, pageHMm);

	ecs::CDocToMachine xform;
	for (auto e : ecs.view<ecs::CVectorDoc>()) {
		if (ecs.getComponent<ecs::CVectorDoc>(e).docId != docId) {
			continue;
		}
		if (ecs.hasComponent<ecs::CDocToMachine>(e)) {
			xform = ecs.getComponent<ecs::CDocToMachine>(e);
		}
		break;
	}

	std::string parentId;
	if (const entt::entity root = firstRootZone(ecs); root != entt::null) {
		const auto& rootBoard = ecs.getComponent<ecs::CArtboard>(root);
		if (rootBoard.id != kCanvasZoneId) {
			parentId = rootBoard.id;
		}
	}

	entt::entity e = findZoneById(ecs, kCanvasZoneId);
	ecs::CArtboard board;
	ecs::CArtboardFixture fixture;
	if (e != entt::null) {
		board = ecs.getComponent<ecs::CArtboard>(e);
		fixture = ecs.getComponent<ecs::CArtboardFixture>(e);
	} else {
		e = ecs.createEntity("workzone-canvas");
		board.id = kCanvasZoneId;
		board.name = "Canvas";
		board.sortOrder = 1;
		board.originAnchor = ecs::CAnchor::kPointBottomLeft;
		board.color = {0.96f, 0.95f, 0.93f, 0.35f};
		fixture.originHeight = ecs::CAnchor::kHeightMin;
		fixture.margins = {};
		fixture.height = 0.f;
	}
	board.id = kCanvasZoneId;
	board.name = board.name.empty() ? "Canvas" : board.name;
	board.parentId = parentId;
	// Sheet corner, not the page's top cell. A top-left doc anchor used to
	// keep the top fixed, so a shorter page climbed off machine 0.
	board.originAnchor = ecs::CAnchor::kPointBottomLeft;
	board.size = {w, h};
	board.setOriginMm({xform.originX, xform.originY});
	fixture.originHeight = ecs::CAnchor::kHeightMin;
	fixture.height = 0.f;
	// Flat sheet: local 0 is the document plane. Tool up / down add to this.
	fixture.setOriginZ(xform.originZ);
	board.visible = true;
	writeWorkzone(ecs, e, board, fixture);
	return e;
}

bool wouldCreateParentCycle(MEcs& ecs, const std::string& childId, const std::string& parentId) {
	if (parentId.empty()) {
		return false;
	}
	if (childId.empty() || childId == parentId) {
		return true;
	}
	std::string walk = parentId;
	for (int i = 0; i < 64 && !walk.empty(); ++i) {
		if (walk == childId) {
			return true;
		}
		const entt::entity e = findZoneById(ecs, walk);
		if (e == entt::null) {
			return false;
		}
		walk = ecs.getComponent<ecs::CArtboard>(e).parentId;
	}
	return false;
}

void rideZoneImages(MEcs& ecs, const std::string& zoneId, float dx, float dy) {
	if (zoneId.empty() || (dx == 0.f && dy == 0.f)) {
		return;
	}
	for (auto e : ecs.view<ecs::CImages>()) {
		auto& images = ecs.getComponent<ecs::CImages>(e);
		bool movedAny = false;
		for (auto& item : images.items) {
			if (item.zoneId == zoneId) {
				item.pos.x += dx;
				item.pos.y += dy;
				movedAny = true;
			}
		}
		if (!movedAny) {
			continue;
		}
		if (ecs.hasComponent<ecs::CWorkingRaster>(e)) {
			auto& r = ecs.getComponent<ecs::CWorkingRaster>(e);
			r.drawX += dx;
			r.drawY += dy;
			++r.revision;
		}
		if (ecs.hasComponent<ecs::CStampPreview>(e)) {
			auto& p = ecs.getComponent<ecs::CStampPreview>(e);
			p.drawX += dx;
			p.drawY += dy;
		}
	}
}

void rideChildZones(MEcs& ecs, const std::string& parentId, float dx, float dy, float dz,
					int depth) {
	if (depth > 32 || parentId.empty() || (dx == 0.f && dy == 0.f && dz == 0.f)) {
		return;
	}
	for (auto e : ecs.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		auto& board = ecs.getComponent<ecs::CArtboard>(e);
		if (board.parentId != parentId) {
			continue;
		}
		auto& fixture = ecs.getComponent<ecs::CArtboardFixture>(e);
		board.pos.x += dx;
		board.pos.y += dy;
		fixture.zMin += dz;
		for (auto& pos : fixture.positions) {
			pos.x += dx;
			pos.y += dy;
		}
		rideZoneImages(ecs, board.id, dx, dy);
		rideChildZones(ecs, board.id, dx, dy, dz, depth + 1);
	}
}

void alignZoneInParent(ecs::CArtboard& child, ecs::CArtboardFixture& childFix,
					   const ecs::CArtboard& parent, const ecs::CArtboardFixture& parentFix,
					   int axisX, int axisY, int axisZ) {
	if (axisX == -1) {
		child.pos.x = parent.pos.x;
	} else if (axisX == 1) {
		child.pos.x = parent.pos.x + parent.size.x - child.size.x;
	} else if (axisX == 0) {
		child.pos.x = parent.pos.x + (parent.size.x - child.size.x) * 0.5f;
	}
	if (axisY == -1) {
		child.pos.y = parent.pos.y;
	} else if (axisY == 1) {
		child.pos.y = parent.pos.y + parent.size.y - child.size.y;
	} else if (axisY == 0) {
		child.pos.y = parent.pos.y + (parent.size.y - child.size.y) * 0.5f;
	}
	if (axisZ == -1) {
		childFix.zMin = parentFix.zMin;
	} else if (axisZ == 1) {
		childFix.zMin = parentFix.zMin + parentFix.height - childFix.height;
	} else if (axisZ == 0) {
		childFix.zMin = parentFix.zMin + (parentFix.height - childFix.height) * 0.5f;
	}
}

int alignedFaceInParent(const ecs::CArtboard& child, const ecs::CArtboard& parent, float eps) {
	int ax = 99;
	int ay = 99;
	if (std::abs(child.pos.x - parent.pos.x) <= eps) {
		ax = -1;
	} else if (std::abs(child.pos.x - (parent.pos.x + (parent.size.x - child.size.x) * 0.5f)) <=
			   eps) {
		ax = 0;
	} else if (std::abs(child.pos.x - (parent.pos.x + parent.size.x - child.size.x)) <= eps) {
		ax = 1;
	}
	if (std::abs(child.pos.y - parent.pos.y) <= eps) {
		ay = -1;
	} else if (std::abs(child.pos.y - (parent.pos.y + (parent.size.y - child.size.y) * 0.5f)) <=
			   eps) {
		ay = 0;
	} else if (std::abs(child.pos.y - (parent.pos.y + parent.size.y - child.size.y)) <= eps) {
		ay = 1;
	}
	return ecs::CAnchor::pointFromAxes(ax, ay);
}

int alignedHeightInParent(const ecs::CArtboardFixture& child, const ecs::CArtboardFixture& parent,
						  float eps) {
	if (std::abs(child.zMin - parent.zMin) <= eps) {
		return ecs::CAnchor::kHeightMin;
	}
	if (std::abs(child.zMin - (parent.zMin + (parent.height - child.height) * 0.5f)) <= eps) {
		return ecs::CAnchor::kHeightCenter;
	}
	if (std::abs(child.zMin - (parent.zMin + parent.height - child.height)) <= eps) {
		return ecs::CAnchor::kHeightMax;
	}
	return -1;
}

bool zoneOverflowsParent(const ecs::CArtboard& child, const ecs::CArtboardFixture& childFix,
						 const ecs::CArtboard& parent, const ecs::CArtboardFixture& parentFix,
						 float eps) {
	if (child.pos.x < parent.pos.x - eps || child.pos.y < parent.pos.y - eps) {
		return true;
	}
	if (child.pos.x + child.size.x > parent.pos.x + parent.size.x + eps ||
		child.pos.y + child.size.y > parent.pos.y + parent.size.y + eps) {
		return true;
	}
	if (childFix.zMin < parentFix.zMin - eps) {
		return true;
	}
	if (childFix.zMin + childFix.height > parentFix.zMin + parentFix.height + eps) {
		return true;
	}
	return false;
}

std::string zoneOverflowWarning(const ecs::CArtboard& child, const ecs::CArtboardFixture& childFix,
								const ecs::CArtboard& parent,
								const ecs::CArtboardFixture& parentFix, float eps) {
	if (!zoneOverflowsParent(child, childFix, parent, parentFix, eps)) {
		return {};
	}
	const std::string childName = child.name.empty() ? child.id : child.name;
	const std::string parentName = parent.name.empty() ? parent.id : parent.name;
	return childName + " extends outside " + parentName;
}

std::string zoneOverflowWarnings(const MEcs& ecs, float eps) {
	std::ostringstream ss;
	const auto& reg = ecs.registry();
	for (auto e : reg.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		const auto& board = reg.get<ecs::CArtboard>(e);
		if (board.parentId.empty()) {
			continue;
		}
		const entt::entity pe = findZoneById(ecs, board.parentId);
		if (pe == entt::null) {
			continue;
		}
		const std::string w = zoneOverflowWarning(board, reg.get<ecs::CArtboardFixture>(e),
												  reg.get<ecs::CArtboard>(pe),
												  reg.get<ecs::CArtboardFixture>(pe), eps);
		if (w.empty()) {
			continue;
		}
		if (ss.tellp() > 0) {
			ss << '\n';
		}
		ss << w;
	}
	return ss.str();
}

bool workzoneDocumentRect(const MEcs& ecs, entt::entity docEntity, const std::string& zoneId,
						  float& minX, float& minY, float& maxX, float& maxY) {
	if (zoneId.empty() || docEntity == entt::null) {
		return false;
	}
	const entt::entity ze = findZoneById(ecs, zoneId);
	if (ze == entt::null || !ecs.registry().all_of<ecs::CArtboard>(ze)) {
		return false;
	}
	const auto& board = ecs.registry().get<ecs::CArtboard>(ze);
	ecs::CDocToMachine xform{};
	if (ecs.registry().all_of<ecs::CDocToMachine>(docEntity)) {
		xform = ecs.registry().get<ecs::CDocToMachine>(docEntity);
	}
	const glm::vec2 d00 = xform.machineToDocument({board.pos.x, board.pos.y});
	const glm::vec2 d10 = xform.machineToDocument({board.pos.x + board.size.x, board.pos.y});
	const glm::vec2 d11 =
		xform.machineToDocument({board.pos.x + board.size.x, board.pos.y + board.size.y});
	const glm::vec2 d01 = xform.machineToDocument({board.pos.x, board.pos.y + board.size.y});
	minX = std::min(std::min(d00.x, d10.x), std::min(d11.x, d01.x));
	maxX = std::max(std::max(d00.x, d10.x), std::max(d11.x, d01.x));
	minY = std::min(std::min(d00.y, d10.y), std::min(d11.y, d01.y));
	maxY = std::max(std::max(d00.y, d10.y), std::max(d11.y, d01.y));
	return maxX > minX && maxY > minY;
}

} // namespace plot
} // namespace rigkit
