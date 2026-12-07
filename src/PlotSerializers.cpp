#include "PlotSerializers.h"

#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CBed.h"
#include "CBedView.h"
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
#include "CPathEditSelection.h"
#include "CPaths.h"
#include "CVectorDoc.h"
#include "CPlotLayer.h"
#include "CPlotPipeline.h"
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
#include "CAnchor.h"
#include "FaceInsets.h"
#include "FillStyleIo.h"
#include "FinderSettingsIo.h"
#include "LengthUnit.h"
#include "MachineAxesIo.h"
#include "ToolSettingsIo.h"
#include "core/TypeJson.h"
#include "core/json.h"

#include <algorithm>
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
	j["pathNoFlip"] = bag.pathNoFlip;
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
	if (j.contains("pathNoFlip") && j["pathNoFlip"].is_array()) {
		bag.pathNoFlip = j["pathNoFlip"].get<std::vector<uint8_t>>();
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
	j["dxfExportVersion"] = o.dxfExportVersion;
	j["dxfExportSplinesAsSplines"] = o.dxfExportSplinesAsSplines;
	j["dxfExportCurvesAsPolylines"] = o.dxfExportCurvesAsPolylines;
	j["dxfExportMergeEndpoints"] = o.dxfExportMergeEndpoints;
	j["dxfExportMergeTolMm"] = o.dxfExportMergeTolMm;
	j["dxfExportHiddenLayers"] = o.dxfExportHiddenLayers;
	j["dxfExportScale"] = o.dxfExportScale;
	j["dxfExportPromoteCircles"] = o.dxfExportPromoteCircles;
	j["dxfExportPromoteArcs"] = o.dxfExportPromoteArcs;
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
	o.dxfExportVersion = std::clamp(j.value("dxfExportVersion", o.dxfExportVersion), 0,
									ecs::kDxfExportVersionCount - 1);
	o.dxfExportSplinesAsSplines =
		j.value("dxfExportSplinesAsSplines", o.dxfExportSplinesAsSplines);
	o.dxfExportCurvesAsPolylines =
		j.value("dxfExportCurvesAsPolylines", o.dxfExportCurvesAsPolylines);
	o.dxfExportMergeEndpoints = j.value("dxfExportMergeEndpoints", o.dxfExportMergeEndpoints);
	o.dxfExportMergeTolMm = j.value("dxfExportMergeTolMm", o.dxfExportMergeTolMm);
	o.dxfExportHiddenLayers = j.value("dxfExportHiddenLayers", o.dxfExportHiddenLayers);
	o.dxfExportScale = j.value("dxfExportScale", o.dxfExportScale);
	o.dxfExportPromoteCircles = j.value("dxfExportPromoteCircles", o.dxfExportPromoteCircles);
	o.dxfExportPromoteArcs = j.value("dxfExportPromoteArcs", o.dxfExportPromoteArcs);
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
	j["padZoneId"] = l.padZoneId;
	j["pauseBefore"] = l.pauseBefore;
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
	l.padZoneId = j.value("padZoneId", l.padZoneId);
	l.pauseBefore = j.value("pauseBefore", l.pauseBefore);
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

void readFaceInsets(const ordered_json& src, project::FaceInsets& dst) {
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
	project::expandFaceInsets(src, dst);
}

ordered_json faceInsetsToJson(const project::FaceInsets& m) {
	ordered_json j{{"top", m.top}, {"right", m.right}, {"bottom", m.bottom}, {"left", m.left}};
	if (m.floor != 0.f || m.ceiling != 0.f) {
		j["floor"] = m.floor;
		j["ceiling"] = m.ceiling;
	}
	return j;
}

/// Legacy: margins used to ride the artboard JSON; stash until the fixture codec runs.
struct PendingBoardMargins {
	project::FaceInsets margins;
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
	j["originAnchor"] = ecs::CAnchor::pointToId(a.originAnchor);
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
		a.originAnchor = ecs::CAnchor::pointFromId(j["originAnchor"].get<std::string>());
	}
	if (j.contains("margins")) {
		project::FaceInsets pending;
		readFaceInsets(j["margins"], pending);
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

bool serializeVectorDoc(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CVectorDoc>(e)) {
		return false;
	}
	auto& d = reg.get<ecs::CVectorDoc>(e);
	j["name"] = d.name;
	j["displayUnit"] = ecs::lengthUnitSuffix(d.displayUnit);
	j["sourcePath"] = d.sourcePath;
	j["workingSvgPath"] = d.workingSvgPath;
	j["docId"] = d.docId;
	j["activeLayerIndex"] = d.activeLayerIndex;
	j["workspaceId"] = d.workspaceId;
	j["offsetX"] = d.offsetX;
	j["offsetY"] = d.offsetY;
	j["offsetZ"] = d.offsetZ;
	j["originHeight"] = ecs::CAnchor::heightToId(d.originHeight);
	j["flattenTolMm"] = d.flattenTolMm;
	return true;
}

bool deserializeVectorDoc(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CVectorDoc d;
	d.name = j.value("name", d.name);
	if (j.contains("displayUnit") && j["displayUnit"].is_string()) {
		d.displayUnit =
			ecs::lengthUnitFromString(j["displayUnit"].get<std::string>(), d.displayUnit);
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
		d.originHeight = ecs::CAnchor::heightFromId(j["originHeight"].get<std::string>());
	}
	d.flattenTolMm = j.value("flattenTolMm", d.flattenTolMm);
	reg.emplace_or_replace<ecs::CVectorDoc>(e, d);
	return true;
}

bool serializeVectorDocRef(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CVectorDocRef>(e)) {
		return false;
	}
	j["docId"] = reg.get<ecs::CVectorDocRef>(e).docId;
	return true;
}

