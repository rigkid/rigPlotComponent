#include "PlotStepRegistry.h"

#include "PlotStepComponents.h"
#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

void PlotStepRegistry::registerDescriptor(PlotStepDescriptor desc) {
	const std::string key = desc.id;
	auto it = m_byId.find(key);
	if (it != m_byId.end()) {
		// Preserve any already-bound runner when metadata re-registers.
		if (!desc.run && it->second.run) {
			desc.run = std::move(it->second.run);
		}
		it->second = std::move(desc);
		return;
	}
	m_order.push_back(key);
	m_byId.emplace(key, std::move(desc));
}

const PlotStepDescriptor* PlotStepRegistry::find(std::string_view id) const {
	auto it = m_byId.find(std::string(id));
	return it != m_byId.end() ? &it->second : nullptr;
}

PlotStepDescriptor* PlotStepRegistry::findMutable(std::string_view id) {
	auto it = m_byId.find(std::string(id));
	return it != m_byId.end() ? &it->second : nullptr;
}

const PlotStepDescriptor* PlotStepRegistry::findForEntity(const entt::registry& reg,
														  entt::entity e) const {
	if (e == entt::null || !reg.valid(e)) {
		return nullptr;
	}
	for (const std::string& id : m_order) {
		auto it = m_byId.find(id);
		if (it != m_byId.end() && it->second.has && it->second.has(reg, e)) {
			return &it->second;
		}
	}
	return nullptr;
}

std::vector<const PlotStepDescriptor*> PlotStepRegistry::all() const {
	std::vector<const PlotStepDescriptor*> out;
	out.reserve(m_order.size());
	for (const std::string& id : m_order) {
		auto it = m_byId.find(id);
		if (it != m_byId.end()) {
			out.push_back(&it->second);
		}
	}
	return out;
}

void registerBuiltinPlotStepTypes(PlotStepRegistry& reg) {
	using namespace ecs;
	reg.registerType<CStepLineMerge>("line_merge", "Merge strokes",
									 "Join strokes whose endpoints sit within tolerance.");
	reg.registerType<CStepLineSort>("line_sort", "Order strokes",
									"Greedy nearest-neighbour ordering to reduce pen-up travel.");
	reg.registerType<CStepSimplify>("simplify", "Simplify",
									"Ramer-Douglas-Peucker simplification on flattened paths.",
									false, true);
	reg.registerType<CStepStrokeDepth>("stroke_depth", "Stroke depth",
									   "Lift Z ramps at stroke start and end.");
	reg.registerType<CStepZWave>("z_wave", "Z Wave",
								 "Modulate tool Z along the stroke (sine / square).", true, true);
	reg.registerType<CStepWave>("wave", "Wave",
								"Displace the stroke sideways: sine / triangle (skew) / noise,\n"
								"with taper in/out.",
								true, true);
	reg.registerType<CStepDash>("dash", "Dash",
								"Split strokes into on/off dashes. Emitter hop lifts the pen.",
								true, true, true);
	reg.registerType<CStepTick>("tick", "Tick", "Short marks across the stroke (default 90 deg).",
								true, true, true);
	reg.registerType<CStepTouchUp>("touch_up", "Touch-up ends",
								   "Split or over-stroke ends so tool-down covers both ends.",
								   false, true);
	reg.registerType<CStepStrokeLift>(
		"stroke_lift", "Stroke Lift",
		"Pen up / down every few mm along the stroke, still covering\n"
		"the whole line. No paint pickup detour.",
		true, false, true);
	reg.registerType<CStepDedupe>("dedupe", "Dedupe strokes",
								  "Drop duplicate segments within tolerance.");
	reg.registerType<CStepFilter>("filter", "Filter strokes",
								  "Drop strokes outside a length band or open/closed filter.", true,
								  false, true);
	reg.registerType<CStepReverse>("reverse", "Reverse all",
								   "Reverse stroke order and/or flip stroke directions.", false,
								   true);
	reg.registerType<CStepSplitAll>("split_all", "Split All",
									"Split every polyline into two-point line segments.");
	reg.registerType<CStepMultipass>("multipass", "Multipass",
									 "Repeat each draw stroke multiple times.");
	reg.registerType<CStepSnap>("snap", "Snap Grid", "Quantize vertices onto a square grid.");
	reg.registerType<CStepLineShuffle>("line_shuffle", "Line Shuffle",
									   "Randomly shuffle stroke order.");
	reg.registerType<CStepTranslate>("translate", "Translate", "Shift all paths by X/Y mm.");
	reg.registerType<CStepScale>("scale", "Scale", "Scale all paths around their centroid.");
	reg.registerType<CStepScaleTo>("scale_to", "Scale To",
								   "Scale all paths to target width and height.");
	reg.registerType<CStepRotate>("rotate", "Rotate", "Rotate all paths around their centroid.");
	reg.registerType<CStepSkew>("skew", "Skew", "Shear all paths around their centroid.");
	reg.registerType<CStepPageRotate>("page_rotate", "Page Rotate",
									  "Rotate all paths by 90 degrees.");
}

PlotStepRegistry& stepRegistry(MEcs& ecs) {
	auto& reg = ecs.hostCtx().emplace<PlotStepRegistry>();
	if (reg.empty()) {
		registerBuiltinPlotStepTypes(reg);
	}
	return reg;
}

const PlotStepRegistry& stepRegistry(const MEcs& ecs) {
	return stepRegistry(const_cast<MEcs&>(ecs));
}

} // namespace plot
} // namespace rigkit
