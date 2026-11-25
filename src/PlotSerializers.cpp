#include "PlotSerializers.h"

#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CBed.h"
#include "CBorderSettings.h"
#include "CBrush.h"
#include "CCode.h"
#include "CCompositePass.h"
#include "CCropmarkSettings.h"
#include "CDocToMachine.h"
#include "CFillLibrary.h"
#include "CFinderSettings.h"
#include "CGridSettings.h"
#include "CImages.h"
#include "CImportOptions.h"
#include "CLayerEffects.h"
#include "CPaintLibrary.h"
#include "CPathEditSelection.h"
#include "CPaths.h"
#include "CPlotDoc.h"
#include "CPlotLayer.h"
#include "CPlotPipeline.h"
#include "CResourceLibrary.h"
#include "CSnippet.h"
#include "CSourcePlacement.h"
#include "CStampPreview.h"
#include "CTexts.h"
#include "CToolPaint.h"
#include "CToolSettings.h"
#include "CToolpath3DPreview.h"
#include "CToolpathStats.h"
#include "CWorkingRaster.h"
#include "ComponentSerializerRegistry.h"
#include "FaceInsets.h"
#include "FillStyleIo.h"
#include "LengthUnit.h"
#include "MachineAxesIo.h"
#include "OriginAnchor.h"
#include "ToolSettingsIo.h"
#include "core/TypeJson.h"
#include "core/json.h"

#include <functional>
#include <string>

