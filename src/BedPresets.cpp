#include "BedPresets.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <spdlog/spdlog.h>
#include "ArtboardSync.h"
#include "CBed.h"
#include "CCode.h"
#include "CMachineZone.h"
#include "CSnippet.h"
#include "OriginAnchor.h"
#include "core/TypeJson.h"
#include "core/json.h"
#include "core/util/AppPaths.h"

namespace rigkit {
namespace plot {
namespace {

std::string sanitizePresetStem(std::string name) {
	for (char& c : name) {
		if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' ||
			c == '>' || c == '|') {
			c = '_';
		}
	}
	while (!name.empty() && (name.back() == ' ' || name.back() == '.')) {
		name.pop_back();
	}
	return name.empty() ? "Bed" : name;
}

json zoneToJson(const ecs::CMachineZone& z) {
	json j;
	j["sortOrder"] = z.sortOrder;
	j["zoneId"] = z.zoneId;
	j["name"] = z.name;
	j["x"] = z.x;
	j["y"] = z.y;
	j["w"] = z.w;
	j["h"] = z.h;
	j["height"] = z.height;
	j["originAnchor"] = originAnchorToId(z.originAnchor);
	j["machineMm"] = true;
	j["margins"] = json{{"left", z.margins.left},
						{"right", z.margins.right},
						{"top", z.margins.top},
						{"bottom", z.margins.bottom}};
	j["showGrid"] = z.showGrid;
	j["showMargins"] = z.showMargins;
	j["gridStepMm"] = z.gridStepMm;
	j["color"] = json::array({z.color.r, z.color.g, z.color.b, z.color.a});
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
	json positions = json::array();
	for (const auto& pos : z.positions) {
		positions.push_back({{"x", pos.x},
							 {"y", pos.y},
							 {"positionIndex", pos.positionIndex},
							 {"label", pos.label}});
	}
	j["positions"] = std::move(positions);
	return j;
}

ecs::CMachineZone zoneFromJson(const json& j) {
	ecs::CMachineZone z;
	z.sortOrder = j.value("sortOrder", z.sortOrder);
	z.zoneId = j.value("zoneId", z.zoneId);
	z.name = j.value("name", z.name);
	z.x = j.value("x", z.x);
	z.y = j.value("y", z.y);
	z.w = j.value("w", z.w);
	z.h = j.value("h", z.h);
	z.height = j.value("height", z.height);
	if (j.contains("originAnchor") && j["originAnchor"].is_string()) {
		z.originAnchor = originAnchorFromId(j["originAnchor"].get<std::string>());
	}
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
		z.color = colorFromJson(j["color"], z.color);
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
	return z;
}

json snippetToJson(const ecs::CSnippet& s, const ecs::CCode* code) {
	json j;
	j["sortOrder"] = s.sortOrder;
	j["enabled"] = s.enabled;
	j["name"] = s.name;
	j["path"] = s.path;
	j["mode"] = static_cast<int>(s.mode);
	j["when"] = static_cast<int>(s.when);
	j["intervalMm"] = s.intervalMm;
	j["zoneId"] = s.zoneId;
	j["useZonePosition"] = s.useZonePosition;
	j["positionIndex"] = s.positionIndex;
	j["countTravel"] = s.countTravel;
	j["betweenStrokes"] = s.betweenStrokes;
	j["loopCount"] = s.loopCount;
	// Match .rig Snippet codec: embed body when unlinked.
	if (s.path.empty() && code) {
		j["text"] = code->text;
		if (!code->language.empty()) {
			j["language"] = code->language;
		}
	}
	return j;
}

ecs::CSnippet snippetFromJson(const json& j) {
	ecs::CSnippet s;
	s.sortOrder = j.value("sortOrder", s.sortOrder);
	s.enabled = j.value("enabled", s.enabled);
	s.name = j.value("name", s.name);
	s.path = j.value("path", s.path);
	s.mode = static_cast<ecs::InjectionMode>(j.value("mode", static_cast<int>(s.mode)));
	s.when = static_cast<ecs::InjectionWhen>(j.value("when", static_cast<int>(s.when)));
	s.intervalMm = j.value("intervalMm", s.intervalMm);
	s.zoneId = j.value("zoneId", s.zoneId);
	s.useZonePosition = j.value("useZonePosition", s.useZonePosition);
	s.positionIndex = j.value("positionIndex", s.positionIndex);
	s.countTravel = j.value("countTravel", s.countTravel);
	s.betweenStrokes = j.value("betweenStrokes", s.betweenStrokes);
	s.loopCount = j.value("loopCount", s.loopCount);
	return s;
}

void applySnippetCodeFromJson(MEcs& ecs, entt::entity e, const ecs::CSnippet& s, const json& j) {
	if (!s.path.empty() || !j.contains("text") || !j["text"].is_string()) {
		return;
	}
	ecs::CCode code;
	code.name = s.name.empty() ? "snippet.gcode" : s.name + ".gcode";
	code.language = j.value("language", std::string{"gcode"});
	if (code.language.empty()) {
		code.language = "gcode";
	}
	code.text = j["text"].get<std::string>();
	code.dirty = false;
	ecs.addComponent<ecs::CCode>(e, std::move(code));
}

void clearBedEntities(MEcs& ecs) {
	std::vector<entt::entity> doomed;
	for (auto e : ecs.view<ecs::CMachineZone>()) {
		doomed.push_back(e);
	}
	for (auto e : ecs.view<ecs::CSnippet>()) {
		doomed.push_back(e);
	}
	for (auto e : doomed) {
		ecs.destroyEntity(e);
	}
}

entt::entity ensureBedEntity(MEcs& ecs) {
	for (auto e : ecs.view<ecs::CBed>()) {
		return e;
	}
	auto e = ecs.createEntity("bed");
	ecs.addComponent<ecs::CBed>(e, ecs::CBed{});
	return e;
}

} // namespace

std::string BedPresets::presetsDirectory() {
	return AppPaths::joinPath(AppPaths::getDataDir(), "settings/beds");
}

std::vector<std::string> BedPresets::listPresetNames() {
	std::vector<std::string> names;
	const auto dir = presetsDirectory();
	std::error_code ec;
	if (!std::filesystem::exists(dir, ec)) {
		return names;
	}
	for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
		if (!entry.is_regular_file(ec)) {
			continue;
		}
		if (entry.path().extension() != ".json") {
			continue;
		}
		names.push_back(entry.path().stem().string());
	}
	std::sort(names.begin(), names.end());
	return names;
}