bool deserializeVectorDocRef(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CVectorDocRef r;
	r.docId = j.value("docId", r.docId);
	reg.emplace_or_replace<ecs::CVectorDocRef>(e, r);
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
	j["originHeight"] = ecs::CAnchor::heightToId(f.originHeight);
	j["margins"] = faceInsetsToJson(f.margins);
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
		f.originHeight = ecs::CAnchor::heightFromId(j["originHeight"].get<std::string>());
	}
	if (j.contains("margins")) {
		readFaceInsets(j["margins"], f.margins);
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

bool serializeFinder(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CFinderSettings>(e)) {
		return false;
	}
	json fields;
	finderSettingsToJson(reg.get<ecs::CFinderSettings>(e), fields);
	for (auto it = fields.begin(); it != fields.end(); ++it) {
		j[it.key()] = *it;
	}
	return true;
}

bool deserializeFinder(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CFinderSettings s;
	finderSettingsFromJson(json(j), s);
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
		if (t.startOffsetMode == ecs::TextItem::OffsetMode::Ratio) {
			o["startOffsetMode"] = "ratio";
		}
		if (t.method == ecs::TextItem::Method::Stretch) {
			o["method"] = "stretch";
		}
		if (t.spacing == ecs::TextItem::Spacing::Auto) {
			o["spacing"] = "auto";
		}
		if (t.side == ecs::TextItem::Side::Right) {
			o["side"] = "right";
		}
		if (t.anchor == ecs::TextItem::Anchor::Middle) {
			o["anchor"] = "middle";
		} else if (t.anchor == ecs::TextItem::Anchor::End) {
			o["anchor"] = "end";
		}
		if (t.writingMode == ecs::TextItem::WritingMode::VerticalRl) {
			o["writingMode"] = "vertical-rl";
		} else if (t.writingMode == ecs::TextItem::WritingMode::VerticalLr) {
			o["writingMode"] = "vertical-lr";
		}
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
			const std::string om = o.value("startOffsetMode", std::string{});
			if (om == "ratio") {
				t.startOffsetMode = ecs::TextItem::OffsetMode::Ratio;
			}
			const std::string meth = o.value("method", std::string{});
			if (meth == "stretch") {
				t.method = ecs::TextItem::Method::Stretch;
			}
			const std::string sp = o.value("spacing", std::string{});
			if (sp == "auto") {
				t.spacing = ecs::TextItem::Spacing::Auto;
			}
			const std::string sd = o.value("side", std::string{});
			if (sd == "right") {
				t.side = ecs::TextItem::Side::Right;
			}
			const std::string anc = o.value("anchor", std::string{});
			if (anc == "middle") {
				t.anchor = ecs::TextItem::Anchor::Middle;
			} else if (anc == "end") {
				t.anchor = ecs::TextItem::Anchor::End;
			}
			const std::string wm = o.value("writingMode", std::string{});
			if (wm == "vertical-rl") {
				t.writingMode = ecs::TextItem::WritingMode::VerticalRl;
			} else if (wm == "vertical-lr") {
				t.writingMode = ecs::TextItem::WritingMode::VerticalLr;
			}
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
		o["sharp"] = img.sharp;
		if (!img.zoneId.empty()) {
			o["zoneId"] = img.zoneId;
		}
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
			img.sharp = o.value("sharp", img.sharp);
			img.zoneId = o.value("zoneId", img.zoneId);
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
	j["strokeCap"] = t.strokeCap;
	j["strokeJoin"] = t.strokeJoin;
	j["miterLimit"] = t.miterLimit;
	if (!t.dashPattern.empty()) {
		j["dashPattern"] = t.dashPattern;
	}
	if (t.dashOffsetMm != 0.f) {
		j["dashOffsetMm"] = t.dashOffsetMm;
	}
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
	t.strokeCap = j.value("strokeCap", t.strokeCap);
	t.strokeJoin = j.value("strokeJoin", t.strokeJoin);
	t.miterLimit = j.value("miterLimit", t.miterLimit);
	if (j.contains("dashPattern") && j["dashPattern"].is_array()) {
		t.dashPattern = j["dashPattern"].get<std::vector<float>>();
	}
	t.dashOffsetMm = j.value("dashOffsetMm", t.dashOffsetMm);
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

const char* coordSpaceToId(ecs::CBedView::CoordSpace cs) {
	switch (cs) {
	case ecs::CBedView::CoordSpace::Document:
		return "document";
	case ecs::CBedView::CoordSpace::Workzone:
		return "workzone";
	case ecs::CBedView::CoordSpace::Machine:
	default:
		return "machine";
	}
}

ecs::CBedView::CoordSpace coordSpaceFromId(const std::string& id) {
	if (id == "document") {
		return ecs::CBedView::CoordSpace::Document;
	}
	if (id == "workzone") {
		return ecs::CBedView::CoordSpace::Workzone;
	}
	return ecs::CBedView::CoordSpace::Machine;
}

bool serializeBedView(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CBedView>(e)) {
		return false;
	}
	const auto& v = reg.get<ecs::CBedView>(e);
	j["scalePxPerMm"] = v.scalePxPerMm;
	j["originPx"] = vec2ToJson(v.originPx);
	j["fitted"] = v.fitted;
	j["showImages"] = v.showImages;
	j["showFinders"] = v.showFinders;
	j["showStamps"] = v.showStamps;
	j["showTravels"] = v.showTravels;
	j["showToolpath"] = v.showToolpath;
	j["showPaint"] = v.showPaint;
	j["showMargins"] = v.showMargins;
	j["showBleed"] = v.showBleed;
	j["showSlug"] = v.showSlug;
	j["showRulers"] = v.showRulers;
	j["showGuides"] = v.showGuides;
	j["coordSpace"] = coordSpaceToId(v.coordSpace);
	if (!v.rulerWorkzoneId.empty()) {
		j["rulerWorkzoneId"] = v.rulerWorkzoneId;
	}
	return true;
}