namespace rigkit {
namespace plot {
namespace {

using project::ComponentSerializer;
using project::ComponentSerializerRegistry;
using project::ordered_json;

const char* cmdName(ecs::CPath::Cmd c) {
	switch (c) {
	case ecs::CPath::Cmd::MoveTo:
		return "M";
	case ecs::CPath::Cmd::LineTo:
		return "L";
	case ecs::CPath::Cmd::CubicTo:
		return "C";
	case ecs::CPath::Cmd::QuadTo:
		return "Q";
	case ecs::CPath::Cmd::Close:
		return "Z";
	case ecs::CPath::Cmd::ArcTo:
		return "A";
	}
	return "M";
}

ecs::CPath::Cmd cmdFromName(const std::string& name) {
	if (name == "L") {
		return ecs::CPath::Cmd::LineTo;
	}
	if (name == "C") {
		return ecs::CPath::Cmd::CubicTo;
	}
	if (name == "Q") {
		return ecs::CPath::Cmd::QuadTo;
	}
	if (name == "Z") {
		return ecs::CPath::Cmd::Close;
	}
	if (name == "A") {
		return ecs::CPath::Cmd::ArcTo;
	}
	return ecs::CPath::Cmd::MoveTo;
}

ordered_json pathToJson(const ecs::CPath& path) {
	ordered_json cmds = ordered_json::array();
	for (const auto& c : path.commands) {
		ordered_json jc;
		jc["t"] = cmdName(c.type);
		if (c.type != ecs::CPath::Cmd::Close) {
			jc["p"] = vec2ToJson(c.p);
		}
		if (c.type == ecs::CPath::Cmd::CubicTo || c.type == ecs::CPath::Cmd::QuadTo) {
			jc["c1"] = vec2ToJson(c.c1);
		}
		if (c.type == ecs::CPath::Cmd::CubicTo) {
			jc["c2"] = vec2ToJson(c.c2);
		}
		if (c.type == ecs::CPath::Cmd::ArcTo) {
			jc["rx"] = c.radii.x;
			jc["ry"] = c.radii.y;
			jc["phi"] = c.xRotDeg;
			jc["large"] = c.largeArc ? 1 : 0;
			jc["sweep"] = c.sweep ? 1 : 0;
		}
		cmds.push_back(std::move(jc));
	}
	return cmds;
}

ecs::CPath pathFromJson(const ordered_json& cmds) {
	ecs::CPath path;
	if (!cmds.is_array()) {
		return path;
	}
	for (const auto& jc : cmds) {
		ecs::CPath::Command c;
		c.type = cmdFromName(jc.value("t", std::string("M")));
		if (jc.contains("p")) {
			c.p = vec2FromJson(jc["p"]);
		}
		if (jc.contains("c1")) {
			c.c1 = vec2FromJson(jc["c1"]);
		}
		if (jc.contains("c2")) {
			c.c2 = vec2FromJson(jc["c2"]);
		}
		if (c.type == ecs::CPath::Cmd::ArcTo) {
			c.radii.x = jc.value("rx", 0.f);
			c.radii.y = jc.value("ry", 0.f);
			c.xRotDeg = jc.value("phi", 0.f);
			c.largeArc = jc.value("large", 0) != 0;
			c.sweep = jc.value("sweep", 0) != 0;
		}
		path.commands.push_back(c);
	}
	return path;
}

template <typename T>
void addSerializer(ComponentSerializerRegistry& registry, const char* key, const char* schemaId,
				   bool (*serializeFn)(entt::registry&, entt::entity, ordered_json&),
				   bool (*deserializeFn)(entt::registry&, entt::entity, const ordered_json&)) {
	ComponentSerializer ser;
	ser.name = key;
	ser.schemaId = schemaId;
	ser.hasComponent = [](entt::registry& reg, entt::entity e) { return reg.all_of<T>(e); };
	ser.forEachEntity = [](entt::registry& reg, std::function<void(entt::entity)> fn) {
		for (auto entity : reg.view<T>()) {
			fn(entity);
		}
	};
	ser.serialize = serializeFn;
	ser.deserialize = deserializeFn;
	registry.registerSerializer(std::move(ser));
}

bool serializePaths(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaths>(e)) {
		return false;
	}
	const auto& bag = reg.get<ecs::CPaths>(e);
	ordered_json paths = ordered_json::array();
	for (const auto& p : bag.paths) {
		paths.push_back(pathToJson(p));
	}
	j["paths"] = std::move(paths);
	ordered_json colors = ordered_json::array();
	for (const auto& c : bag.pathColors) {
		colors.push_back(vec4ToJson(c));
	}
	j["pathColors"] = std::move(colors);
	j["pathFilled"] = bag.pathFilled;
	j["pathStroked"] = bag.pathStroked;
	ordered_json strokeColors = ordered_json::array();
	for (const auto& c : bag.pathStrokeColors) {
		strokeColors.push_back(vec4ToJson(c));
	}
	j["pathStrokeColors"] = std::move(strokeColors);
	j["pathStrokeWidths"] = bag.pathStrokeWidths;
	j["pathFillPaint"] = bag.pathFillPaint;
	j["pathStrokePaint"] = bag.pathStrokePaint;
	j["pathFillStyle"] = bag.pathFillStyle;
	j["pathZOffsets"] = bag.pathZOffsets;
	j["pathTravel"] = bag.pathTravel;
	j["pathLiteral"] = bag.pathLiteral;
	j["pathStampStep"] = bag.pathStampStep;
	j["pathFillRule"] = bag.pathFillRule;
	j["pathDash"] = bag.pathDash;
	j["pathDashOffset"] = bag.pathDashOffset;
	j["pathStrokeCap"] = bag.pathStrokeCap;
	j["pathStrokeJoin"] = bag.pathStrokeJoin;
	j["pathMiterLimit"] = bag.pathMiterLimit;
	j["pathClipId"] = bag.pathClipId;
	j["pathId"] = bag.pathId;
	return true;
}

bool deserializePaths(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaths bag;
	if (j.contains("paths") && j["paths"].is_array()) {
		for (const auto& p : j["paths"]) {
			bag.paths.push_back(pathFromJson(p));
		}
	}
	if (j.contains("pathColors") && j["pathColors"].is_array()) {
		for (const auto& c : j["pathColors"]) {
			bag.pathColors.push_back(vec4FromJson(c));
		}
	}
	if (j.contains("pathFilled") && j["pathFilled"].is_array()) {
		bag.pathFilled = j["pathFilled"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathStroked") && j["pathStroked"].is_array()) {
		bag.pathStroked = j["pathStroked"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathStrokeColors") && j["pathStrokeColors"].is_array()) {
		for (const auto& c : j["pathStrokeColors"]) {
			bag.pathStrokeColors.push_back(vec4FromJson(c));
		}
	}
	if (j.contains("pathStrokeWidths") && j["pathStrokeWidths"].is_array()) {
		bag.pathStrokeWidths = j["pathStrokeWidths"].get<std::vector<float>>();
	}
	if (j.contains("pathFillPaint") && j["pathFillPaint"].is_array()) {
		bag.pathFillPaint = j["pathFillPaint"].get<std::vector<int32_t>>();
	}
	if (j.contains("pathStrokePaint") && j["pathStrokePaint"].is_array()) {
		bag.pathStrokePaint = j["pathStrokePaint"].get<std::vector<int32_t>>();
	}
	if (j.contains("pathFillStyle") && j["pathFillStyle"].is_array()) {
		bag.pathFillStyle = j["pathFillStyle"].get<std::vector<int32_t>>();
	}
	if (j.contains("pathZOffsets") && j["pathZOffsets"].is_array()) {
		bag.pathZOffsets = j["pathZOffsets"].get<std::vector<std::vector<float>>>();
	}
	if (j.contains("pathTravel") && j["pathTravel"].is_array()) {
		bag.pathTravel = j["pathTravel"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathLiteral") && j["pathLiteral"].is_array()) {
		bag.pathLiteral = j["pathLiteral"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathStampStep") && j["pathStampStep"].is_array()) {
		bag.pathStampStep = j["pathStampStep"].get<std::vector<int8_t>>();
	}
	if (j.contains("pathFillRule") && j["pathFillRule"].is_array()) {
		bag.pathFillRule = j["pathFillRule"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathDash") && j["pathDash"].is_array()) {
		bag.pathDash = j["pathDash"].get<std::vector<std::vector<float>>>();
	}
	if (j.contains("pathDashOffset") && j["pathDashOffset"].is_array()) {
		bag.pathDashOffset = j["pathDashOffset"].get<std::vector<float>>();
	}
	if (j.contains("pathStrokeCap") && j["pathStrokeCap"].is_array()) {
		bag.pathStrokeCap = j["pathStrokeCap"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathStrokeJoin") && j["pathStrokeJoin"].is_array()) {
		bag.pathStrokeJoin = j["pathStrokeJoin"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathMiterLimit") && j["pathMiterLimit"].is_array()) {
		bag.pathMiterLimit = j["pathMiterLimit"].get<std::vector<float>>();
	}
	if (j.contains("pathClipId") && j["pathClipId"].is_array()) {
		bag.pathClipId = j["pathClipId"].get<std::vector<std::string>>();
	}
	if (j.contains("pathId") && j["pathId"].is_array()) {
		bag.pathId = j["pathId"].get<std::vector<std::string>>();
	}
	reg.emplace_or_replace<ecs::CPaths>(e, std::move(bag));
	return true;
}

ordered_json gradientToJson(const ecs::CGradient& g) {
	ordered_json j;
	j["name"] = g.name;
	j["kind"] = g.kind == ecs::CGradient::Kind::Radial ? "radial" : "linear";
	j["interp"] = static_cast<int>(g.interp);
	j["spread"] = static_cast<int>(g.spread);
	j["angle"] = g.angle;
	j["center"] = vec2ToJson(g.center);
	j["innerRadius"] = g.innerRadius;
	j["outerRadius"] = g.outerRadius;
	ordered_json stops = ordered_json::array();
	for (const auto& s : g.stops) {
		stops.push_back({{"t", s.t}, {"rgba", vec4ToJson(s.rgba)}, {"intensity", s.intensity}});
	}
	j["stops"] = std::move(stops);
	return j;
}

ecs::CGradient gradientFromJson(const ordered_json& j) {
	ecs::CGradient g;
	g.name = j.value("name", g.name);
	if (j.contains("kind") && j["kind"].is_string()) {
		g.kind = j["kind"].get<std::string>() == "radial" ? ecs::CGradient::Kind::Radial
														  : ecs::CGradient::Kind::Linear;
	}
	g.interp = static_cast<ecs::CGradient::Interp>(j.value("interp", static_cast<int>(g.interp)));
	g.spread = static_cast<ecs::CGradient::Spread>(j.value("spread", static_cast<int>(g.spread)));
	g.angle = j.value("angle", g.angle);
	if (j.contains("center")) {
		g.center = vec2FromJson(j["center"], g.center);
	}
	g.innerRadius = j.value("innerRadius", g.innerRadius);
	g.outerRadius = j.value("outerRadius", g.outerRadius);
	if (j.contains("stops") && j["stops"].is_array()) {
		for (const auto& s : j["stops"]) {
			ecs::CGradientStop stop;
			stop.t = s.value("t", s.value("position", 0.f));
			if (s.contains("rgba")) {
				stop.rgba = vec4FromJson(s["rgba"]);
			} else if (s.contains("color")) {
				stop.rgba = vec4FromJson(s["color"]);
			}
			stop.intensity = s.value("intensity", 1.f);
			g.stops.push_back(stop);
		}
	}
	return g;
}

bool serializeFillLibrary(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CFillLibrary>(e)) {
		return false;
	}
	const auto& lib = reg.get<ecs::CFillLibrary>(e);
	ordered_json styles = ordered_json::array();
	for (const auto& s : lib.styles) {
		json tmp;
		fillStyleToJson(s, tmp);
		styles.push_back(ordered_json(tmp));
	}
	j["styles"] = std::move(styles);
	return true;
}

bool deserializeFillLibrary(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CFillLibrary lib;
	if (j.contains("styles") && j["styles"].is_array()) {
		for (const auto& s : j["styles"]) {
			ecs::FillStyle style;
			fillStyleFromJson(s, style);
			lib.styles.push_back(std::move(style));
		}
	}
	reg.emplace_or_replace<ecs::CFillLibrary>(e, std::move(lib));
	return true;
}

bool serializePaintLibrary(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintLibrary>(e)) {
		return false;
	}
	const auto& lib = reg.get<ecs::CPaintLibrary>(e);
	ordered_json grads = ordered_json::array();
	for (const auto& g : lib.gradients) {
		grads.push_back(gradientToJson(g));
	}
	j["gradients"] = std::move(grads);
	return true;
}

bool deserializePaintLibrary(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintLibrary lib;
	if (j.contains("gradients") && j["gradients"].is_array()) {
		for (const auto& g : j["gradients"]) {
			lib.gradients.push_back(gradientFromJson(g));
		}
	}
	reg.emplace_or_replace<ecs::CPaintLibrary>(e, std::move(lib));
	return true;
}

const char* resourceKindToString(ecs::ResourceKind k) {
	switch (k) {
	case ecs::ResourceKind::Svg:
		return "svg";
	case ecs::ResourceKind::Dxf:
		return "dxf";
	case ecs::ResourceKind::Gcode:
		return "gcode";
	case ecs::ResourceKind::Obj:
		return "obj";
	case ecs::ResourceKind::Image:
		return "image";
	}
	return "svg";
}

ecs::ResourceKind resourceKindFromString(const std::string& s) {
	if (s == "dxf") {
		return ecs::ResourceKind::Dxf;
	}
	if (s == "gcode") {
		return ecs::ResourceKind::Gcode;
	}
	if (s == "obj") {
		return ecs::ResourceKind::Obj;
	}
	if (s == "image") {
		return ecs::ResourceKind::Image;
	}
	return ecs::ResourceKind::Svg;
}

bool serializeResourceLibrary(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CResourceLibrary>(e)) {
		return false;
	}
	const auto& lib = reg.get<ecs::CResourceLibrary>(e);
	ordered_json arr = ordered_json::array();
	for (const auto& entry : lib.entries) {
		arr.push_back({{"kind", resourceKindToString(entry.kind)},
					   {"path", entry.path},
					   {"name", entry.name}});
	}
	j["entries"] = std::move(arr);
	return true;
}

bool deserializeResourceLibrary(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CResourceLibrary lib;
	if (j.contains("entries") && j["entries"].is_array()) {
		for (const auto& row : j["entries"]) {
			if (!row.is_object()) {
				continue;
			}
			ecs::ResourceEntry entry;
			if (row.value("kind", std::string{"svg"}) == "snippet") {
				continue;
			}
			entry.kind = resourceKindFromString(row.value("kind", std::string{"svg"}));
			entry.path = row.value("path", std::string{});
			entry.name = row.value("name", std::string{});
			lib.entries.push_back(std::move(entry));
		}
	}
	reg.emplace_or_replace<ecs::CResourceLibrary>(e, std::move(lib));
	return true;
}

int clampPlaceMode(int v) {
	return v == static_cast<int>(ecs::ImportPlaceMode::Append)
			   ? static_cast<int>(ecs::ImportPlaceMode::Append)
			   : static_cast<int>(ecs::ImportPlaceMode::Replace);
}

int clampSvgLayerMode(int v) {
	if (v == static_cast<int>(plot::PathImportMode::SingleLayer) ||
		v == static_cast<int>(plot::PathImportMode::ColorsToLayers)) {
		return v;
	}
	return static_cast<int>(plot::PathImportMode::AllLayers);
}

bool serializeImportOptions(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CImportOptions>(e)) {
		return false;
	}
	const auto& o = reg.get<ecs::CImportOptions>(e);
	j["svgPlaceMode"] = clampPlaceMode(o.svgPlaceMode);
	j["dxfPlaceMode"] = clampPlaceMode(o.dxfPlaceMode);
	j["gcodePlaceMode"] = clampPlaceMode(o.gcodePlaceMode);
	j["svgLayerMode"] = clampSvgLayerMode(o.svgLayerMode);
	j["svgFlipY"] = o.svgFlipY;
	j["dxfPromoteFacetedCircles"] = o.dxfPromoteFacetedCircles;
	j["dxfPromoteFacetedArcs"] = o.dxfPromoteFacetedArcs;
	j["dxfFlipY"] = o.dxfFlipY;
	j["dxfOriginToPage"] = o.dxfOriginToPage;
	j["dxfJoinConnected"] = o.dxfJoinConnected;
	j["dxfImportText"] = o.dxfImportText;
	j["dxfImportDimensions"] = o.dxfImportDimensions;
	j["dxfDimensionsOwnLayer"] = o.dxfDimensionsOwnLayer;
	return true;
}

bool deserializeImportOptions(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CImportOptions o;
	o.svgPlaceMode = clampPlaceMode(j.value("svgPlaceMode", o.svgPlaceMode));
	o.dxfPlaceMode = clampPlaceMode(j.value("dxfPlaceMode", o.dxfPlaceMode));
	o.gcodePlaceMode = clampPlaceMode(j.value("gcodePlaceMode", o.gcodePlaceMode));
	o.svgLayerMode = clampSvgLayerMode(j.value("svgLayerMode", o.svgLayerMode));
	// Missing key stays false so older Y-down documents do not invert on export.
	o.svgFlipY = j.value("svgFlipY", false);
	o.dxfPromoteFacetedCircles = j.value("dxfPromoteFacetedCircles", o.dxfPromoteFacetedCircles);
	o.dxfPromoteFacetedArcs = j.value("dxfPromoteFacetedArcs", o.dxfPromoteFacetedArcs);
	o.dxfFlipY = j.value("dxfFlipY", o.dxfFlipY);
	o.dxfOriginToPage = j.value("dxfOriginToPage", o.dxfOriginToPage);
	o.dxfJoinConnected = j.value("dxfJoinConnected", o.dxfJoinConnected);
	o.dxfImportText = j.value("dxfImportText", o.dxfImportText);
	o.dxfImportDimensions = j.value("dxfImportDimensions", o.dxfImportDimensions);
	o.dxfDimensionsOwnLayer = j.value("dxfDimensionsOwnLayer", o.dxfDimensionsOwnLayer);
	reg.emplace_or_replace<ecs::CImportOptions>(e, o);
	return true;
}

bool serializePlotLayer(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPlotLayer>(e)) {
		return false;
	}
	const auto& l = reg.get<ecs::CPlotLayer>(e);
	j["name"] = l.name;
	j["index"] = l.index;
	j["visible"] = l.visible;
	j["locked"] = l.locked;
	j["color"] = vec4ToJson(l.color);
	j["toolPreset"] = l.toolPreset;
	j["generator"] = l.generator;
	return true;
}

bool deserializePlotLayer(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPlotLayer l;
	l.name = j.value("name", l.name);
	l.index = j.value("index", l.index);
	l.visible = j.value("visible", l.visible);
	l.locked = j.value("locked", l.locked);
	if (j.contains("color")) {
		l.color = vec4FromJson(j["color"], l.color);
	}
	l.toolPreset = j.value("toolPreset", l.toolPreset);
	l.generator = j.value("generator", l.generator);
	reg.emplace_or_replace<ecs::CPlotLayer>(e, l);

	const bool hasOldMask =
		j.contains("maskSource") || j.contains("maskPathIndex") || j.contains("invertMask");
	if (hasOldMask && !reg.all_of<ecs::CCompositePass>(e)) {
		ecs::CCompositePass pass;
		if (j.contains("maskSource")) {
			if (j["maskSource"].is_string()) {
				pass.maskSource = static_cast<int>(
					ecs::compositeMaskSourceFromString(j["maskSource"].get<std::string>()));
			} else {
				pass.maskSource = j.value("maskSource", pass.maskSource);
			}
		}
		pass.maskPathIndex = j.value("maskPathIndex", pass.maskPathIndex);
		pass.invertMask = j.value("invertMask", pass.invertMask);
		const bool used = pass.maskSource != static_cast<int>(ecs::CompositeMaskSource::None) ||
						  pass.maskPathIndex >= 0 || pass.invertMask;
		if (used) {
			reg.emplace<ecs::CCompositePass>(e, pass);
		}
	}
	return true;
}

bool serializeCompositePass(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCompositePass>(e)) {
		return false;
	}
	const auto& p = reg.get<ecs::CCompositePass>(e);
	j["maskSource"] =
		ecs::compositeMaskSourceToString(static_cast<ecs::CompositeMaskSource>(p.maskSource));
	j["maskPathIndex"] = p.maskPathIndex;
	j["blendMode"] = ecs::blendModeToString(static_cast<ecs::BlendMode>(p.blendMode));
	j["invertMask"] = p.invertMask;
	j["samples"] = p.samples;
	return true;
}

bool deserializeCompositePass(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCompositePass p;
	if (j.contains("maskSource") && j["maskSource"].is_string()) {
		p.maskSource = static_cast<int>(
			ecs::compositeMaskSourceFromString(j["maskSource"].get<std::string>()));
	} else {
		p.maskSource = j.value("maskSource", p.maskSource);
	}
	p.maskPathIndex = j.value("maskPathIndex", p.maskPathIndex);
	if (j.contains("blendMode") && j["blendMode"].is_string()) {
		p.blendMode = static_cast<int>(ecs::blendModeFromString(j["blendMode"].get<std::string>()));
	} else {
		p.blendMode = j.value("blendMode", p.blendMode);
	}
	p.invertMask = j.value("invertMask", p.invertMask);
	p.samples = j.value("samples", p.samples);
	p.dirty = true;
	reg.emplace_or_replace<ecs::CCompositePass>(e, p);
	return true;
}

bool serializeLayerEffects(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CLayerEffects>(e)) {
		return false;
	}
	const auto& fx = reg.get<ecs::CLayerEffects>(e);
	ordered_json steps = ordered_json::array();
	for (const auto& s : fx.steps) {
		steps.push_back({{"effectId", s.effectId},
						 {"enabled", s.enabled},
						 {"optionsJson", s.optionsJson},
						 {"zoneId", s.zoneId}});
	}
	j["steps"] = std::move(steps);
	return true;
}

bool deserializeLayerEffects(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CLayerEffects fx;
	if (j.contains("steps") && j["steps"].is_array()) {
		for (const auto& s : j["steps"]) {
			ecs::CLayerEffectStep step;
			step.effectId = s.value("effectId", step.effectId);
			step.enabled = s.value("enabled", step.enabled);
			step.optionsJson = s.value("optionsJson", step.optionsJson);
			step.zoneId = s.value("zoneId", step.zoneId);
			fx.steps.push_back(std::move(step));
		}
	}
	reg.emplace_or_replace<ecs::CLayerEffects>(e, std::move(fx));
	return true;
}

const char* lengthUnitToString(ecs::LengthUnit u) {
	switch (u) {
	case ecs::LengthUnit::Centimetre:
		return "cm";
	case ecs::LengthUnit::Inch:
		return "in";
	case ecs::LengthUnit::Point:
		return "pt";
	case ecs::LengthUnit::Millimetre:
	default:
		return "mm";
	}
}

ecs::LengthUnit lengthUnitFromString(const std::string& s, ecs::LengthUnit fallback) {
	if (s == "cm") {
		return ecs::LengthUnit::Centimetre;
	}
	if (s == "in" || s == "inch") {
		return ecs::LengthUnit::Inch;
	}
	if (s == "pt" || s == "point") {
		return ecs::LengthUnit::Point;
	}
	if (s == "mm") {
		return ecs::LengthUnit::Millimetre;
	}
	return fallback;
}

void readInsets(const ordered_json& src, ecs::DocEdgeInsets& dst) {
	if (!src.is_object()) {
		return;
	}
	dst.top = src.value("top", dst.top);
	dst.right = src.value("right", dst.right);
	dst.bottom = src.value("bottom", dst.bottom);
	dst.left = src.value("left", dst.left);
}

void readBoxInsets(const ordered_json& src, ecs::BoxInsets& dst) {
	if (src.is_object()) {
		dst.top = src.value("top", dst.top);
		dst.right = src.value("right", dst.right);
		dst.bottom = src.value("bottom", dst.bottom);
		dst.left = src.value("left", dst.left);
		dst.floor = src.value("floor", src.value("min", dst.floor));
		dst.ceiling = src.value("ceiling", src.value("max", dst.ceiling));
		return;
	}
	// Contract-style number / array on the fixture block.
	project::FaceInsets face;
	if (project::expandFaceInsets(src, face)) {
		dst = {face.top, face.right, face.bottom, face.left, face.floor, face.ceiling};
	}
}

ordered_json boxInsetsToJson(const ecs::BoxInsets& m) {
	ordered_json j{{"top", m.top}, {"right", m.right}, {"bottom", m.bottom}, {"left", m.left}};
	if (m.floor != 0.f || m.ceiling != 0.f) {
		j["floor"] = m.floor;
		j["ceiling"] = m.ceiling;
	}
	return j;
}

/// Legacy: margins used to ride the artboard JSON; stash until the fixture codec runs.
struct PendingBoardMargins {
	ecs::BoxInsets margins;
};

/// Board rect, origin, and chrome. Page boards nest this under `artboard`;
/// fixture boards write it as their own block.
void artboardToJson(const ecs::CArtboard& a, ordered_json& j) {
	j["id"] = a.id;
	if (!a.parentId.empty()) {
		j["parentId"] = a.parentId;
	}
	j["name"] = a.name;
	j["sortOrder"] = a.sortOrder;
	j["pos"] = vec2ToJson(a.pos);
	j["size"] = vec2ToJson(a.size);
	j["originAnchor"] = plot::originAnchorToId(a.originAnchor);
	j["color"] = vec4ToJson(a.color);
	j["visible"] = a.visible;
	j["showGrid"] = a.showGrid;
	j["showMargins"] = a.showMargins;
	j["gridStepMm"] = a.gridStepMm;
}

void artboardFromJson(entt::registry& reg, entt::entity e, const ordered_json& j,
					  ecs::CArtboard& a) {
	a.id = j.value("id", a.id);
	a.parentId = j.value("parentId", a.parentId);
	a.name = j.value("name", a.name);
	a.sortOrder = j.value("sortOrder", a.sortOrder);
	if (j.contains("pos")) {
		a.pos = vec2FromJson(j["pos"], a.pos);
	}
	if (j.contains("size")) {
		a.size = vec2FromJson(j["size"], a.size);
	}
	if (j.contains("originAnchor") && j["originAnchor"].is_string()) {
		a.originAnchor = plot::originAnchorFromId(j["originAnchor"].get<std::string>());
	}
	if (j.contains("margins")) {
		ecs::BoxInsets pending;
		ecs::DocEdgeInsets xy;
		if (j["margins"].is_object()) {
			readInsets(j["margins"], xy);
			pending = ecs::BoxInsets::fromXy(xy);
			if (j["margins"].contains("floor") || j["margins"].contains("min")) {
				pending.floor = j["margins"].value("floor", j["margins"].value("min", 0.f));
			}
			if (j["margins"].contains("ceiling") || j["margins"].contains("max")) {
				pending.ceiling = j["margins"].value("ceiling", j["margins"].value("max", 0.f));
			}
		} else {
			readBoxInsets(j["margins"], pending);
		}
		if (reg.all_of<ecs::CArtboardFixture>(e)) {
			reg.get<ecs::CArtboardFixture>(e).margins = pending;
		} else {
			reg.emplace_or_replace<PendingBoardMargins>(e, PendingBoardMargins{pending});
		}
	}
	if (j.contains("color")) {
		a.color = vec4FromJson(j["color"], a.color);
	}
	a.visible = j.value("visible", a.visible);
	a.showGrid = j.value("showGrid", a.showGrid);
	a.showMargins = j.value("showMargins", a.showMargins);
	a.gridStepMm = j.value("gridStepMm", a.gridStepMm);
}

bool serializePlotDoc(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPlotDoc>(e)) {
		return false;
	}
	auto& d = reg.get<ecs::CPlotDoc>(e);
	j["name"] = d.name;
	j["displayUnit"] = lengthUnitToString(d.displayUnit);
	j["sourcePath"] = d.sourcePath;
	j["workingSvgPath"] = d.workingSvgPath;
	j["docId"] = d.docId;
	j["activeLayerIndex"] = d.activeLayerIndex;
	j["workspaceId"] = d.workspaceId;
	j["offsetX"] = d.offsetX;
	j["offsetY"] = d.offsetY;
	j["offsetZ"] = d.offsetZ;
	j["originHeight"] = plot::originAnchorHeightToId(d.originHeight);
	j["flattenTolMm"] = d.flattenTolMm;
	return true;
}

bool deserializePlotDoc(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPlotDoc d;
	d.name = j.value("name", d.name);
	if (j.contains("displayUnit") && j["displayUnit"].is_string()) {
		d.displayUnit = lengthUnitFromString(j["displayUnit"].get<std::string>(), d.displayUnit);
	}
	d.sourcePath = j.value("sourcePath", d.sourcePath);
	d.workingSvgPath = j.value("workingSvgPath", d.workingSvgPath);
	d.docId = j.value("docId", d.docId);
	d.activeLayerIndex = j.value("activeLayerIndex", d.activeLayerIndex);
	d.workspaceId = j.value("workspaceId", d.workspaceId);
	d.offsetX = j.value("offsetX", d.offsetX);
	d.offsetY = j.value("offsetY", d.offsetY);
	d.offsetZ = j.value("offsetZ", d.offsetZ);
	if (j.contains("originHeight") && j["originHeight"].is_string()) {
		d.originHeight = plot::originAnchorHeightFromId(j["originHeight"].get<std::string>());
	}
	d.flattenTolMm = j.value("flattenTolMm", d.flattenTolMm);
	reg.emplace_or_replace<ecs::CPlotDoc>(e, d);
	return true;
}

bool serializePlotDocRef(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPlotDocRef>(e)) {
		return false;
	}
	j["docId"] = reg.get<ecs::CPlotDocRef>(e).docId;
	return true;
}

