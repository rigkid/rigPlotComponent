#include "PreparedBags.h"

#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CFillCache.h"
#include "CFillLibrary.h"
#include "CLayerEffects.h"
#include "CPathGpuCache.h"
#include "CPlotLayer.h"
#include "CPlotPipeline.h"
#include "CSourcePlacement.h"
#include "CVectorDoc.h"
#include "PathFlatten.h"
#include "PlotPathUtil.h"
#include "PlotPipelineRegistry.h"
#include "ToolPresets.h"
#include "Workzone.h"

#include <algorithm>
#include <cmath>
#include <spdlog/spdlog.h>

namespace rigkit {
namespace plot {
namespace {

void transformPoint(glm::vec2& p, const ecs::CSourcePlacement& place) {
	if (place.flipX) {
		p.x = -p.x;
	}
	if (place.flipY) {
		p.y = -p.y;
	}
	p *= place.scale;
	if (std::abs(place.rotateDeg) > 1e-6f) {
		const float rad = glm::radians(place.rotateDeg);
		const float c = std::cos(rad);
		const float s = std::sin(rad);
		p = {p.x * c - p.y * s, p.x * s + p.y * c};
	}
	p.x += place.offsetX;
	p.y += place.offsetY;
}

void applyPlacement(ecs::CPaths& paths, const ecs::CSourcePlacement& place) {
	const bool identity = place.offsetX == 0.f && place.offsetY == 0.f && place.scale == 1.f &&
						  place.rotateDeg == 0.f && !place.flipX && !place.flipY;
	if (identity) {
		return;
	}
	for (auto& path : paths.paths) {
		for (auto& cmd : path.commands) {
			if (cmd.type == ecs::CPath::Cmd::Close) {
				continue;
			}
			transformPoint(cmd.p, place);
			if (cmd.type == ecs::CPath::Cmd::CubicTo || cmd.type == ecs::CPath::Cmd::QuadTo) {
				transformPoint(cmd.c1, place);
			}
			if (cmd.type == ecs::CPath::Cmd::CubicTo) {
				transformPoint(cmd.c2, place);
			}
		}
	}
}

const ecs::FillStyle* pathFillStyleOf(const ecs::CPaths& src, size_t i,
									  const ecs::CFillLibrary* lib) {
	const int32_t idx = src.fillStyle(i);
	if (idx < 0 || !lib || idx >= static_cast<int32_t>(lib->styles.size())) {
		return nullptr;
	}
	return &lib->styles[static_cast<size_t>(idx)];
}

bool keepPathOutline(const ecs::CPaths& src, size_t i, const ecs::CFillLibrary* lib) {
	const auto* style = pathFillStyleOf(src, i, lib);
	return style ? style->keepOutline : true;
}

void appendFillCache(ecs::CPaths& dst, const ecs::CFillCache& cache) {
	for (size_t i = 0; i < cache.paths.paths.size(); ++i) {
		plot::copyPathInto(dst, cache.paths, i);
	}
}

bool fillStyleHasEnabledSteps(const ecs::FillStyle& style) {
	for (const auto& step : style.steps) {
		if (step.enabled && !step.processorId.empty()) {
			return true;
		}
	}
	return false;
}

} // namespace

void markGpuDirtyOnly(entt::registry& reg, entt::entity e) {
	if (e == entt::null || !reg.valid(e)) {
		return;
	}
	if (auto* cache = reg.try_get<ecs::CPathGpuCache>(e)) {
		cache->dirty = true;
	} else {
		reg.emplace<ecs::CPathGpuCache>(e);
	}
}

bool layerNeedsFillRegen(const entt::registry& reg, entt::entity e) {
	if (!reg.all_of<ecs::CPaths>(e)) {
		return false;
	}
	const auto& bag = reg.get<ecs::CPaths>(e);
	bool any = false;
	for (size_t i = 0; i < bag.paths.size(); ++i) {
		if (bag.fillStyle(i) >= 0) {
			any = true;
			break;
		}
	}
	if (!any) {
		if (const auto* cache = reg.try_get<ecs::CFillCache>(e)) {
			return cache->dirty && !cache->paths.empty();
		}
		return false;
	}
	const auto* cache = reg.try_get<ecs::CFillCache>(e);
	return !cache || cache->dirty;
}

int regenerateLayerFills(MEcs& ecs, entt::entity layer, const ecs::CFillLibrary& lib,
						 entt::entity docEntity, const ecs::CToolSettings& docTool) {
	if (layer == entt::null || !ecs.registry().valid(layer) ||
		!ecs.hasComponent<ecs::CPaths>(layer)) {
		return 0;
	}
	const auto emitTool = plot::resolveLayerEmitTool(ecs, docEntity, layer, docTool);
	const bool backToBack = emitTool.backToBack;
	float flattenTol = 0.25f;
	if (const auto* meta = ecs.registry().try_get<ecs::CVectorDoc>(docEntity)) {
		flattenTol = std::clamp(meta->flattenTolMm, 0.001f, 5.f);
	}
	auto& bag = ecs.getComponent<ecs::CPaths>(layer);
	ecs::CFillCache cache;
	cache.dirty = false;
	for (size_t i = 0; i < bag.paths.size(); ++i) {
		const int32_t idx = bag.fillStyle(i);
		if (idx < 0 || idx >= static_cast<int32_t>(lib.styles.size())) {
			continue;
		}
		const auto& style = lib.styles[static_cast<size_t>(idx)];
		ecs::CPaths generated;
		auto& pipeReg = plot::pipelineRegistry(ecs);
		if (!pipeReg.appendShapeFill) {
			spdlog::warn("[VectorDoc] appendShapeFill unavailable - register rigPlotGenerators");
			continue;
		}
		pipeReg.appendShapeFill(generated, bag.paths[i], style, bag.isEvenOdd(i), backToBack,
								  flattenTol);
		if (fillStyleHasEnabledSteps(style)) {
			if (!pipeReg.runPipeline) {
				spdlog::warn("[VectorDoc] runPipeline unavailable - register rigPlotProcessors");
			} else {
				ecs::CPlotPipeline pipe;
				pipe.steps = style.steps;
				pipeReg.runPipeline(generated, pipe, emitTool, flattenTol);
			}
		}
		if (style.clipToOutline) {
			if (!pipeReg.clipPathsToShape) {
				spdlog::warn("[VectorDoc] clipPathsToShape unavailable - register "
							 "rigPlotGenerators");
			} else {
				pipeReg.clipPathsToShape(generated, bag.paths[i], bag.isEvenOdd(i), flattenTol,
										   style.clipOffsetOutsideMm, style.clipOffsetInsideMm);
			}
		}
		glm::vec4 col{0.2f, 0.2f, 0.2f, 1.f};
		if (i < bag.pathColors.size()) {
			col = bag.pathColors[i];
		}
		const int before = static_cast<int>(cache.paths.paths.size());
		for (size_t p = 0; p < generated.paths.size(); ++p) {
			plot::copyPathInto(cache.paths, generated, p);
		}
		for (size_t p = static_cast<size_t>(before); p < cache.paths.paths.size(); ++p) {
			while (cache.paths.pathColors.size() < p) {
				cache.paths.pathColors.push_back(col);
			}
			if (p < cache.paths.pathColors.size()) {
				cache.paths.pathColors[p] = col;
			} else {
				cache.paths.pathColors.push_back(col);
			}
		}
	}
	const int n = static_cast<int>(cache.paths.paths.size());
	ecs.registry().emplace_or_replace<ecs::CFillCache>(layer, std::move(cache));
	ecs::markPathGpuCacheDirty(ecs.registry(), layer);
	return n;
}

namespace {

/**
 * @brief Copy path @p i into @p dst, one path per contour.
 * @details Toolpath prep treats a path as one continuous stroke: the order
 * reverse, the interval split, and the emitter all flatten with
 * path::flattenPath, which concatenates subpaths - so a compound path (many
 * MoveTo, e.g. one SVG path element holding every stroke of a colour) comes
 * back with each pen-up gap redrawn pen-down. Exploding here, before the
 * pipeline runs, keeps every downstream stage per-stroke. Travels, literal
 * snippet bodies, and authored 3D paths copy through whole - their command
 * stream is already real motion. Z offsets slice per contour anchor count;
 * lead fillets stay on the outer ends (fillet-in first, fillet-out last).
 */
void copyPathContoursInto(ecs::CPaths& dst, const ecs::CPaths& src, size_t i) {
	const auto& cmds = src.paths[i].commands;
	size_t contours = 0;
	for (const auto& cmd : cmds) {
		if (cmd.type == ecs::CPath::Cmd::MoveTo) {
			++contours;
		}
	}
	if (contours <= 1 || src.isTravel(i) || src.isLiteral(i) || src.hasPath3d(i)) {
		plot::copyPathInto(dst, src, i);
		return;
	}

	const std::vector<float>* zSrc = (i < src.pathZOffsets.size() && !src.pathZOffsets[i].empty())
										 ? &src.pathZOffsets[i]
										 : nullptr;
	size_t anchorBase = 0;
	size_t c = 0;
	while (c < cmds.size()) {
		size_t end = c + 1;
		while (end < cmds.size() && cmds[end].type != ecs::CPath::Cmd::MoveTo) {
			++end;
		}
		size_t anchors = 0;
		for (size_t k = c; k < end; ++k) {
			if (cmds[k].type != ecs::CPath::Cmd::Close) {
				++anchors;
			}
		}
		plot::copyPathInto(dst, src, i);
		auto& sub = dst.paths.back();
		sub.commands.assign(cmds.begin() + static_cast<std::ptrdiff_t>(c),
							cmds.begin() + static_cast<std::ptrdiff_t>(end));
		auto& z = dst.pathZOffsets.back();
		z.clear();
		if (zSrc && anchorBase + anchors <= zSrc->size()) {
			z.assign(zSrc->begin() + static_cast<std::ptrdiff_t>(anchorBase),
					 zSrc->begin() + static_cast<std::ptrdiff_t>(anchorBase + anchors));
		}
		if (c != 0 && dst.pathFilletInMm.size() == dst.paths.size()) {
			dst.pathFilletInMm.back() = -1.f;
		}
		if (end < cmds.size() && dst.pathFilletOutMm.size() == dst.paths.size()) {
			dst.pathFilletOutMm.back() = -1.f;
		}
		anchorBase += anchors;
		c = end;
	}
}

} // namespace

int regenerateDirtyLayerFills(MEcs& ecs, uint32_t docId, entt::entity docEntity,
							  const ecs::CFillLibrary& lib, const ecs::CToolSettings& docTool) {
	int n = 0;
	auto& reg = ecs.registry();
	for (auto e : reg.view<ecs::CVectorDocRef, ecs::CPaths, ecs::CPlotLayer>()) {
		if (reg.get<ecs::CVectorDocRef>(e).docId != docId) {
			continue;
		}
		if (!layerNeedsFillRegen(reg, e)) {
			continue;
		}
		n += regenerateLayerFills(ecs, e, lib, docEntity, docTool);
	}
	return n;
}

ecs::CToolSettings resolveLayerEmitTool(const MEcs& ecs, entt::entity docEntity,
										entt::entity layerEntity,
										const ecs::CToolSettings& docTool) {
	const auto& reg = ecs.registry();
	ecs::CToolSettings raw = docTool;
	if (layerEntity != entt::null && reg.valid(layerEntity) &&
		reg.all_of<ecs::CToolSettings>(layerEntity)) {
		raw = reg.get<ecs::CToolSettings>(layerEntity);
	} else if (layerEntity != entt::null && reg.valid(layerEntity) &&
			   reg.all_of<ecs::CPlotLayer>(layerEntity)) {
		const auto& layer = reg.get<ecs::CPlotLayer>(layerEntity);
		if (!layer.toolPreset.empty()) {
			ecs::CToolSettings loaded;
			if (plot::ToolPresets::loadPreset(loaded, layer.toolPreset)) {
				raw = loaded;
			}
		}
	}
	return plot::emitToolOf(ecs, docEntity, raw);
}

bool layerIsWanted(entt::entity e, const std::vector<entt::entity>* only) {
	if (!only) {
		return true;
	}
	for (auto want : *only) {
		if (want == e) {
			return true;
		}
	}
	return false;
}

namespace {

void collectLayerEffectZones(const MEcs& ecs, entt::entity docEntity,
							 std::vector<LayerEffectZone>& out) {
	out.clear();
	const auto& reg = ecs.registry();
	for (auto e : reg.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		const auto& board = reg.get<ecs::CArtboard>(e);
		if (board.id.empty()) {
			continue;
		}
		float minX = 0.f;
		float minY = 0.f;
		float maxX = 0.f;
		float maxY = 0.f;
		if (!workzoneDocumentRect(ecs, docEntity, board.id, minX, minY, maxX, maxY)) {
			continue;
		}
		LayerEffectZone z;
		z.id = board.id;
		z.minX = minX;
		z.minY = minY;
		z.maxX = maxX;
		z.maxY = maxY;
		out.push_back(z);
	}
}

} // namespace

std::vector<PreparedBag> buildPreparedBags(const MEcs& ecs, uint32_t docId, entt::entity docEntity,
										   const ecs::CSourcePlacement& place,
										   const ecs::CToolSettings& docTool,
										   bool visibleLayersOnly,
										   const std::vector<entt::entity>* onlyLayers,
										   float flattenTolMm) {
	ecs::CPlotPipeline pipe;
	const auto& reg = ecs.registry();
	if (docEntity != entt::null && reg.valid(docEntity) &&
		reg.all_of<ecs::CPlotPipeline>(docEntity)) {
		pipe = reg.get<ecs::CPlotPipeline>(docEntity);
	}

	std::vector<plot::LayerEffectZone> zones;
	collectLayerEffectZones(ecs, docEntity, zones);

	std::vector<PreparedBag> bags;
	std::vector<entt::entity> layerOrder;
	layerOrder.reserve(16);
	for (auto e : reg.view<ecs::CVectorDocRef, ecs::CPaths, ecs::CPlotLayer>()) {
		const auto& ref = reg.get<ecs::CVectorDocRef>(e);
		if (ref.docId != docId) {
			continue;
		}
		layerOrder.push_back(e);
	}
	std::sort(layerOrder.begin(), layerOrder.end(), [&](entt::entity a, entt::entity b) {
		return reg.get<ecs::CPlotLayer>(a).index < reg.get<ecs::CPlotLayer>(b).index;
	});
	const ecs::CFillLibrary* fillLib = nullptr;
	if (docEntity != entt::null && reg.valid(docEntity) &&
		reg.all_of<ecs::CFillLibrary>(docEntity)) {
		fillLib = &reg.get<ecs::CFillLibrary>(docEntity);
	}
	for (auto e : layerOrder) {
		if (!layerIsWanted(e, onlyLayers)) {
			continue;
		}
		const auto& layer = reg.get<ecs::CPlotLayer>(e);
		if (!onlyLayers && visibleLayersOnly && !layer.visible) {
			continue;
		}
		PreparedBag bag;
		bag.emitTool = resolveLayerEmitTool(ecs, docEntity, e, docTool);
		bag.layerName = layer.name;
		bag.padZoneId = layer.padZoneId;
		bag.pauseBefore = layer.pauseBefore;
		const auto& src = reg.get<ecs::CPaths>(e);
		for (size_t i = 0; i < src.paths.size(); ++i) {
			if (keepPathOutline(src, i, fillLib)) {
				copyPathContoursInto(bag.paths, src, i);
			}
		}
		if (reg.all_of<ecs::CFillCache>(e)) {
			appendFillCache(bag.paths, reg.get<ecs::CFillCache>(e));
		}
		applyPlacement(bag.paths, place);
		const auto& pipeReg = plot::pipelineRegistry(ecs);
		if (!pipeReg.runPipeline) {
			spdlog::warn("[VectorDoc] runPipeline unavailable - register rigPlotProcessors");
		} else {
			pipeReg.runPipeline(bag.paths, pipe, bag.emitTool, flattenTolMm);
		}
		ecs::CLayerEffects fx;
		if (reg.all_of<ecs::CLayerEffects>(e)) {
			fx = reg.get<ecs::CLayerEffects>(e);
		}
		if (!pipeReg.runLayerEffects) {
			spdlog::warn("[VectorDoc] runLayerEffects unavailable - register rigPlotProcessors");
		} else {
			pipeReg.runLayerEffects(bag.paths, fx, zones, nullptr, flattenTolMm);
		}
		// Clean Outline: one extra outline pass after the whole fill. Appended
		// after the pipeline and layer effects so sorting cannot pull it back
		// into the fill and nothing modulates it - flat at Tool Down Z, with
		// pathNoPickup so interval pickups run it on the leftover paint.
		ecs::CPaths clean;
		for (size_t i = 0; i < src.paths.size(); ++i) {
			const auto* style = pathFillStyleOf(src, i, fillLib);
			if (style && style->keepOutline && style->cleanOutline) {
				copyPathContoursInto(clean, src, i);
			}
		}
		if (!clean.paths.empty()) {
			applyPlacement(clean, place);
			for (size_t i = 0; i < clean.paths.size(); ++i) {
				plot::copyPathInto(bag.paths, clean, i);
				bag.paths.pathZOffsets.back().clear();
				while (bag.paths.pathNoPickup.size() < bag.paths.paths.size()) {
					bag.paths.pathNoPickup.push_back(0);
				}
				bag.paths.pathNoPickup.back() = 1;
			}
		}
		bags.push_back(std::move(bag));
	}
	return bags;
}

ecs::CPaths mergePreparedBags(const std::vector<PreparedBag>& bags) {
	ecs::CPaths prepared;
	for (const auto& bag : bags) {
		for (size_t i = 0; i < bag.paths.paths.size(); ++i) {
			plot::copyPathInto(prepared, bag.paths, i);
		}
	}
	return prepared;
}

} // namespace plot
} // namespace rigkit
