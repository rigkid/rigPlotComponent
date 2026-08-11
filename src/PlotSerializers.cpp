#include "PlotSerializers.h"
#include <functional>
#include <string>
#include "ArtboardSync.h"
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CArtboardPage.h"
#include "CBed.h"
#include "CBorderSettings.h"
#include "CCode.h"
#include "CCropmarkSettings.h"
#include "CDocToMachine.h"
#include "CFinderSettings.h"
#include "CImportOptions.h"
#include "CMachineSettings.h"
#include "CMachineZone.h"
#include "CPaintLibrary.h"
#include "CPathEditSelection.h"
#include "CPaths.h"
#include "CPlotDoc.h"
#include "CPlotLayer.h"
#include "CPlotPipeline.h"
#include "CResourceLibrary.h"
#include "CSnippet.h"
#include "CSourcePlacement.h"
#include "CTexts.h"
#include "CToolPaint.h"
#include "CToolSettings.h"
#include "CToolpath3DPreview.h"
#include "CToolpathStats.h"
#include "CWorkingRaster.h"
#include "ComponentSerializerRegistry.h"
#include "LengthUnit.h"
#include "MachineSettingsIo.h"
#include "ToolSettingsIo.h"
#include "core/json.h"

namespace rigkit {
namespace plot {
namespace {

using project::ComponentSerializer;
using project::ComponentSerializerRegistry;
using project::ordered_json;

ordered_json vec2ToJson(const glm::vec2& v) {
	return ordered_json::array({v.x, v.y});
}

glm::vec2 vec2FromJson(const ordered_json& j, const glm::vec2& fallback = {}) {
	if (!j.is_array() || j.size() < 2) {
		return fallback;
	}
	return {j[0].get<float>(), j[1].get<float>()};
}

ordered_json vec4ToJson(const glm::vec4& v) {
	return ordered_json::array({v.x, v.y, v.z, v.w});
}

glm::vec4 vec4FromJson(const ordered_json& j, const glm::vec4& fallback = {}) {
	if (!j.is_array() || j.size() < 4) {
		return fallback;
	}
	return {j[0].get<float>(), j[1].get<float>(), j[2].get<float>(), j[3].get<float>()};
}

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
	j["pathZOffsets"] = bag.pathZOffsets;
	j["pathTravel"] = bag.pathTravel;
	j["pathFillRule"] = bag.pathFillRule;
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
	if (j.contains("pathZOffsets") && j["pathZOffsets"].is_array()) {
		bag.pathZOffsets = j["pathZOffsets"].get<std::vector<std::vector<float>>>();
	}
	if (j.contains("pathTravel") && j["pathTravel"].is_array()) {
		bag.pathTravel = j["pathTravel"].get<std::vector<uint8_t>>();
	}
	if (j.contains("pathFillRule") && j["pathFillRule"].is_array()) {
		bag.pathFillRule = j["pathFillRule"].get<std::vector<uint8_t>>();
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
	j["center"] = ordered_json::array({g.center.x, g.center.y});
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
	if (j.contains("center") && j["center"].is_array() && j["center"].size() >= 2) {
		g.center = {j["center"][0].get<float>(), j["center"][1].get<float>()};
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
	case ecs::ResourceKind::Snippet:
		return "snippet";
	case ecs::ResourceKind::Obj:
		return "obj";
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
	if (s == "snippet") {
		return ecs::ResourceKind::Snippet;
	}
	if (s == "obj") {
		return ecs::ResourceKind::Obj;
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

bool serializeImportOptions(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CImportOptions>(e)) {
		return false;
	}
	const auto& o = reg.get<ecs::CImportOptions>(e);
	j["svgPlaceMode"] = clampPlaceMode(o.svgPlaceMode);
	j["dxfPlaceMode"] = clampPlaceMode(o.dxfPlaceMode);
	j["gcodePlaceMode"] = clampPlaceMode(o.gcodePlaceMode);
	return true;
}

bool deserializeImportOptions(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CImportOptions o;
	o.svgPlaceMode = clampPlaceMode(j.value("svgPlaceMode", o.svgPlaceMode));
	o.dxfPlaceMode = clampPlaceMode(j.value("dxfPlaceMode", o.dxfPlaceMode));
	o.gcodePlaceMode = clampPlaceMode(j.value("gcodePlaceMode", o.gcodePlaceMode));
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
	j["maskSource"] = l.maskSource;
	j["maskPathIndex"] = l.maskPathIndex;
	j["invertMask"] = l.invertMask;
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
	l.maskSource = j.value("maskSource", l.maskSource);
	l.maskPathIndex = j.value("maskPathIndex", l.maskPathIndex);
	l.invertMask = j.value("invertMask", l.invertMask);
	reg.emplace_or_replace<ecs::CPlotLayer>(e, l);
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

/// Board rect, origin, and chrome. Page boards nest this under `artboard`;
/// fixture boards write it as their own block.
void artboardToJson(const ecs::CArtboard& a, ordered_json& j) {
	j["id"] = a.id;
	j["name"] = a.name;
	j["sortOrder"] = a.sortOrder;
	j["pos"] = vec2ToJson(a.pos);
	j["size"] = vec2ToJson(a.size);
	j["originCorner"] = a.originCorner;
	j["margins"] = ordered_json{{"top", a.margins.top},
								{"right", a.margins.right},
								{"bottom", a.margins.bottom},
								{"left", a.margins.left}};
	j["color"] = vec4ToJson(a.color);
	j["visible"] = a.visible;
	j["showGrid"] = a.showGrid;
	j["showMargins"] = a.showMargins;
	j["gridStepMm"] = a.gridStepMm;
}

void artboardFromJson(const ordered_json& j, ecs::CArtboard& a) {
	a.id = j.value("id", a.id);
	a.name = j.value("name", a.name);
	a.sortOrder = j.value("sortOrder", a.sortOrder);
	if (j.contains("pos")) {
		a.pos = vec2FromJson(j["pos"], a.pos);
	}
	if (j.contains("size")) {
		a.size = vec2FromJson(j["size"], a.size);
	}
	a.originCorner = j.value("originCorner", a.originCorner);
	if (j.contains("margins")) {
		readInsets(j["margins"], a.margins);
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
	// Keep page artboard mirrors current before write.
	if (reg.all_of<ecs::CArtboard>(e) && !reg.all_of<ecs::CArtboardFixture>(e)) {
		mirrorPageArtboardToDoc(reg, e, d);
	}
	j["name"] = d.name;
	j["sizeMM"] = vec2ToJson(d.sizeMM);
	j["margins"] = ordered_json{{"top", d.margins.top},
								{"right", d.margins.right},
								{"bottom", d.margins.bottom},
								{"left", d.margins.left}};
	j["bleed"] = ordered_json{{"top", d.bleed.top},
							  {"right", d.bleed.right},
							  {"bottom", d.bleed.bottom},
							  {"left", d.bleed.left}};
	j["slug"] = ordered_json{{"top", d.slug.top},
							 {"right", d.slug.right},
							 {"bottom", d.slug.bottom},
							 {"left", d.slug.left}};
	j["displayUnit"] = lengthUnitToString(d.displayUnit);
	j["sourcePath"] = d.sourcePath;
	j["workingSvgPath"] = d.workingSvgPath;
	j["docId"] = d.docId;
	j["activeLayerIndex"] = d.activeLayerIndex;
	j["workspaceId"] = d.workspaceId;
	j["originCorner"] = d.originCorner;
	j["offsetX"] = d.offsetX;
	j["offsetY"] = d.offsetY;
	j["offsetZ"] = d.offsetZ;
	if (reg.all_of<ecs::CArtboard>(e) && !reg.all_of<ecs::CArtboardFixture>(e)) {
		const auto& a = reg.get<ecs::CArtboard>(e);
		ordered_json aj;
		artboardToJson(a, aj);
		if (reg.all_of<ecs::CArtboardPage>(e)) {
			const auto& p = reg.get<ecs::CArtboardPage>(e);
			aj["bleed"] = ordered_json{{"top", p.bleed.top},
									   {"right", p.bleed.right},
									   {"bottom", p.bleed.bottom},
									   {"left", p.bleed.left}};
			aj["slug"] = ordered_json{{"top", p.slug.top},
									  {"right", p.slug.right},
									  {"bottom", p.slug.bottom},
									  {"left", p.slug.left}};
		}
		j["artboard"] = std::move(aj);
	}
	return true;
}

bool deserializePlotDoc(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPlotDoc d;
	d.name = j.value("name", d.name);
	if (j.contains("sizeMM")) {
		d.sizeMM = vec2FromJson(j["sizeMM"], d.sizeMM);
	} else if (j.contains("paperSizeMM")) {
		d.sizeMM = vec2FromJson(j["paperSizeMM"], d.sizeMM);
	}
	auto readInsets = [](const ordered_json& src, ecs::DocEdgeInsets& dst) {
		if (!src.is_object()) {
			return;
		}
		dst.top = src.value("top", dst.top);
		dst.right = src.value("right", dst.right);
		dst.bottom = src.value("bottom", dst.bottom);
		dst.left = src.value("left", dst.left);
	};
	if (j.contains("margins")) {
		readInsets(j["margins"], d.margins);
	}
	if (j.contains("bleed")) {
		readInsets(j["bleed"], d.bleed);
	}
	if (j.contains("slug")) {
		readInsets(j["slug"], d.slug);
	}
	if (j.contains("displayUnit") && j["displayUnit"].is_string()) {
		d.displayUnit = lengthUnitFromString(j["displayUnit"].get<std::string>(), d.displayUnit);
	}
	d.sourcePath = j.value("sourcePath", d.sourcePath);
	d.workingSvgPath = j.value("workingSvgPath", d.workingSvgPath);
	d.docId = j.value("docId", d.docId);
	d.activeLayerIndex = j.value("activeLayerIndex", d.activeLayerIndex);
	d.workspaceId = j.value("workspaceId", d.workspaceId);
	d.originCorner = j.value("originCorner", d.originCorner);
	d.offsetX = j.value("offsetX", d.offsetX);
	d.offsetY = j.value("offsetY", d.offsetY);
	d.offsetZ = j.value("offsetZ", d.offsetZ);
	reg.emplace_or_replace<ecs::CPlotDoc>(e, d);

	if (j.contains("artboard") && j["artboard"].is_object()) {
		const auto& aj = j["artboard"];
		ecs::CArtboard a;
		a.size = d.sizeMM;
		a.margins = d.margins;
		artboardFromJson(aj, a);
		ecs::CArtboardPage page;
		page.bleed = d.bleed;
		page.slug = d.slug;
		if (aj.contains("bleed")) {
			readInsets(aj["bleed"], page.bleed);
		}
		if (aj.contains("slug")) {
			readInsets(aj["slug"], page.slug);
		}
		reg.emplace_or_replace<ecs::CArtboard>(e, std::move(a));
		reg.emplace_or_replace<ecs::CArtboardPage>(e, std::move(page));
		auto& docMut = reg.get<ecs::CPlotDoc>(e);
		mirrorPageArtboardToDoc(reg, e, docMut);
	} else {
		ensurePageArtboard(reg, e, reg.get<ecs::CPlotDoc>(e));
	}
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

bool serializeMachineSettings(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CMachineSettings>(e)) {
		return false;
	}
	json fields;
	machineSettingsToJson(reg.get<ecs::CMachineSettings>(e), fields);
	for (auto it = fields.begin(); it != fields.end(); ++it) {
		j[it.key()] = *it;
	}
	return true;
}

bool deserializeMachineSettings(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CMachineSettings m;
	machineSettingsFromJson(json(j), m);
	reg.emplace_or_replace<ecs::CMachineSettings>(e, m);
	return true;
}

/// Read-only codec for `.rig` files written before the pen → tool rename.
/// A file carrying both blocks keeps the newer one, which the current codec has
/// already applied by the time this runs.
bool serializeZone(entt::registry& reg, entt::entity e, ordered_json& j) {
	// Prefer composed components; fall back to legacy monolithic POD.
	ecs::CMachineZone z;
	if (reg.all_of<ecs::CArtboard, ecs::CArtboardFixture>(e)) {
		z = ecs::CMachineZone::fromComponents(reg.get<ecs::CArtboard>(e),
											  reg.get<ecs::CArtboardFixture>(e));
		reg.emplace_or_replace<ecs::CMachineZone>(e, z);
	} else if (reg.all_of<ecs::CMachineZone>(e)) {
		z = reg.get<ecs::CMachineZone>(e);
	} else {
		return false;
	}
	j["sortOrder"] = z.sortOrder;
	j["zoneId"] = z.zoneId; // == CArtboard::id
	j["name"] = z.name;
	j["x"] = z.x;
	j["y"] = z.y;
	j["w"] = z.w;
	j["h"] = z.h;
	j["height"] = z.height;
	j["originCorner"] = z.originCorner;
	j["machineMm"] = true;
	j["margins"] = ordered_json{{"left", z.margins.left},
								{"right", z.margins.right},
								{"top", z.margins.top},
								{"bottom", z.margins.bottom}};
	j["showGrid"] = z.showGrid;
	j["showMargins"] = z.showMargins;
	j["gridStepMm"] = z.gridStepMm;
	j["color"] = vec4ToJson(z.color);
	j["modelPath"] = z.modelPath;
	j["modelVisible"] = z.modelVisible;
	j["modelFitToZone"] = z.modelFitToZone;
	j["modelScale"] = z.modelScale;
	j["modelOffsetX"] = z.modelOffsetX;
	j["modelOffsetY"] = z.modelOffsetY;
	j["modelOffsetZ"] = z.modelOffsetZ;
	j["modelRotX"] = z.modelRotX;
	j["modelRotY"] = z.modelRotY;
	j["modelRotZ"] = z.modelRotZ;
	ordered_json positions = ordered_json::array();
	for (const auto& pos : z.positions) {
		positions.push_back({{"x", pos.x},
							 {"y", pos.y},
							 {"positionIndex", pos.positionIndex},
							 {"label", pos.label}});
	}
	j["positions"] = std::move(positions);
	return true;
}

bool deserializeZone(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CMachineZone z;
	z.sortOrder = j.value("sortOrder", z.sortOrder);
	z.zoneId = j.value("zoneId", z.zoneId);
	if (z.zoneId.empty() && j.contains("id") && j["id"].is_string()) {
		z.zoneId = j["id"].get<std::string>();
	}
	z.name = j.value("name", z.name);
	z.x = j.value("x", z.x);
	z.y = j.value("y", z.y);
	z.w = j.value("w", z.w);
	z.h = j.value("h", z.h);
	z.height = j.value("height", z.height);
	z.originCorner = j.value("originCorner", z.originCorner);
	if (j.contains("margins") && j["margins"].is_object()) {
		const auto& m = j["margins"];
		z.margins.left = m.value("left", z.margins.left);
		z.margins.right = m.value("right", z.margins.right);
		z.margins.top = m.value("top", z.margins.top);
		z.margins.bottom = m.value("bottom", z.margins.bottom);
	}
	z.showGrid = j.value("showGrid", z.showGrid);
	z.showMargins = j.value("showMargins", z.showMargins);
	z.gridStepMm = j.value("gridStepMm", z.gridStepMm);
	if (j.contains("color")) {
		z.color = vec4FromJson(j["color"], z.color);
	}
	z.modelPath = j.value("modelPath", z.modelPath);
	z.modelVisible = j.value("modelVisible", z.modelVisible);
	z.modelFitToZone = j.value("modelFitToZone", z.modelFitToZone);
	z.modelScale = j.value("modelScale", z.modelScale);
	z.modelOffsetX = j.value("modelOffsetX", z.modelOffsetX);
	z.modelOffsetY = j.value("modelOffsetY", z.modelOffsetY);
	z.modelOffsetZ = j.value("modelOffsetZ", z.modelOffsetZ);
	z.modelRotX = j.value("modelRotX", z.modelRotX);
	z.modelRotY = j.value("modelRotY", z.modelRotY);
	z.modelRotZ = j.value("modelRotZ", z.modelRotZ);
	if (j.contains("positions") && j["positions"].is_array()) {
		for (const auto& jp : j["positions"]) {
			ecs::ZonePosition pos;
			pos.x = jp.value("x", 0.f);
			pos.y = jp.value("y", 0.f);
			pos.positionIndex = jp.value("positionIndex", 0);
			pos.label = jp.value("label", std::string{});
			z.positions.push_back(std::move(pos));
		}
	}
	// Fold into composed artboard + fixture; keep MachineZone type string for .rig.
	syncZoneComponents(reg, e, z);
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
	j["intervalMm"] = r.intervalMm;
	j["zoneId"] = r.zoneId;
	j["positionIndex"] = r.positionIndex;
	j["countTravel"] = r.countTravel;
	j["betweenStrokes"] = r.betweenStrokes;
	j["loopCount"] = r.loopCount;
	// Document-owned body: embed when unlinked. External path is source of truth.
	if (r.path.empty() && reg.all_of<ecs::CCode>(e)) {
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
	r.intervalMm = j.value("intervalMm", r.intervalMm);
	r.zoneId = j.value("zoneId", r.zoneId);
	r.positionIndex = j.value("positionIndex", r.positionIndex);
	r.countTravel = j.value("countTravel", r.countTravel);
	r.betweenStrokes = j.value("betweenStrokes", r.betweenStrokes);
	r.loopCount = j.value("loopCount", r.loopCount);
	reg.emplace_or_replace<ecs::CSnippet>(e, r);
	if (r.path.empty() && j.contains("text") && j["text"].is_string()) {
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
	j["signX"] = t.signX;
	j["signY"] = t.signY;
	return true;
}

bool deserializeDocToMachine(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CDocToMachine t;
	t.originX = j.value("originX", t.originX);
	t.originY = j.value("originY", t.originY);
	t.signX = j.value("signX", t.signX);
	t.signY = j.value("signY", t.signY);
	t.normalize();
	reg.emplace_or_replace<ecs::CDocToMachine>(e, t);
	return true;
}

bool serializeBed(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CBed>(e)) {
		return false;
	}
	j["presetName"] = reg.get<ecs::CBed>(e).presetName;
	return true;
}

bool deserializeBed(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CBed b;
	b.presetName = j.value("presetName", b.presetName);
	reg.emplace_or_replace<ecs::CBed>(e, b);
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
	constexpr int kMax = static_cast<int>(ecs::PlotFinderType::CompositeFinder);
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
					{"traceScale", s.potrace.traceScale}};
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
	reg.emplace_or_replace<ecs::CFinderSettings>(e, s);
	return true;
}

bool serializeRaster(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CWorkingRaster>(e)) {
		return false;
	}
	const auto& r = reg.get<ecs::CWorkingRaster>(e);
	// Persist frame only — pixel bytes reload from source / regenerate.
	j["w"] = r.w;
	j["h"] = r.h;
	j["drawX"] = r.drawX;
	j["drawY"] = r.drawY;
	j["drawW"] = r.drawW;
	j["drawH"] = r.drawH;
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
	reg.emplace_or_replace<ecs::CWorkingRaster>(e, std::move(r));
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
	return true;
}

bool deserializeCropmarks(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CCropmarkSettings c;
	c.enabled = j.value("enabled", c.enabled);
	c.lengthMm = j.value("lengthMm", c.lengthMm);
	c.insetMm = j.value("insetMm", c.insetMm);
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
		o["sizeMm"] = t.sizeMm;
		o["baselineMm"] = vec2ToJson(t.baselineMm);
		o["rgba"] = vec4ToJson(t.rgba);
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
			t.sizeMm = o.value("sizeMm", t.sizeMm);
			if (o.contains("baselineMm")) {
				t.baselineMm = vec2FromJson(o["baselineMm"], t.baselineMm);
			}
			if (o.contains("rgba")) {
				t.rgba = vec4FromJson(o["rgba"], t.rgba);
			} else if (o.contains("fill")) {
				t.rgba = vec4FromJson(o["fill"], t.rgba);
			}
			bag.items.push_back(std::move(t));
		}
	}
	reg.emplace_or_replace<ecs::CTexts>(e, std::move(bag));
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
	j["lineWidth"] = v.lineWidth;
	j["speedHeatmap"] = v.speedHeatmap;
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
	v.lineWidth = j.value("lineWidth", v.lineWidth);
	v.speedHeatmap = j.value("speedHeatmap", v.speedHeatmap);
	reg.emplace_or_replace<ecs::CToolpath3DPreview>(e, v);
	return true;
}

} // namespace

void registerProjectSerializers(project::ComponentSerializerRegistry& registry) {
	// Pull EnttMingwForce.cpp into the link (static libs drop unreferenced TUs).
	forcePlotEnttViewSymbols();

	// Plotting is a Kit domain: no Contract schema covers a bed or a tool, so
	// every codec here takes an x.rigkit.* extension id.
	addSerializer<ecs::CPaths>(registry, "Paths", "x.rigkit.paths", serializePaths,
							   deserializePaths);
	addSerializer<ecs::CTexts>(registry, "Texts", "x.rigkit.texts", serializeTexts,
							   deserializeTexts);
	addSerializer<ecs::CToolPaint>(registry, "ToolPaint", "x.rigkit.tool_paint", serializeToolPaint,
								   deserializeToolPaint);
	addSerializer<ecs::CPaintLibrary>(registry, "PaintLibrary", "x.rigkit.paint_library",
									  serializePaintLibrary, deserializePaintLibrary);
	addSerializer<ecs::CResourceLibrary>(registry, "ResourceLibrary", "x.rigkit.resource_library",
										 serializeResourceLibrary, deserializeResourceLibrary);
	addSerializer<ecs::CImportOptions>(registry, "ImportOptions", "x.rigkit.import_options",
									   serializeImportOptions, deserializeImportOptions);
	addSerializer<ecs::CPlotLayer>(registry, "PlotLayer", "x.rigkit.plot_layer", serializePlotLayer,
								   deserializePlotLayer);
	addSerializer<ecs::CPlotDoc>(registry, "PlotDoc", "x.rigkit.plot_doc", serializePlotDoc,
								 deserializePlotDoc);
	addSerializer<ecs::CPlotDocRef>(registry, "PlotDocRef", "x.rigkit.plot_doc_ref",
									serializePlotDocRef, deserializePlotDocRef);
	addSerializer<ecs::CToolSettings>(registry, "ToolSettings", "x.rigkit.tool_settings",
									  serializeTool, deserializeTool);
	addSerializer<ecs::CMachineSettings>(registry, "MachineSettings", "x.rigkit.machine_settings",
										 serializeMachineSettings, deserializeMachineSettings);
	addSerializer<ecs::CMachineZone>(registry, "MachineZone", "x.rigkit.machine_zone",
									 serializeZone, deserializeZone);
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
	addSerializer<ecs::CPlotPipeline>(registry, "PlotPipeline", "x.rigkit.plot_pipeline",
									  serializePipeline, deserializePipeline);
	addSerializer<ecs::CCropmarkSettings>(registry, "CropmarkSettings",
										  "x.rigkit.cropmark_settings", serializeCropmarks,
										  deserializeCropmarks);
	addSerializer<ecs::CBorderSettings>(registry, "BorderSettings", "x.rigkit.border_settings",
										serializeBorder, deserializeBorder);
	addSerializer<ecs::CToolpath3DPreview>(registry, "Toolpath3DPreview",
										   "x.rigkit.toolpath3d_preview", serializeToolpath3D,
										   deserializeToolpath3D);
	addSerializer<ecs::CPathEditSelection>(registry, "PathEditSelection",
										   "x.rigkit.path_edit_selection", serializePathEdit,
										   deserializePathEdit);
}

} // namespace plot
} // namespace rigkit