bool deserializePlotDocRef(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPlotDocRef r;
	r.docId = j.value("docId", r.docId);
	reg.emplace_or_replace<ecs::CPlotDocRef>(e, r);
	return true;
}

bool serializeBrush(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CBrush>(e)) {
		return false;
	}
	json fields;
	brushToJson(reg.get<ecs::CBrush>(e), fields);
	for (auto it = fields.begin(); it != fields.end(); ++it) {
		j[it.key()] = *it;
	}
	return true;
}

bool deserializeBrush(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CBrush b;
	brushFromJson(json(j), b);
	reg.emplace_or_replace<ecs::CBrush>(e, b);
	return true;
}

bool serializeTool(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CToolSettings>(e)) {
		return false;
	}
	json fields;
	toolSettingsToJson(reg.get<ecs::CToolSettings>(e), fields);
	for (auto it = fields.begin(); it != fields.end(); ++it) {
		j[it.key()] = *it;
	}
	return true;
}

bool deserializeTool(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CToolSettings t;
	toolSettingsFromJson(json(j), t);
	reg.emplace_or_replace<ecs::CToolSettings>(e, t);
	return true;
}

/// Fixture boards only. Page trim stays on `CPage` (`rig.layout.page`).
bool serializeFixtureBoard(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CArtboard, ecs::CArtboardFixture>(e)) {
		return false;
	}
	artboardToJson(reg.get<ecs::CArtboard>(e), j);
	return true;
}

bool deserializeFixtureBoard(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CArtboard a;
	artboardFromJson(reg, e, j, a);
	reg.emplace_or_replace<ecs::CArtboard>(e, std::move(a));
	return true;
}

bool serializeFixture(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CArtboardFixture>(e)) {
		return false;
	}
	const auto& f = reg.get<ecs::CArtboardFixture>(e);
	j["zMin"] = f.zMin;
	j["height"] = f.height;
	j["originHeight"] = plot::originAnchorHeightToId(f.originHeight);
	j["margins"] = boxInsetsToJson(f.margins);
	j["modelPath"] = f.modelPath;
	j["modelVisible"] = f.modelVisible;
	j["modelFitToZone"] = f.modelFitToZone;
	j["modelScale"] = f.modelScale;
	j["modelOffsetX"] = f.modelOffsetX;
	j["modelOffsetY"] = f.modelOffsetY;
	j["modelOffsetZ"] = f.modelOffsetZ;
	j["modelRotX"] = f.modelRotX;
	j["modelRotY"] = f.modelRotY;
	j["modelRotZ"] = f.modelRotZ;
	j["toolAction"] = ecs::zoneToolActionId(f.toolAction);
	j["toolPreset"] = f.toolPreset;
	ordered_json positions = ordered_json::array();
	for (const auto& pos : f.positions) {
		positions.push_back({{"x", pos.x},
							 {"y", pos.y},
							 {"positionIndex", pos.positionIndex},
							 {"label", pos.label}});
	}
	j["positions"] = std::move(positions);
	return true;
}

