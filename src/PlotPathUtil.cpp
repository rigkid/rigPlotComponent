#include "PlotPathUtil.h"

#include "CDocToMachine.h"

namespace rigkit {
namespace plot {

ecs::CDocToMachine docToMachineOf(const MEcs& ecs, entt::entity docEntity) {
	ecs::CDocToMachine t;
	const auto& reg = ecs.registry();
	if (docEntity != entt::null && reg.valid(docEntity) &&
		reg.all_of<ecs::CDocToMachine>(docEntity)) {
		t = reg.get<ecs::CDocToMachine>(docEntity);
	}
	return t;
}

ecs::CToolSettings emitToolOf(const MEcs& ecs, entt::entity docEntity,
							  const ecs::CToolSettings& tool) {
	ecs::CToolSettings t = tool;
	const float z = docToMachineOf(ecs, docEntity).originZ;
	t.toolDownZ += z;
	t.toolUpZ += z;
	return t;
}

void applyDocToMachine(ecs::CPaths& paths, const ecs::CDocToMachine& t) {
	if (t.originX == 0.f && t.originY == 0.f) {
		return;
	}
	auto mapPt = [&](glm::vec2& p) { p = t.documentToMachine(p); };
	for (auto& path : paths.paths) {
		for (auto& cmd : path.commands) {
			if (cmd.type == ecs::CPath::Cmd::Close) {
				continue;
			}
			mapPt(cmd.p);
			if (cmd.type == ecs::CPath::Cmd::CubicTo || cmd.type == ecs::CPath::Cmd::QuadTo) {
				mapPt(cmd.c1);
			}
			if (cmd.type == ecs::CPath::Cmd::CubicTo) {
				mapPt(cmd.c2);
			}
		}
	}
}

void copyPathInto(ecs::CPaths& dst, const ecs::CPaths& src, size_t i) {
	dst.paths.push_back(src.paths[i]);
	while (dst.pathTravel.size() < dst.paths.size()) {
		dst.pathTravel.push_back(0);
	}
	dst.pathTravel.back() = src.isTravel(i) ? 1 : 0;
	while (dst.pathNoPickup.size() < dst.paths.size()) {
		dst.pathNoPickup.push_back(0);
	}
	dst.pathNoPickup.back() = src.isNoPickup(i) ? 1 : 0;
	while (dst.pathStampStep.size() < dst.paths.size()) {
		dst.pathStampStep.push_back(-1);
	}
	dst.pathStampStep.back() =
		i < src.pathStampStep.size() ? src.pathStampStep[i] : static_cast<int8_t>(-1);
	while (dst.pathLiteral.size() < dst.paths.size()) {
		dst.pathLiteral.push_back(0);
	}
	dst.pathLiteral.back() = src.isLiteral(i) ? 1 : 0;
	while (dst.pathNoFlip.size() < dst.paths.size()) {
		dst.pathNoFlip.push_back(0);
	}
	dst.pathNoFlip.back() = src.isNoFlip(i) ? 1 : 0;
	if (!src.pathColors.empty()) {
		while (dst.pathColors.size() < dst.paths.size()) {
			dst.pathColors.push_back({});
		}
		dst.pathColors.back() = i < src.pathColors.size() ? src.pathColors[i] : glm::vec4{};
	}
	while (dst.pathZOffsets.size() < dst.paths.size()) {
		dst.pathZOffsets.emplace_back();
	}
	if (i < src.pathZOffsets.size()) {
		dst.pathZOffsets.back() = src.pathZOffsets[i];
	}
	while (dst.path3d.size() < dst.paths.size()) {
		dst.path3d.emplace_back();
	}
	if (i < src.path3d.size()) {
		dst.path3d.back() = src.path3d[i];
	}
	auto copyFillet = [&](std::vector<float>& d, const std::vector<float>& s) {
		if (i >= s.size()) {
			return;
		}
		const size_t di = dst.paths.size() - 1;
		while (d.size() < di) {
			d.push_back(-1.f);
		}
		d.push_back(s[i]);
	};
	copyFillet(dst.pathFilletOutMm, src.pathFilletOutMm);
	copyFillet(dst.pathFilletInMm, src.pathFilletInMm);
}


} // namespace plot
} // namespace rigkit