bool deserializeBedView(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CBedView v;
	v.scalePxPerMm = j.value("scalePxPerMm", v.scalePxPerMm);
	if (j.contains("originPx")) {
		v.originPx = vec2FromJson(j["originPx"], v.originPx);
	}
	if (j.contains("fitted")) {
		v.fitted = j.value("fitted", false);
	} else if (j.contains("scalePxPerMm") && v.scalePxPerMm > 0.f) {
		v.fitted = true;
	}
	v.showImages = j.value("showImages", v.showImages);
	v.showFinders = j.value("showFinders", v.showFinders);
	v.showStamps = j.value("showStamps", v.showStamps);
	v.showTravels = j.value("showTravels", v.showTravels);
	v.showToolpath = j.value("showToolpath", v.showToolpath);
	v.showPaint = j.value("showPaint", v.showPaint);
	v.showMargins = j.value("showMargins", v.showMargins);
	v.showBleed = j.value("showBleed", v.showBleed);
	v.showSlug = j.value("showSlug", v.showSlug);
	v.showRulers = j.value("showRulers", v.showRulers);
	v.showGuides = j.value("showGuides", v.showGuides);
	if (j.contains("coordSpace") && j["coordSpace"].is_string()) {
		v.coordSpace = coordSpaceFromId(j["coordSpace"].get<std::string>());
	}
	v.rulerWorkzoneId = j.value("rulerWorkzoneId", v.rulerWorkzoneId);
	reg.emplace_or_replace<ecs::CBedView>(e, std::move(v));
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
	addSerializer<ecs::CFillLibrary>(registry, "FillLibrary", "x.rigkit.fill_library",
									 serializeFillLibrary, deserializeFillLibrary);
	addSerializer<ecs::CImportOptions>(registry, "ImportOptions", "x.rigkit.import_options",
									   serializeImportOptions, deserializeImportOptions);
	addSerializer<ecs::CPlotLayer>(registry, "PlotLayer", "x.rigkit.plot_layer", serializePlotLayer,
								   deserializePlotLayer);
	addSerializer<ecs::CCompositePass>(registry, "CompositePass", "x.rigkit.composite_pass",
									   serializeCompositePass, deserializeCompositePass);
	addSerializer<ecs::CLayerEffects>(registry, "LayerEffects", "x.rigkit.layer_effects",
									  serializeLayerEffects, deserializeLayerEffects);
	addSerializer<ecs::CVectorDoc>(registry, "VectorDoc", "x.rigkit.vector_doc", serializeVectorDoc,
								 deserializeVectorDoc);
	addSerializer<ecs::CVectorDocRef>(registry, "VectorDocRef", "x.rigkit.vector_doc_ref",
									serializeVectorDocRef, deserializeVectorDocRef);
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
	addSerializer<ecs::CBedView>(registry, "BedView", "x.rigkit.bed_view", serializeBedView,
								 deserializeBedView);
	addSerializer<ecs::CPathEditSelection>(registry, "PathEditSelection",
										   "x.rigkit.path_edit_selection", serializePathEdit,
										   deserializePathEdit);
}

} // namespace plot
} // namespace rigkit