bool deserializeFixture(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CArtboardFixture f;
	f.zMin = j.value("zMin", f.zMin);
	f.height = j.value("height", f.height);
	if (j.contains("originHeight") && j["originHeight"].is_string()) {
		f.originHeight = plot::originAnchorHeightFromId(j["originHeight"].get<std::string>());
	}
	if (j.contains("margins")) {
		readBoxInsets(j["margins"], f.margins);
	} else if (reg.all_of<PendingBoardMargins>(e)) {
		f.margins = reg.get<PendingBoardMargins>(e).margins;
		reg.remove<PendingBoardMargins>(e);
	}
	f.modelPath = j.value("modelPath", f.modelPath);
	f.modelVisible = j.value("modelVisible", f.modelVisible);
	f.modelFitToZone = j.value("modelFitToZone", f.modelFitToZone);
	f.modelScale = j.value("modelScale", f.modelScale);
	f.modelOffsetX = j.value("modelOffsetX", f.modelOffsetX);
	f.modelOffsetY = j.value("modelOffsetY", f.modelOffsetY);
	f.modelOffsetZ = j.value("modelOffsetZ", f.modelOffsetZ);
	f.modelRotX = j.value("modelRotX", f.modelRotX);
	f.modelRotY = j.value("modelRotY", f.modelRotY);
	f.modelRotZ = j.value("modelRotZ", f.modelRotZ);
	if (j.contains("toolAction") && j["toolAction"].is_string()) {
		f.toolAction = ecs::zoneToolActionFromId(j["toolAction"].get<std::string>());
	}
	f.toolPreset = j.value("toolPreset", f.toolPreset);
	if (j.contains("positions") && j["positions"].is_array()) {
		for (const auto& jp : j["positions"]) {
			ecs::ZonePosition pos;
			pos.x = jp.value("x", 0.f);
			pos.y = jp.value("y", 0.f);
			pos.positionIndex = jp.value("positionIndex", 0);
			pos.label = jp.value("label", std::string{});
			f.positions.push_back(std::move(pos));
		}
	}
	reg.emplace_or_replace<ecs::CArtboardFixture>(e, std::move(f));
	return true;
}

bool serializeSnippet(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CSnippet>(e)) {
		return false;
	}
	const auto& r = reg.get<ecs::CSnippet>(e);
	j["sortOrder"] = r.sortOrder;
	j["enabled"] = r.enabled;
	j["name"] = r.name;
	j["path"] = r.path;
	j["mode"] = static_cast<int>(r.mode);
	j["when"] = static_cast<int>(r.when);
	j["intervalMinMm"] = r.intervalMinMm;
	j["intervalMaxMm"] = r.intervalMaxMm;
	j["zoneId"] = r.zoneId;
	j["zoneLanding"] = static_cast<int>(r.zoneLanding);
	j["positionIndex"] = r.positionIndex;
	j["countTravel"] = r.countTravel;
	j["intervalFire"] = static_cast<int>(r.fire);
	j["divideScheme"] = static_cast<int>(r.divideScheme);
	j["startAtZero"] = r.startAtZero;
	j["loopCount"] = r.loopCount;
	j["onMmOverride"] = r.onMmOverride;
	j["offMmOverride"] = r.offMmOverride;
	// CCode is the live body. Path is a catalog / disk association, not a
	// reason to omit the text.
	if (reg.all_of<ecs::CCode>(e)) {
		const auto& code = reg.get<ecs::CCode>(e);
		j["text"] = code.text;
		if (!code.language.empty()) {
			j["language"] = code.language;
		}
	}
	return true;
}

bool deserializeSnippet(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CSnippet r;
	r.sortOrder = j.value("sortOrder", r.sortOrder);
	r.enabled = j.value("enabled", r.enabled);
	r.name = j.value("name", r.name);
	r.path = j.value("path", r.path);
	if (r.name.empty()) {
		r.name = j.value("snippetResourceName", r.name);
	}
	r.mode = static_cast<ecs::InjectionMode>(j.value("mode", static_cast<int>(r.mode)));
	r.when = static_cast<ecs::InjectionWhen>(j.value("when", static_cast<int>(r.when)));
	if (j.contains("intervalMinMm") || j.contains("intervalMaxMm")) {
		r.intervalMinMm = j.value("intervalMinMm", r.intervalMinMm);
		r.intervalMaxMm = j.value("intervalMaxMm", r.intervalMaxMm);
	} else {
		const float mm = j.value("intervalMm", r.intervalMinMm);
		r.intervalMinMm = mm;
		r.intervalMaxMm = mm;
	}
	r.zoneId = j.value("zoneId", r.zoneId);
	if (j.contains("zoneLanding")) {
		const int land = j.value("zoneLanding", static_cast<int>(ecs::ZoneLanding::Origin));
		if (land >= 0 && land <= static_cast<int>(ecs::ZoneLanding::RandomMargin)) {
			r.zoneLanding = static_cast<ecs::ZoneLanding>(land);
		}
	} else if (j.value("useZonePosition", false)) {
		r.zoneLanding = ecs::ZoneLanding::Position;
	}
	r.positionIndex = j.value("positionIndex", r.positionIndex);
	r.countTravel = j.value("countTravel", r.countTravel);
	r.fire = ecs::readIntervalFire(j.contains("intervalFire"), j.value("intervalFire", 0),
								   j.value("betweenStrokes", false));
	r.divideScheme =
		static_cast<ecs::DivideScheme>(j.value("divideScheme", static_cast<int>(r.divideScheme)));
	r.startAtZero = j.value("startAtZero", false);
	r.loopCount = j.value("loopCount", r.loopCount);
	r.onMmOverride = j.value("onMmOverride", r.onMmOverride);
	r.offMmOverride = j.value("offMmOverride", r.offMmOverride);
	reg.emplace_or_replace<ecs::CSnippet>(e, r);
	if (j.contains("text") && j["text"].is_string()) {
		ecs::CCode code;
		code.name = r.name.empty() ? "snippet.gcode" : r.name + ".gcode";
		code.language = j.value("language", std::string{"gcode"});
		if (code.language.empty()) {
			code.language = "gcode";
		}
		code.text = j["text"].get<std::string>();
		code.dirty = false;
		reg.emplace_or_replace<ecs::CCode>(e, std::move(code));
	}
	return true;
}

bool serializeDocToMachine(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CDocToMachine>(e)) {
		return false;
	}
	const auto& t = reg.get<ecs::CDocToMachine>(e);
	j["originX"] = t.originX;
	j["originY"] = t.originY;
	j["originZ"] = t.originZ;
	return true;
}

bool deserializeDocToMachine(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CDocToMachine t;
	t.originX = j.value("originX", t.originX);
	t.originY = j.value("originY", t.originY);
	t.originZ = j.value("originZ", t.originZ);
	reg.emplace_or_replace<ecs::CDocToMachine>(e, t);
	return true;
}

bool serializeBed(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CBed>(e)) {
		return false;
	}
	auto b = reg.get<ecs::CBed>(e);
	b.ensureAxes();
	j["presetName"] = b.presetName;
	j["axes"] = axesToJson<ordered_json>(b.axes);
	return true;
}

bool deserializeBed(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CBed b;
	b.presetName = j.value("presetName", b.presetName);
	if (j.contains("axes")) {
		axesFromJson(j["axes"], b.axes);
	} else {
		b.ensureAxes();
	}
	reg.emplace_or_replace<ecs::CBed>(e, std::move(b));
	return true;
}

bool serializePlacement(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CSourcePlacement>(e)) {
		return false;
	}
	const auto& p = reg.get<ecs::CSourcePlacement>(e);
	j["offsetX"] = p.offsetX;
	j["offsetY"] = p.offsetY;
	j["scale"] = p.scale;
	j["rotateDeg"] = p.rotateDeg;
	j["flipX"] = p.flipX;
	j["flipY"] = p.flipY;
	return true;
}

bool deserializePlacement(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CSourcePlacement p;
	p.offsetX = j.value("offsetX", p.offsetX);
	p.offsetY = j.value("offsetY", p.offsetY);
	p.scale = j.value("scale", p.scale);
	p.rotateDeg = j.value("rotateDeg", p.rotateDeg);
	p.flipX = j.value("flipX", p.flipX);
	p.flipY = j.value("flipY", p.flipY);
	reg.emplace_or_replace<ecs::CSourcePlacement>(e, p);
	return true;
}

bool serializeStats(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CToolpathStats>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CToolpathStats>(e);
	j["totalPaths"] = s.totalPaths;
	j["totalPoints"] = s.totalPoints;
	j["totalDistance"] = s.totalDistance;
	j["estimatedTime"] = s.estimatedTime;
	return true;
}

bool deserializeStats(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CToolpathStats s;
	s.totalPaths = j.value("totalPaths", s.totalPaths);
	s.totalPoints = j.value("totalPoints", s.totalPoints);
	s.totalDistance = j.value("totalDistance", s.totalDistance);
	s.estimatedTime = j.value("estimatedTime", s.estimatedTime);
	reg.emplace_or_replace<ecs::CToolpathStats>(e, s);
	return true;
}

ecs::PlotFinderType clampFinderType(int raw) {
	constexpr int kMax = static_cast<int>(ecs::PlotFinderType::StampGrid);
	if (raw < 0 || raw > kMax) {
		return ecs::PlotFinderType::ParallelHatch;
	}
	return static_cast<ecs::PlotFinderType>(raw);
}

