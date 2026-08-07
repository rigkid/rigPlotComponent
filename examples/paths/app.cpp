#include "app.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "packs/rigComponent/src/rig.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigPlotComponent/src/CPaths.h"
#include "packs/rigPlotComponent/src/CPlotLayer.h"
#include "packs/rigPlotComponent/src/PathFlatten.h"
#include "packs/rigPlotComponent/src/rigPlotComponent.h"
#include "packs/rigSystems/src/rigSystems.h"

void PathsApp::setup() {
	spdlog::info("paths — CPath/CPaths flatten smoke");
	m_engine->setClearColor(0.12f, 0.13f, 0.16f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack(std::make_shared<rigkit::rigComponent>());
	packs->registerPack(std::make_shared<rigkit::rigSystems>());
	packs->registerPack(std::make_shared<rigkit::rigPlotComponent>());
	packs->initAll();
	packs->setupAll();

	auto* ecs = m_engine->getECSManager();
	if (!ecs) {
		return;
	}

	auto layer = ecs->createEntity("layer-demo");
	rigkit::ecs::CPlotLayer meta;
	meta.name = "Demo";
	meta.color = {0.2f, 0.7f, 0.9f, 1.f};
	ecs->addComponent<rigkit::ecs::CPlotLayer>(layer, meta);

	rigkit::ecs::CPath path;
	using Cmd = rigkit::ecs::CPath::Cmd;
	path.commands.push_back({Cmd::MoveTo, {80.f, 400.f}, {}, {}});
	path.commands.push_back({Cmd::CubicTo, {720.f, 400.f}, {240.f, 80.f}, {560.f, 720.f}});
	rigkit::ecs::CPaths bag;
	bag.paths.push_back(std::move(path));
	ecs->addComponent<rigkit::ecs::CPaths>(layer, bag);

	const auto poly = rigkit::plot::flattenPath(bag.paths[0], 0.5f);
	spdlog::info("paths — flattened {} samples", poly.size());

	std::vector<glm::vec3> positions;
	std::vector<uint32_t> indices;
	for (size_t i = 0; i < poly.size(); ++i) {
		positions.emplace_back(poly[i].x, poly[i].y, 0.f);
		if (i + 1 < poly.size()) {
			indices.push_back(static_cast<uint32_t>(i));
			indices.push_back(static_cast<uint32_t>(i + 1));
		}
	}
	rig::makeMesh(*ecs, std::move(positions), std::move(indices), rigkit::ecs::CMesh::Mode::Lines,
				  rig::fill(0.2f, 0.7f, 0.9f), "path-preview");
}