bool BedPresets::savePreset(MEcs& ecs, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const auto dir = presetsDirectory();
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);
	json root;
	root["name"] = stem;
	json zones = json::array();
	for (auto e : ecs.view<ecs::CMachineZone>()) {
		zones.push_back(zoneToJson(ecs.getComponent<ecs::CMachineZone>(e)));
	}
	root["zones"] = std::move(zones);
	json snippets = json::array();
	for (auto e : ecs.view<ecs::CSnippet>()) {
		const auto& rule = ecs.getComponent<ecs::CSnippet>(e);
		const ecs::CCode* code =
			ecs.hasComponent<ecs::CCode>(e) ? &ecs.getComponent<ecs::CCode>(e) : nullptr;
		snippets.push_back(snippetToJson(rule, code));
	}
	root["snippets"] = std::move(snippets);

	const std::string path = AppPaths::joinPath(dir, stem + ".json");
	std::ofstream out(path);
	if (!out) {
		spdlog::error("[BedPresets] failed to write '{}'", path);
		return false;
	}
	out << root.dump(2);
	auto bed = ensureBedEntity(ecs);
	ecs.getComponent<ecs::CBed>(bed).presetName = stem;
	spdlog::info("[BedPresets] saved '{}'", path);
	return true;
}

bool BedPresets::loadPreset(MEcs& ecs, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	std::ifstream in(path);
	if (!in) {
		spdlog::warn("[BedPresets] missing '{}'", path);
		return false;
	}
	json root;
	try {
		in >> root;
	} catch (const std::exception& ex) {
		spdlog::error("[BedPresets] parse '{}': {}", path, ex.what());
		return false;
	}

	clearBedEntities(ecs);
	if (root.contains("zones") && root["zones"].is_array()) {
		int i = 0;
		for (const auto& jz : root["zones"]) {
			auto e = ecs.createEntity("workzone-" + std::to_string(i++));
			syncZoneComponents(ecs.registry(), e, zoneFromJson(jz));
		}
	}
	if (root.contains("snippets") && root["snippets"].is_array()) {
		int i = 0;
		for (const auto& js : root["snippets"]) {
			auto e = ecs.createEntity("snippet-" + std::to_string(i++));
			ecs::CSnippet snip = snippetFromJson(js);
			ecs.addComponent<ecs::CSnippet>(e, snip);
			applySnippetCodeFromJson(ecs, e, snip, js);
		}
	}
	auto bed = ensureBedEntity(ecs);
	ecs.getComponent<ecs::CBed>(bed).presetName = stem;
	spdlog::info("[BedPresets] loaded '{}'", path);
	return true;
}

bool BedPresets::deletePreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	std::error_code ec;
	const bool ok = std::filesystem::remove(path, ec);
	if (!ok) {
		spdlog::warn("[BedPresets] delete failed '{}': {}", path, ec.message());
	}
	return ok;
}

} // namespace plot
} // namespace rigkit