bool serializeFinder(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CFinderSettings>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CFinderSettings>(e);
	j["brushIndex"] = s.brushIndex;
	j["plotFinderType"] = static_cast<int>(s.plotFinderType);
	j["parallelHatch"] = {{"angle", s.parallelHatch.angle},
						  {"lineSpacing", s.parallelHatch.lineSpacing},
						  {"minBrightness", s.parallelHatch.minBrightness}};
	j["sketchLines"] = {{"lineMinLength", s.sketchLines.lineMinLength},
						{"lineMaxLength", s.sketchLines.lineMaxLength},
						{"angleTests", s.sketchLines.angleTests},
						{"lineDensity", s.sketchLines.lineDensity},
						{"eraseMin", s.sketchLines.eraseMin},
						{"eraseMax", s.sketchLines.eraseMax},
						{"squiggleMin", s.sketchLines.squiggleMin},
						{"squiggleMax", s.sketchLines.squiggleMax},
						{"shouldLiftPen", s.sketchLines.shouldLiftPen},
						{"plotResolution", s.sketchLines.plotResolution}};
	j["crossHatch"] = {{"angle1", s.crossHatch.angle1},
					   {"angle2", s.crossHatch.angle2},
					   {"useSecondary", s.crossHatch.useSecondary},
					   {"lineSpacing", s.crossHatch.lineSpacing},
					   {"minBrightness", s.crossHatch.minBrightness}};
	j["gridFinder"] = {{"lineSpacing", s.gridFinder.lineSpacing},
					   {"minBrightness", s.gridFinder.minBrightness},
					   {"drawHorizontal", s.gridFinder.drawHorizontal},
					   {"drawVertical", s.gridFinder.drawVertical}};
	j["potrace"] = {{"thresholdMin", s.potrace.thresholdMin},
					{"thresholdMax", s.potrace.thresholdMax},
					{"invert", s.potrace.invert},
					{"turdsize", s.potrace.turdsize},
					{"alphamax", s.potrace.alphamax},
					{"opticurve", s.potrace.opticurve},
					{"opttolerance", s.potrace.opttolerance},
					{"curveResolution", s.potrace.curveResolution},
					{"traceHoles", s.potrace.traceHoles},
					{"traceScale", s.potrace.traceScale},
					{"outputPolylines", s.potrace.outputPolylines}};
	j["contours"] = {{"cannyLow", s.contours.cannyLow},
					 {"cannyHigh", s.contours.cannyHigh},
					 {"minContourLen", s.contours.minContourLen}};
	j["stippling"] = {{"dotSpacingMin", s.stippling.dotSpacingMin},
					  {"dotSpacingMax", s.stippling.dotSpacingMax},
					  {"dotRadius", s.stippling.dotRadius},
					  {"iterations", s.stippling.iterations}};
	j["sketchCurves"] = {{"lineMinLength", s.sketchCurves.lineMinLength},
						 {"lineMaxLength", s.sketchCurves.lineMaxLength},
						 {"angleTests", s.sketchCurves.angleTests},
						 {"lineDensity", s.sketchCurves.lineDensity},
						 {"eraseMin", s.sketchCurves.eraseMin},
						 {"eraseMax", s.sketchCurves.eraseMax},
						 {"squiggleMin", s.sketchCurves.squiggleMin},
						 {"squiggleMax", s.sketchCurves.squiggleMax},
						 {"shouldLiftPen", s.sketchCurves.shouldLiftPen},
						 {"curviness", s.sketchCurves.curviness}};
	j["sketchFlowField"] = {{"lineDensity", s.sketchFlowField.lineDensity},
							{"stepSizeMm", s.sketchFlowField.stepSizeMm},
							{"lineMinLength", s.sketchFlowField.lineMinLength},
							{"lineMaxLength", s.sketchFlowField.lineMaxLength},
							{"shouldLiftPen", s.sketchFlowField.shouldLiftPen},
							{"eraseMin", s.sketchFlowField.eraseMin},
							{"eraseMax", s.sketchFlowField.eraseMax},
							{"followGradient", s.sketchFlowField.followGradient}};
	j["streamlineHatch"] = {{"seedSpacing", s.streamlineHatch.seedSpacing},
							{"stepSizeMm", s.streamlineHatch.stepSizeMm},
							{"lineMinLength", s.streamlineHatch.lineMinLength},
							{"lineMaxLength", s.streamlineHatch.lineMaxLength},
							{"followGradient", s.streamlineHatch.followGradient},
							{"minBrightness", s.streamlineHatch.minBrightness}};
	j["adaptiveHatch"] = {{"angle", s.adaptiveHatch.angle},
						  {"minSpacing", s.adaptiveHatch.minSpacing},
						  {"maxSpacing", s.adaptiveHatch.maxSpacing},
						  {"brightnessCurve", s.adaptiveHatch.brightnessCurve},
						  {"minBrightness", s.adaptiveHatch.minBrightness}};
	j["spiral"] = {{"ringSpacing", s.spiral.ringSpacing}, {"amplitude", s.spiral.amplitude},
				   {"velocity", s.spiral.velocity},		  {"centreX", s.spiral.centreX},
				   {"centreY", s.spiral.centreY},		  {"spiralSize", s.spiral.spiralSize},
				   {"ignoreWhite", s.spiral.ignoreWhite}};
	j["archimedeanSpiral"] = {{"ringSpacing", s.archimedeanSpiral.ringSpacing},
							  {"centreX", s.archimedeanSpiral.centreX},
							  {"centreY", s.archimedeanSpiral.centreY},
							  {"spiralSize", s.archimedeanSpiral.spiralSize},
							  {"angleStep", s.archimedeanSpiral.angleStep},
							  {"ignoreWhite", s.archimedeanSpiral.ignoreWhite}};
	j["logarithmicSpiral"] = {{"growthRate", s.logarithmicSpiral.growthRate},
							  {"startRadius", s.logarithmicSpiral.startRadius},
							  {"centreX", s.logarithmicSpiral.centreX},
							  {"centreY", s.logarithmicSpiral.centreY},
							  {"spiralSize", s.logarithmicSpiral.spiralSize},
							  {"angleStep", s.logarithmicSpiral.angleStep},
							  {"ignoreWhite", s.logarithmicSpiral.ignoreWhite}};
	j["adaptiveSpiral"] = {{"ringSpacing", s.adaptiveSpiral.ringSpacing},
						   {"centreX", s.adaptiveSpiral.centreX},
						   {"centreY", s.adaptiveSpiral.centreY},
						   {"spiralSize", s.adaptiveSpiral.spiralSize},
						   {"minAngleStep", s.adaptiveSpiral.minAngleStep},
						   {"maxAngleStep", s.adaptiveSpiral.maxAngleStep},
						   {"brightnessCurve", s.adaptiveSpiral.brightnessCurve},
						   {"ignoreWhite", s.adaptiveSpiral.ignoreWhite}};
	j["sketchSobelEdges"] = {{"cannyLow", s.sketchSobelEdges.cannyLow},
							 {"cannyHigh", s.sketchSobelEdges.cannyHigh},
							 {"hatchLength", s.sketchSobelEdges.hatchLength},
							 {"hatchSpacing", s.sketchSobelEdges.hatchSpacing},
							 {"hatchLayers", s.sketchSobelEdges.hatchLayers},
							 {"minEdgeMm", s.sketchSobelEdges.minEdgeMm}};
	j["voronoiStippling"] = {{"maxSites", s.voronoiStippling.maxSites},
							 {"iterations", s.voronoiStippling.iterations},
							 {"workSize", s.voronoiStippling.workSize},
							 {"dotRadius", s.voronoiStippling.dotRadius},
							 {"minBrightness", s.voronoiStippling.minBrightness}};
	j["mazeFinder"] = {{"cellSizeMm", s.mazeFinder.cellSizeMm},
					   {"minBrightness", s.mazeFinder.minBrightness},
					   {"seed", s.mazeFinder.seed}};
	j["voronoiFill"] = {{"numSites", s.voronoiFill.numSites},
						{"hatchSpacing", s.voronoiFill.hatchSpacing},
						{"hatchAngle", s.voronoiFill.hatchAngle},
						{"minBrightness", s.voronoiFill.minBrightness},
						{"workSize", s.voronoiFill.workSize}};
	j["compositeFinder"] = {{"darkFinder", static_cast<int>(s.compositeFinder.darkFinder)},
							{"midFinder", static_cast<int>(s.compositeFinder.midFinder)},
							{"brightFinder", static_cast<int>(s.compositeFinder.brightFinder)},
							{"darkMaxBrightness", s.compositeFinder.darkMaxBrightness},
							{"midMaxBrightness", s.compositeFinder.midMaxBrightness},
							{"useMidRegion", s.compositeFinder.useMidRegion},
							{"useBrightRegion", s.compositeFinder.useBrightRegion}};
	j["paintStrokes"] = {{"brushWidthMm", s.paintStrokes.brushWidthMm},
						 {"strokeLenMin", s.paintStrokes.strokeLenMin},
						 {"strokeLenMax", s.paintStrokes.strokeLenMax},
						 {"angleJitterDeg", s.paintStrokes.angleJitterDeg},
						 {"direction", s.paintStrokes.direction},
						 {"fixedAngleDeg", s.paintStrokes.fixedAngleDeg},
						 {"overlap", s.paintStrokes.overlap},
						 {"orientation", s.paintStrokes.orientation}};
	j["curveFit"] = {{"threshold", s.curveFit.threshold},
					 {"invert", s.curveFit.invert},
					 {"despeckleArea", s.curveFit.despeckleArea},
					 {"simplifyTolerance", s.curveFit.simplifyTolerance},
					 {"fitError", s.curveFit.fitError},
					 {"cornerAngleDeg", s.curveFit.cornerAngleDeg},
					 {"handleMode", s.curveFit.handleMode}};
	j["stampProcess"] = {{"dither", s.stampProcess.dither},
						 {"invert", s.stampProcess.invert},
						 {"contrast", s.stampProcess.contrast},
						 {"blackPoint", s.stampProcess.blackPoint},
						 {"whitePoint", s.stampProcess.whitePoint},
						 {"useToolStampSize", s.stampProcess.useToolStampSize},
						 {"cellWMm", s.stampProcess.cellWMm},
						 {"cellHMm", s.stampProcess.cellHMm},
						 {"skipWhite", s.stampProcess.skipWhite},
						 {"excessZoneId", s.stampProcess.excessZoneId}};
	return true;
}

bool deserializeFinder(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CFinderSettings s;
	s.brushIndex = j.value("brushIndex", s.brushIndex);
	s.plotFinderType =
		clampFinderType(j.value("plotFinderType", static_cast<int>(s.plotFinderType)));
	if (j.contains("parallelHatch")) {
		const auto& p = j["parallelHatch"];
		s.parallelHatch.angle = p.value("angle", s.parallelHatch.angle);
		s.parallelHatch.lineSpacing = p.value("lineSpacing", s.parallelHatch.lineSpacing);
		s.parallelHatch.minBrightness = p.value("minBrightness", s.parallelHatch.minBrightness);
	}
	if (j.contains("sketchLines")) {
		const auto& p = j["sketchLines"];
		s.sketchLines.lineMinLength = p.value("lineMinLength", s.sketchLines.lineMinLength);
		s.sketchLines.lineMaxLength = p.value("lineMaxLength", s.sketchLines.lineMaxLength);
		s.sketchLines.angleTests = p.value("angleTests", s.sketchLines.angleTests);
		s.sketchLines.lineDensity = p.value("lineDensity", s.sketchLines.lineDensity);
		s.sketchLines.eraseMin = p.value("eraseMin", s.sketchLines.eraseMin);
		s.sketchLines.eraseMax = p.value("eraseMax", s.sketchLines.eraseMax);
		s.sketchLines.squiggleMin = p.value("squiggleMin", s.sketchLines.squiggleMin);
		s.sketchLines.squiggleMax = p.value("squiggleMax", s.sketchLines.squiggleMax);
		s.sketchLines.shouldLiftPen = p.value("shouldLiftPen", s.sketchLines.shouldLiftPen);
		s.sketchLines.plotResolution = p.value("plotResolution", s.sketchLines.plotResolution);
	}
	if (j.contains("crossHatch")) {
		const auto& p = j["crossHatch"];
		s.crossHatch.angle1 = p.value("angle1", s.crossHatch.angle1);
		s.crossHatch.angle2 = p.value("angle2", s.crossHatch.angle2);
		s.crossHatch.useSecondary = p.value("useSecondary", s.crossHatch.useSecondary);
		s.crossHatch.lineSpacing = p.value("lineSpacing", s.crossHatch.lineSpacing);
		s.crossHatch.minBrightness = p.value("minBrightness", s.crossHatch.minBrightness);
	}
	if (j.contains("gridFinder")) {
		const auto& p = j["gridFinder"];
		s.gridFinder.lineSpacing = p.value("lineSpacing", s.gridFinder.lineSpacing);
		s.gridFinder.minBrightness = p.value("minBrightness", s.gridFinder.minBrightness);
		s.gridFinder.drawHorizontal = p.value("drawHorizontal", s.gridFinder.drawHorizontal);
		s.gridFinder.drawVertical = p.value("drawVertical", s.gridFinder.drawVertical);
	}
	if (j.contains("potrace")) {
		const auto& p = j["potrace"];
		s.potrace.thresholdMin = p.value("thresholdMin", s.potrace.thresholdMin);
		s.potrace.thresholdMax = p.value("thresholdMax", s.potrace.thresholdMax);
		s.potrace.invert = p.value("invert", s.potrace.invert);
		s.potrace.turdsize = p.value("turdsize", s.potrace.turdsize);
		s.potrace.alphamax = p.value("alphamax", s.potrace.alphamax);
		s.potrace.opticurve = p.value("opticurve", s.potrace.opticurve);
		s.potrace.opttolerance = p.value("opttolerance", s.potrace.opttolerance);
		s.potrace.curveResolution = p.value("curveResolution", s.potrace.curveResolution);
		s.potrace.traceHoles = p.value("traceHoles", s.potrace.traceHoles);
		s.potrace.traceScale = p.value("traceScale", s.potrace.traceScale);
		s.potrace.outputPolylines = p.value("outputPolylines", s.potrace.outputPolylines);
	}
	if (j.contains("contours")) {
		const auto& p = j["contours"];
		s.contours.cannyLow = p.value("cannyLow", s.contours.cannyLow);
		s.contours.cannyHigh = p.value("cannyHigh", s.contours.cannyHigh);
		s.contours.minContourLen = p.value("minContourLen", s.contours.minContourLen);
	}
	if (j.contains("stippling")) {
		const auto& p = j["stippling"];
		s.stippling.dotSpacingMin = p.value("dotSpacingMin", s.stippling.dotSpacingMin);
		s.stippling.dotSpacingMax = p.value("dotSpacingMax", s.stippling.dotSpacingMax);
		s.stippling.dotRadius = p.value("dotRadius", s.stippling.dotRadius);
		s.stippling.iterations = p.value("iterations", s.stippling.iterations);
	}
	if (j.contains("sketchCurves")) {
		const auto& p = j["sketchCurves"];
		s.sketchCurves.lineMinLength = p.value("lineMinLength", s.sketchCurves.lineMinLength);
		s.sketchCurves.lineMaxLength = p.value("lineMaxLength", s.sketchCurves.lineMaxLength);
		s.sketchCurves.angleTests = p.value("angleTests", s.sketchCurves.angleTests);
		s.sketchCurves.lineDensity = p.value("lineDensity", s.sketchCurves.lineDensity);
		s.sketchCurves.eraseMin = p.value("eraseMin", s.sketchCurves.eraseMin);
		s.sketchCurves.eraseMax = p.value("eraseMax", s.sketchCurves.eraseMax);
		s.sketchCurves.squiggleMin = p.value("squiggleMin", s.sketchCurves.squiggleMin);
		s.sketchCurves.squiggleMax = p.value("squiggleMax", s.sketchCurves.squiggleMax);
		s.sketchCurves.shouldLiftPen = p.value("shouldLiftPen", s.sketchCurves.shouldLiftPen);
		s.sketchCurves.curviness = p.value("curviness", s.sketchCurves.curviness);
	}
	if (j.contains("sketchFlowField")) {
		const auto& p = j["sketchFlowField"];
		s.sketchFlowField.lineDensity = p.value("lineDensity", s.sketchFlowField.lineDensity);
		s.sketchFlowField.stepSizeMm = p.value("stepSizeMm", s.sketchFlowField.stepSizeMm);
		s.sketchFlowField.lineMinLength = p.value("lineMinLength", s.sketchFlowField.lineMinLength);
		s.sketchFlowField.lineMaxLength = p.value("lineMaxLength", s.sketchFlowField.lineMaxLength);
		s.sketchFlowField.shouldLiftPen = p.value("shouldLiftPen", s.sketchFlowField.shouldLiftPen);
		s.sketchFlowField.eraseMin = p.value("eraseMin", s.sketchFlowField.eraseMin);
		s.sketchFlowField.eraseMax = p.value("eraseMax", s.sketchFlowField.eraseMax);
		s.sketchFlowField.followGradient =
			p.value("followGradient", s.sketchFlowField.followGradient);
	}
	if (j.contains("streamlineHatch")) {
		const auto& p = j["streamlineHatch"];
		s.streamlineHatch.seedSpacing = p.value("seedSpacing", s.streamlineHatch.seedSpacing);
		s.streamlineHatch.stepSizeMm = p.value("stepSizeMm", s.streamlineHatch.stepSizeMm);
		s.streamlineHatch.lineMinLength = p.value("lineMinLength", s.streamlineHatch.lineMinLength);
		s.streamlineHatch.lineMaxLength = p.value("lineMaxLength", s.streamlineHatch.lineMaxLength);
		s.streamlineHatch.followGradient =
			p.value("followGradient", s.streamlineHatch.followGradient);
		s.streamlineHatch.minBrightness = p.value("minBrightness", s.streamlineHatch.minBrightness);
	}
	if (j.contains("adaptiveHatch")) {
		const auto& p = j["adaptiveHatch"];
		s.adaptiveHatch.angle = p.value("angle", s.adaptiveHatch.angle);
		s.adaptiveHatch.minSpacing = p.value("minSpacing", s.adaptiveHatch.minSpacing);
		s.adaptiveHatch.maxSpacing = p.value("maxSpacing", s.adaptiveHatch.maxSpacing);
		s.adaptiveHatch.brightnessCurve =
			p.value("brightnessCurve", s.adaptiveHatch.brightnessCurve);
		s.adaptiveHatch.minBrightness = p.value("minBrightness", s.adaptiveHatch.minBrightness);
	}
	if (j.contains("spiral")) {
		const auto& p = j["spiral"];
		s.spiral.ringSpacing = p.value("ringSpacing", s.spiral.ringSpacing);
		s.spiral.amplitude = p.value("amplitude", s.spiral.amplitude);
		s.spiral.velocity = p.value("velocity", s.spiral.velocity);
		s.spiral.centreX = p.value("centreX", s.spiral.centreX);
		s.spiral.centreY = p.value("centreY", s.spiral.centreY);
		s.spiral.spiralSize = p.value("spiralSize", s.spiral.spiralSize);
		s.spiral.ignoreWhite = p.value("ignoreWhite", s.spiral.ignoreWhite);
	}
	if (j.contains("archimedeanSpiral")) {
		const auto& p = j["archimedeanSpiral"];
		s.archimedeanSpiral.ringSpacing = p.value("ringSpacing", s.archimedeanSpiral.ringSpacing);
		s.archimedeanSpiral.centreX = p.value("centreX", s.archimedeanSpiral.centreX);
		s.archimedeanSpiral.centreY = p.value("centreY", s.archimedeanSpiral.centreY);
		s.archimedeanSpiral.spiralSize = p.value("spiralSize", s.archimedeanSpiral.spiralSize);
		s.archimedeanSpiral.angleStep = p.value("angleStep", s.archimedeanSpiral.angleStep);
		s.archimedeanSpiral.ignoreWhite = p.value("ignoreWhite", s.archimedeanSpiral.ignoreWhite);
	}
	if (j.contains("logarithmicSpiral")) {
		const auto& p = j["logarithmicSpiral"];
		s.logarithmicSpiral.growthRate = p.value("growthRate", s.logarithmicSpiral.growthRate);
		s.logarithmicSpiral.startRadius = p.value("startRadius", s.logarithmicSpiral.startRadius);
		s.logarithmicSpiral.centreX = p.value("centreX", s.logarithmicSpiral.centreX);
		s.logarithmicSpiral.centreY = p.value("centreY", s.logarithmicSpiral.centreY);
		s.logarithmicSpiral.spiralSize = p.value("spiralSize", s.logarithmicSpiral.spiralSize);
		s.logarithmicSpiral.angleStep = p.value("angleStep", s.logarithmicSpiral.angleStep);
		s.logarithmicSpiral.ignoreWhite = p.value("ignoreWhite", s.logarithmicSpiral.ignoreWhite);
	}
	if (j.contains("adaptiveSpiral")) {
		const auto& p = j["adaptiveSpiral"];
		s.adaptiveSpiral.ringSpacing = p.value("ringSpacing", s.adaptiveSpiral.ringSpacing);
		s.adaptiveSpiral.centreX = p.value("centreX", s.adaptiveSpiral.centreX);
		s.adaptiveSpiral.centreY = p.value("centreY", s.adaptiveSpiral.centreY);
		s.adaptiveSpiral.spiralSize = p.value("spiralSize", s.adaptiveSpiral.spiralSize);
		s.adaptiveSpiral.minAngleStep = p.value("minAngleStep", s.adaptiveSpiral.minAngleStep);
		s.adaptiveSpiral.maxAngleStep = p.value("maxAngleStep", s.adaptiveSpiral.maxAngleStep);
		s.adaptiveSpiral.brightnessCurve =
			p.value("brightnessCurve", s.adaptiveSpiral.brightnessCurve);
		s.adaptiveSpiral.ignoreWhite = p.value("ignoreWhite", s.adaptiveSpiral.ignoreWhite);
	}
	if (j.contains("sketchSobelEdges")) {
		const auto& p = j["sketchSobelEdges"];
		s.sketchSobelEdges.cannyLow = p.value("cannyLow", s.sketchSobelEdges.cannyLow);
		s.sketchSobelEdges.cannyHigh = p.value("cannyHigh", s.sketchSobelEdges.cannyHigh);
		s.sketchSobelEdges.hatchLength = p.value("hatchLength", s.sketchSobelEdges.hatchLength);
		s.sketchSobelEdges.hatchSpacing = p.value("hatchSpacing", s.sketchSobelEdges.hatchSpacing);
		s.sketchSobelEdges.hatchLayers = p.value("hatchLayers", s.sketchSobelEdges.hatchLayers);
		s.sketchSobelEdges.minEdgeMm = p.value("minEdgeMm", s.sketchSobelEdges.minEdgeMm);
	}
	if (j.contains("voronoiStippling")) {
		const auto& p = j["voronoiStippling"];
		s.voronoiStippling.maxSites = p.value("maxSites", s.voronoiStippling.maxSites);
		s.voronoiStippling.iterations = p.value("iterations", s.voronoiStippling.iterations);
		s.voronoiStippling.workSize = p.value("workSize", s.voronoiStippling.workSize);
		s.voronoiStippling.dotRadius = p.value("dotRadius", s.voronoiStippling.dotRadius);
		s.voronoiStippling.minBrightness =
			p.value("minBrightness", s.voronoiStippling.minBrightness);
	}
	if (j.contains("mazeFinder")) {
		const auto& p = j["mazeFinder"];
		s.mazeFinder.cellSizeMm = p.value("cellSizeMm", s.mazeFinder.cellSizeMm);
		s.mazeFinder.minBrightness = p.value("minBrightness", s.mazeFinder.minBrightness);
		s.mazeFinder.seed = p.value("seed", s.mazeFinder.seed);
	}
	if (j.contains("voronoiFill")) {
		const auto& p = j["voronoiFill"];
		s.voronoiFill.numSites = p.value("numSites", s.voronoiFill.numSites);
		s.voronoiFill.hatchSpacing = p.value("hatchSpacing", s.voronoiFill.hatchSpacing);
		s.voronoiFill.hatchAngle = p.value("hatchAngle", s.voronoiFill.hatchAngle);
		s.voronoiFill.minBrightness = p.value("minBrightness", s.voronoiFill.minBrightness);
		s.voronoiFill.workSize = p.value("workSize", s.voronoiFill.workSize);
	}
	if (j.contains("compositeFinder")) {
		const auto& p = j["compositeFinder"];
		s.compositeFinder.darkFinder =
			clampFinderType(p.value("darkFinder", static_cast<int>(s.compositeFinder.darkFinder)));
		s.compositeFinder.midFinder =
			clampFinderType(p.value("midFinder", static_cast<int>(s.compositeFinder.midFinder)));
		s.compositeFinder.brightFinder = clampFinderType(
			p.value("brightFinder", static_cast<int>(s.compositeFinder.brightFinder)));
		s.compositeFinder.darkMaxBrightness =
			p.value("darkMaxBrightness", s.compositeFinder.darkMaxBrightness);
		s.compositeFinder.midMaxBrightness =
			p.value("midMaxBrightness", s.compositeFinder.midMaxBrightness);
		s.compositeFinder.useMidRegion = p.value("useMidRegion", s.compositeFinder.useMidRegion);
		s.compositeFinder.useBrightRegion =
			p.value("useBrightRegion", s.compositeFinder.useBrightRegion);
	}
	if (j.contains("paintStrokes")) {
		const auto& p = j["paintStrokes"];
		s.paintStrokes.brushWidthMm = p.value("brushWidthMm", s.paintStrokes.brushWidthMm);
		s.paintStrokes.strokeLenMin = p.value("strokeLenMin", s.paintStrokes.strokeLenMin);
		s.paintStrokes.strokeLenMax = p.value("strokeLenMax", s.paintStrokes.strokeLenMax);
		s.paintStrokes.angleJitterDeg = p.value("angleJitterDeg", s.paintStrokes.angleJitterDeg);
		s.paintStrokes.direction = p.value("direction", s.paintStrokes.direction);
		s.paintStrokes.fixedAngleDeg = p.value("fixedAngleDeg", s.paintStrokes.fixedAngleDeg);
		s.paintStrokes.overlap = p.value("overlap", s.paintStrokes.overlap);
		s.paintStrokes.orientation = p.value("orientation", s.paintStrokes.orientation);
	}
	if (j.contains("curveFit")) {
		const auto& p = j["curveFit"];
		s.curveFit.threshold = p.value("threshold", s.curveFit.threshold);
		s.curveFit.invert = p.value("invert", s.curveFit.invert);
		s.curveFit.despeckleArea = p.value("despeckleArea", s.curveFit.despeckleArea);
		s.curveFit.simplifyTolerance = p.value("simplifyTolerance", s.curveFit.simplifyTolerance);
		s.curveFit.fitError = p.value("fitError", s.curveFit.fitError);
		s.curveFit.cornerAngleDeg = p.value("cornerAngleDeg", s.curveFit.cornerAngleDeg);
		s.curveFit.handleMode = p.value("handleMode", s.curveFit.handleMode);
	}
	if (j.contains("stampProcess")) {
		const auto& p = j["stampProcess"];
		s.stampProcess.dither = p.value("dither", s.stampProcess.dither);
		s.stampProcess.invert = p.value("invert", s.stampProcess.invert);
		s.stampProcess.contrast = p.value("contrast", s.stampProcess.contrast);
		s.stampProcess.blackPoint = p.value("blackPoint", s.stampProcess.blackPoint);
		s.stampProcess.whitePoint = p.value("whitePoint", s.stampProcess.whitePoint);
		s.stampProcess.useToolStampSize =
			p.value("useToolStampSize", s.stampProcess.useToolStampSize);
		s.stampProcess.cellWMm = p.value("cellWMm", s.stampProcess.cellWMm);
		s.stampProcess.cellHMm = p.value("cellHMm", s.stampProcess.cellHMm);
		s.stampProcess.skipWhite = p.value("skipWhite", s.stampProcess.skipWhite);
		s.stampProcess.excessZoneId = p.value("excessZoneId", s.stampProcess.excessZoneId);
	}
	reg.emplace_or_replace<ecs::CFinderSettings>(e, s);
	return true;
}

bool serializeRaster(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CWorkingRaster>(e)) {
		return false;
	}
	const auto& r = reg.get<ecs::CWorkingRaster>(e);
	// Persist frame only - pixel bytes reload from source / regenerate.
	j["w"] = r.w;
	j["h"] = r.h;
	j["drawX"] = r.drawX;
	j["drawY"] = r.drawY;
	j["drawW"] = r.drawW;
	j["drawH"] = r.drawH;
	if (!r.sourcePath.empty()) {
		j["sourcePath"] = r.sourcePath;
	}
	return true;
}

bool deserializeRaster(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CWorkingRaster r;
	r.w = j.value("w", r.w);
	r.h = j.value("h", r.h);
	r.drawX = j.value("drawX", r.drawX);
	r.drawY = j.value("drawY", r.drawY);
	r.drawW = j.value("drawW", r.drawW);
	r.drawH = j.value("drawH", r.drawH);
	r.sourcePath = j.value("sourcePath", r.sourcePath);
	reg.emplace_or_replace<ecs::CWorkingRaster>(e, std::move(r));
	return true;
}

bool serializeStampPreview(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CStampPreview>(e)) {
		return false;
	}
	const auto& p = reg.get<ecs::CStampPreview>(e);
	// Frame / grid meta only - cells rebuild from working raster + process + die.
	j["cols"] = p.cols;
	j["rows"] = p.rows;
	j["cellW"] = p.cellW;
	j["cellH"] = p.cellH;
	j["drawX"] = p.drawX;
	j["drawY"] = p.drawY;
	j["drawW"] = p.drawW;
	j["drawH"] = p.drawH;
	return true;
}

bool deserializeStampPreview(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CStampPreview p;
	p.cols = j.value("cols", p.cols);
	p.rows = j.value("rows", p.rows);
	p.cellW = j.value("cellW", p.cellW);
	p.cellH = j.value("cellH", p.cellH);
	p.drawX = j.value("drawX", p.drawX);
	p.drawY = j.value("drawY", p.drawY);
	p.drawW = j.value("drawW", p.drawW);
	p.drawH = j.value("drawH", p.drawH);
	p.inputKey = 0; // force rebuild after load
	reg.emplace_or_replace<ecs::CStampPreview>(e, std::move(p));
	return true;
}

bool serializePipeline(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPlotPipeline>(e)) {
		return false;
	}
	const auto& pipe = reg.get<ecs::CPlotPipeline>(e);
	ordered_json steps = ordered_json::array();
	for (const auto& s : pipe.steps) {
		steps.push_back({{"processorId", s.processorId},
						 {"enabled", s.enabled},
						 {"optionsJson", s.optionsJson}});
	}
	j["steps"] = std::move(steps);
	return true;
}

bool deserializePipeline(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPlotPipeline pipe;
	if (j.contains("steps") && j["steps"].is_array()) {
		for (const auto& s : j["steps"]) {
			ecs::CPipelineStep step;
			step.processorId = s.value("processorId", step.processorId);
			step.enabled = s.value("enabled", step.enabled);
			step.optionsJson = s.value("optionsJson", step.optionsJson);
			pipe.steps.push_back(std::move(step));
		}
	}
	if (pipe.steps.empty()) {
		pipe.ensureDefaults();
	}
	reg.emplace_or_replace<ecs::CPlotPipeline>(e, std::move(pipe));
	return true;
}

bool serializeCropmarks(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CCropmarkSettings>(e)) {
		return false;
	}
	const auto& c = reg.get<ecs::CCropmarkSettings>(e);
	j["enabled"] = c.enabled;
	j["lengthMm"] = c.lengthMm;
	j["insetMm"] = c.insetMm;
	j["outward"] = c.outward;
	return true;
}

bool deserializeCropmarks(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCropmarkSettings c;
	c.enabled = j.value("enabled", c.enabled);
	c.lengthMm = j.value("lengthMm", c.lengthMm);
	c.insetMm = j.value("insetMm", c.insetMm);
	c.outward = j.value("outward", true);
	reg.emplace_or_replace<ecs::CCropmarkSettings>(e, c);
	return true;
}

bool serializeBorder(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CBorderSettings>(e)) {
		return false;
	}
	const auto& c = reg.get<ecs::CBorderSettings>(e);
	j["enabled"] = c.enabled;
	j["insetMm"] = c.insetMm;
	j["loopCount"] = c.loopCount;
	j["loopSpacingMm"] = c.loopSpacingMm;
	return true;
}

bool deserializeBorder(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CBorderSettings c;
	c.enabled = j.value("enabled", c.enabled);
	c.insetMm = j.value("insetMm", c.insetMm);
	c.loopCount = j.value("loopCount", c.loopCount);
	c.loopSpacingMm = j.value("loopSpacingMm", c.loopSpacingMm);
	reg.emplace_or_replace<ecs::CBorderSettings>(e, c);
	return true;
}

bool serializeGrid(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CGridSettings>(e)) {
		return false;
	}
	const auto& c = reg.get<ecs::CGridSettings>(e);
	j["enabled"] = c.enabled;
	j["horizontal"] = c.horizontal;
	j["vertical"] = c.vertical;
	j["insetMm"] = c.insetMm;
	j["spacingXMm"] = c.spacingXMm;
	j["spacingYMm"] = c.spacingYMm;
	j["asRects"] = c.asRects;
	return true;
}

bool deserializeGrid(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CGridSettings c;
	c.enabled = j.value("enabled", c.enabled);
	c.horizontal = j.value("horizontal", c.horizontal);
	c.vertical = j.value("vertical", c.vertical);
	c.insetMm = j.value("insetMm", c.insetMm);
	c.spacingXMm = j.value("spacingXMm", c.spacingXMm);
	c.spacingYMm = j.value("spacingYMm", c.spacingYMm);
	c.asRects = j.value("asRects", c.asRects);
	reg.emplace_or_replace<ecs::CGridSettings>(e, c);
	return true;
}

bool serializePathEdit(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPathEditSelection>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CPathEditSelection>(e);
	j["layerIndex"] = s.layerIndex;
	j["pathIndex"] = s.pathIndex;
	j["commandIndex"] = s.commandIndex;
	j["pathIndices"] = s.pathIndices;
	j["layerIndices"] = s.layerIndices;
	j["textIndex"] = s.textIndex;
	return true;
}

bool deserializePathEdit(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPathEditSelection s;
	s.layerIndex = j.value("layerIndex", s.layerIndex);
	s.pathIndex = j.value("pathIndex", s.pathIndex);
	s.commandIndex = j.value("commandIndex", s.commandIndex);
	s.textIndex = j.value("textIndex", s.textIndex);
	if (j.contains("pathIndices") && j["pathIndices"].is_array()) {
		s.pathIndices = j["pathIndices"].get<std::vector<int>>();
	} else if (s.pathIndex >= 0) {
		s.pathIndices = {s.pathIndex};
	}
	if (j.contains("layerIndices") && j["layerIndices"].is_array()) {
		s.layerIndices = j["layerIndices"].get<std::vector<int>>();
	} else if (!s.pathIndices.empty()) {
		s.layerIndices.assign(s.pathIndices.size(), s.layerIndex);
	}
	reg.emplace_or_replace<ecs::CPathEditSelection>(e, s);
	return true;
}

bool serializeTexts(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CTexts>(e)) {
		return false;
	}
	const auto& bag = reg.get<ecs::CTexts>(e);
	ordered_json items = ordered_json::array();
	for (const auto& t : bag.items) {
		ordered_json o;
		o["text"] = t.text;
		o["fontPath"] = t.fontPath;
		o["size"] = t.size;
		o["baseline"] = vec2ToJson(t.baseline);
		o["rotationDegrees"] = t.rotationDegrees;
		o["rgba"] = vec4ToJson(t.rgba);
		o["pathIndex"] = t.pathIndex;
		if (!t.pathHref.empty()) {
			o["pathHref"] = t.pathHref;
		}
		o["startOffset"] = t.startOffset;
		o["tracking"] = t.tracking;
		if (!t.clipId.empty()) {
			o["clipId"] = t.clipId;
		}
		items.push_back(std::move(o));
	}
	j["items"] = std::move(items);
	return true;
}

bool deserializeTexts(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CTexts bag;
	if (j.contains("items") && j["items"].is_array()) {
		for (const auto& o : j["items"]) {
			ecs::TextItem t;
			t.text = o.value("text", o.value("utf8", t.text));
			t.fontPath = o.value("fontPath", o.value("fontName", t.fontPath));
			// "sizeMm" / "baselineMm" are the pre-1.1 document format keys.
			t.size = o.value("size", o.value("sizeMm", t.size));
			if (o.contains("baseline")) {
				t.baseline = vec2FromJson(o["baseline"], t.baseline);
			} else if (o.contains("baselineMm")) {
				t.baseline = vec2FromJson(o["baselineMm"], t.baseline);
			}
			t.rotationDegrees = o.value("rotationDegrees", t.rotationDegrees);
			if (o.contains("rgba")) {
				t.rgba = vec4FromJson(o["rgba"], t.rgba);
			} else if (o.contains("fill")) {
				t.rgba = vec4FromJson(o["fill"], t.rgba);
			}
			t.pathIndex = o.value("pathIndex", t.pathIndex);
			t.pathHref = o.value("pathHref", t.pathHref);
			t.startOffset = o.value("startOffset", t.startOffset);
			t.tracking = o.value("tracking", t.tracking);
			t.clipId = o.value("clipId", t.clipId);
			bag.items.push_back(std::move(t));
		}
	}
	reg.emplace_or_replace<ecs::CTexts>(e, std::move(bag));
	return true;
}

bool serializeImages(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CImages>(e)) {
		return false;
	}
	const auto& bag = reg.get<ecs::CImages>(e);
	ordered_json items = ordered_json::array();
	for (const auto& img : bag.items) {
		ordered_json o;
		o["href"] = img.href;
		o["pos"] = vec2ToJson(img.pos);
		o["size"] = vec2ToJson(img.size);
		o["opacity"] = img.opacity;
		items.push_back(std::move(o));
	}
	j["items"] = std::move(items);
	return true;
}

bool deserializeImages(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CImages bag;
	if (j.contains("items") && j["items"].is_array()) {
		for (const auto& o : j["items"]) {
			ecs::ImageItem img;
			img.href = o.value("href", img.href);
			if (o.contains("pos")) {
				img.pos = vec2FromJson(o["pos"], img.pos);
			}
			if (o.contains("size")) {
				img.size = vec2FromJson(o["size"], img.size);
			}
			img.opacity = o.value("opacity", img.opacity);
			bag.items.push_back(std::move(img));
		}
	}
	reg.emplace_or_replace<ecs::CImages>(e, std::move(bag));
	return true;
}

bool serializeToolPaint(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CToolPaint>(e)) {
		return false;
	}
	const auto& t = reg.get<ecs::CToolPaint>(e);
	j["fill"] = vec4ToJson(t.fill);
	j["stroke"] = vec4ToJson(t.stroke);
	j["active"] = t.active;
	j["filled"] = t.filled;
	j["stroked"] = t.stroked;
	j["strokeWidthMm"] = t.strokeWidthMm;
	return true;
}

bool deserializeToolPaint(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CToolPaint t;
	if (j.contains("fill")) {
		t.fill = vec4FromJson(j["fill"], t.fill);
	}
	if (j.contains("stroke")) {
		t.stroke = vec4FromJson(j["stroke"], t.stroke);
	}
	t.active = j.value("active", t.active);
	t.filled = j.value("filled", t.filled);
	t.stroked = j.value("stroked", t.stroked);
	t.strokeWidthMm = j.value("strokeWidthMm", t.strokeWidthMm);
	reg.emplace_or_replace<ecs::CToolPaint>(e, t);
	return true;
}

bool serializeToolpath3D(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CToolpath3DPreview>(e)) {
		return false;
	}
	const auto& v = reg.get<ecs::CToolpath3DPreview>(e);
	j["zExaggeration"] = v.zExaggeration;
	j["showTravels"] = v.showTravels;
	j["showDraw"] = v.showDraw;
	j["showZones"] = v.showZones;
	j["showModels"] = v.showModels;
	j["showPaper"] = v.showPaper;
	j["showEnvelope"] = v.showEnvelope;
	j["showStampMarks"] = v.showStampMarks;
	j["lineWidth"] = v.lineWidth;
	j["speedHeatmap"] = v.speedHeatmap;
	j["brushTouch"] = v.brushTouch;
	j["hiddenWorkzoneIds"] = v.hiddenWorkzoneIds;
	return true;
}

bool deserializeToolpath3D(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CToolpath3DPreview v;
	v.zExaggeration = j.value("zExaggeration", v.zExaggeration);
	v.showTravels = j.value("showTravels", v.showTravels);
	v.showDraw = j.value("showDraw", v.showDraw);
	v.showZones = j.value("showZones", v.showZones);
	v.showModels = j.value("showModels", v.showModels);
	v.showPaper = j.value("showPaper", v.showPaper);
	v.showEnvelope = j.value("showEnvelope", v.showEnvelope);
	v.showStampMarks = j.value("showStampMarks", v.showStampMarks);
	v.lineWidth = j.value("lineWidth", v.lineWidth);
	v.speedHeatmap = j.value("speedHeatmap", v.speedHeatmap);
	v.brushTouch = j.value("brushTouch", v.brushTouch);
	if (j.contains("hiddenWorkzoneIds") && j["hiddenWorkzoneIds"].is_array()) {
		for (const auto& id : j["hiddenWorkzoneIds"]) {
			if (id.is_string()) {
				v.hiddenWorkzoneIds.push_back(id.get<std::string>());
			}
		}
	}
	reg.emplace_or_replace<ecs::CToolpath3DPreview>(e, v);
	return true;
}

} // namespace

void registerProjectSerializers(project::ComponentSerializerRegistry& registry) {
	// Pull EnttMingwForce.cpp into the link (static libs drop unreferenced TUs).
	forcePlotEnttViewSymbols();

	// Page trim is `CPage` / `rig.layout.page` (shared with Relay).
	// Everything else here is `x.rigkit.*`.
	addSerializer<ecs::CPaths>(registry, "Paths", "x.rigkit.paths", serializePaths,
							   deserializePaths);
	addSerializer<ecs::CTexts>(registry, "Texts", "x.rigkit.texts", serializeTexts,
							   deserializeTexts);
	addSerializer<ecs::CImages>(registry, "Images", "x.rigkit.images", serializeImages,
								deserializeImages);
	addSerializer<ecs::CToolPaint>(registry, "ToolPaint", "x.rigkit.tool_paint", serializeToolPaint,
								   deserializeToolPaint);
	addSerializer<ecs::CPaintLibrary>(registry, "PaintLibrary", "x.rigkit.paint_library",
									  serializePaintLibrary, deserializePaintLibrary);
	addSerializer<ecs::CFillLibrary>(registry, "FillLibrary", "x.rigkit.fill_library",
									 serializeFillLibrary, deserializeFillLibrary);
	addSerializer<ecs::CResourceLibrary>(registry, "ResourceLibrary", "x.rigkit.resource_library",
										 serializeResourceLibrary, deserializeResourceLibrary);
	addSerializer<ecs::CImportOptions>(registry, "ImportOptions", "x.rigkit.import_options",
									   serializeImportOptions, deserializeImportOptions);
	addSerializer<ecs::CPlotLayer>(registry, "PlotLayer", "x.rigkit.plot_layer", serializePlotLayer,
								   deserializePlotLayer);
	addSerializer<ecs::CCompositePass>(registry, "CompositePass", "x.rigkit.composite_pass",
									   serializeCompositePass, deserializeCompositePass);
	addSerializer<ecs::CLayerEffects>(registry, "LayerEffects", "x.rigkit.layer_effects",
									  serializeLayerEffects, deserializeLayerEffects);
	addSerializer<ecs::CPlotDoc>(registry, "PlotDoc", "x.rigkit.plot_doc", serializePlotDoc,
								 deserializePlotDoc);
	addSerializer<ecs::CPlotDocRef>(registry, "PlotDocRef", "x.rigkit.plot_doc_ref",
									serializePlotDocRef, deserializePlotDocRef);
	addSerializer<ecs::CToolSettings>(registry, "ToolSettings", "x.rigkit.tool_settings",
									  serializeTool, deserializeTool);
	addSerializer<ecs::CBrush>(registry, "Brush", "x.rigkit.paint_brush", serializeBrush,
							   deserializeBrush);
	addSerializer<ecs::CArtboard>(registry, "Artboard", "x.rigkit.artboard", serializeFixtureBoard,
								  deserializeFixtureBoard);
	addSerializer<ecs::CArtboardFixture>(registry, "ArtboardFixture", "x.rigkit.artboard_fixture",
										 serializeFixture, deserializeFixture);
	addSerializer<ecs::CSnippet>(registry, "Snippet", "x.rigkit.snippet", serializeSnippet,
								 deserializeSnippet);
	addSerializer<ecs::CDocToMachine>(registry, "DocToMachine", "x.rigkit.doc_to_machine",
									  serializeDocToMachine, deserializeDocToMachine);
	addSerializer<ecs::CBed>(registry, "Bed", "x.rigkit.bed", serializeBed, deserializeBed);
	addSerializer<ecs::CSourcePlacement>(registry, "SourcePlacement", "x.rigkit.source_placement",
										 serializePlacement, deserializePlacement);
	addSerializer<ecs::CToolpathStats>(registry, "ToolpathStats", "x.rigkit.toolpath_stats",
									   serializeStats, deserializeStats);
	addSerializer<ecs::CFinderSettings>(registry, "FinderSettings", "x.rigkit.finder_settings",
										serializeFinder, deserializeFinder);
	addSerializer<ecs::CWorkingRaster>(registry, "WorkingRaster", "x.rigkit.working_raster",
									   serializeRaster, deserializeRaster);
	addSerializer<ecs::CStampPreview>(registry, "StampPreview", "x.rigkit.stamp_preview",
									  serializeStampPreview, deserializeStampPreview);
	addSerializer<ecs::CPlotPipeline>(registry, "PlotPipeline", "x.rigkit.plot_pipeline",
									  serializePipeline, deserializePipeline);
	addSerializer<ecs::CCropmarkSettings>(registry, "CropmarkSettings",
										  "x.rigkit.cropmark_settings", serializeCropmarks,
										  deserializeCropmarks);
	addSerializer<ecs::CBorderSettings>(registry, "BorderSettings", "x.rigkit.border_settings",
										serializeBorder, deserializeBorder);
	addSerializer<ecs::CGridSettings>(registry, "GridSettings", "x.rigkit.grid_settings",
									  serializeGrid, deserializeGrid);
	addSerializer<ecs::CToolpath3DPreview>(registry, "Toolpath3DPreview",
										   "x.rigkit.toolpath3d_preview", serializeToolpath3D,
										   deserializeToolpath3D);
	addSerializer<ecs::CPathEditSelection>(registry, "PathEditSelection",
										   "x.rigkit.path_edit_selection", serializePathEdit,
										   deserializePathEdit);
}

} // namespace plot
} // namespace rigkit
