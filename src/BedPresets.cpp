#include "BedPresets.h"

#include "CAnchor.h"
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CBed.h"
#include "CCode.h"
#include "CSnippet.h"
#include "MachineAxesIo.h"
#include "Workzone.h"
#include "core/TypeJson.h"
#include "core/json.h"
#include "core/util/AppPaths.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <spdlog/spdlog.h>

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

json zoneToJson(const ecs::CArtboard& a, const ecs::CArtboardFixture& f) {
	json j;
	j["sortOrder"] = a.sortOrder;
	j["zoneId"] = a.id;
	if (!a.parentId.empty()) {
		j["parentId"] = a.parentId;
	}
	j["name"] = a.name;
	j["x"] = a.pos.x;
	j["y"] = a.pos.y;
	j["w"] = a.size.x;
	j["h"] = a.size.y;
	j["zMin"] = f.zMin;
	j["height"] = f.height;
	j["originAnchor"] = ecs::CAnchor::pointToId(a.originAnchor);
	j["originHeight"] = ecs::CAnchor::heightToId(f.originHeight);
	j["machineMm"] = true;
	j["margins"] = json{{"left", f.margins.left},	{"right", f.margins.right},
						{"top", f.margins.top},		{"bottom", f.margins.bottom},
						{"floor", f.margins.floor}, {"ceiling", f.margins.ceiling}};
	j["showGrid"] = a.showGrid;
	j["showMargins"] = a.showMargins;
	j["visible"] = a.visible;
	j["gridStepMm"] = a.gridStepMm;
	j["color"] = json::array({a.color.r, a.color.g, a.color.b, a.color.a});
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
	json positions = json::array();
	for (const auto& pos : f.positions) {
		positions.push_back({{"x", pos.x},
							 {"y", pos.y},
							 {"positionIndex", pos.positionIndex},
							 {"label", pos.label}});
	}
	j["positions"] = std::move(positions);
	return j;
}

WorkzoneSnap zoneFromJson(const json& j) {
	WorkzoneSnap z;
	auto& a = z.board;
	auto& f = z.fixture;
	a.sortOrder = j.value("sortOrder", a.sortOrder);
	a.id = j.value("zoneId", a.id);
	a.parentId = j.value("parentId", a.parentId);
	a.name = j.value("name", a.name);
	a.pos.x = j.value("x", a.pos.x);
	a.pos.y = j.value("y", a.pos.y);
	a.size.x = j.value("w", a.size.x);
	a.size.y = j.value("h", a.size.y);
	f.zMin = j.value("zMin", f.zMin);
	f.height = j.value("height", f.height);
	if (j.contains("originAnchor") && j["originAnchor"].is_string()) {
		a.originAnchor = ecs::CAnchor::pointFromId(j["originAnchor"].get<std::string>());
	}
	if (j.contains("originHeight") && j["originHeight"].is_string()) {
		f.originHeight = ecs::CAnchor::heightFromId(j["originHeight"].get<std::string>());
	}
	if (j.contains("margins") && j["margins"].is_object()) {
		const auto& m = j["margins"];
		f.margins.left = m.value("left", f.margins.left);
		f.margins.right = m.value("right", f.margins.right);
		f.margins.top = m.value("top", f.margins.top);
		f.margins.bottom = m.value("bottom", f.margins.bottom);
		f.margins.floor = m.value("floor", m.value("min", f.margins.floor));
		f.margins.ceiling = m.value("ceiling", m.value("max", f.margins.ceiling));
	} else {
		f.margins.setUniformXy(5.f);
	}
	a.showGrid = j.value("showGrid", a.showGrid);
	a.showMargins = j.value("showMargins", a.showMargins);
	a.visible = j.value("visible", a.visible);
	a.gridStepMm = j.value("gridStepMm", a.gridStepMm);
	if (j.contains("color")) {
		a.color = colorFromJson(j["color"], a.color);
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
	j["intervalMinMm"] = s.intervalMinMm;
	j["intervalMaxMm"] = s.intervalMaxMm;
	j["zoneId"] = s.zoneId;
	j["zoneLanding"] = static_cast<int>(s.zoneLanding);
	j["positionIndex"] = s.positionIndex;
	j["countTravel"] = s.countTravel;
	j["intervalFire"] = static_cast<int>(s.fire);
	j["divideScheme"] = static_cast<int>(s.divideScheme);
	j["loopCount"] = s.loopCount;
	j["startAtZero"] = s.startAtZero;
	j["onMmOverride"] = s.onMmOverride;
	j["offMmOverride"] = s.offMmOverride;
	// Match .rig Snippet codec: keep the live body even when a catalog path is set.
	if (code) {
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
	if (j.contains("intervalMinMm") || j.contains("intervalMaxMm")) {
		s.intervalMinMm = j.value("intervalMinMm", s.intervalMinMm);
		s.intervalMaxMm = j.value("intervalMaxMm", s.intervalMaxMm);
	} else {
		const float mm = j.value("intervalMm", s.intervalMinMm);
		s.intervalMinMm = mm;
		s.intervalMaxMm = mm;
	}
	s.zoneId = j.value("zoneId", s.zoneId);
	if (j.contains("zoneLanding")) {
		const int land = j.value("zoneLanding", static_cast<int>(ecs::ZoneLanding::Origin));
		if (land >= 0 && land <= static_cast<int>(ecs::ZoneLanding::RandomMargin)) {
			s.zoneLanding = static_cast<ecs::ZoneLanding>(land);
		}
	} else if (j.value("useZonePosition", false)) {
		s.zoneLanding = ecs::ZoneLanding::Position;
	}
	s.positionIndex = j.value("positionIndex", s.positionIndex);
	s.countTravel = j.value("countTravel", s.countTravel);
	s.fire = ecs::readIntervalFire(j.contains("intervalFire"), j.value("intervalFire", 0),
								   j.value("betweenStrokes", false));
	s.divideScheme =
		static_cast<ecs::DivideScheme>(j.value("divideScheme", static_cast<int>(s.divideScheme)));
	s.loopCount = j.value("loopCount", s.loopCount);
	s.startAtZero = j.value("startAtZero", s.startAtZero);
	s.onMmOverride = j.value("onMmOverride", s.onMmOverride);
	s.offMmOverride = j.value("offMmOverride", s.offMmOverride);
	return s;
}

void applySnippetCodeFromJson(MEcs& ecs, entt::entity e, const ecs::CSnippet& s, const json& j) {
	if (!j.contains("text") || !j["text"].is_string()) {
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
	for (auto e : ecs.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		doomed.push_back(e);
	}
	for (auto e : ecs.view<ecs::CSnippet>()) {
		doomed.push_back(e);
	}
	for (auto e : doomed) {
		ecs.destroyEntity(e);
	}
}

json bedToJson(MEcs& ecs, const std::string& name) {
	json root;
	root["name"] = name;
	{
		ecs::CBed bed;
		for (auto e : ecs.view<ecs::CBed>()) {
			bed = ecs.getComponent<ecs::CBed>(e);
			break;
		}
		bed.ensureAxes();
		root["axes"] = axesToJson<json>(bed.axes);
	}
	json zones = json::array();
	for (auto e : ecs.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
		zones.push_back(zoneToJson(ecs.getComponent<ecs::CArtboard>(e),
								   ecs.getComponent<ecs::CArtboardFixture>(e)));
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
	return root;
}

bool writeBedFile(const json& root, const std::string& path) {
	std::error_code ec;
	std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
	std::ofstream out(path);
	if (!out) {
		spdlog::error("[BedPresets] failed to write '{}'", path);
		return false;
	}
	out << root.dump(2);
	spdlog::info("[BedPresets] saved '{}'", path);
	return true;
}

bool applyBedJson(MEcs& ecs, const json& root, const std::string& path) {
	clearBedEntities(ecs);
	if (root.contains("zones") && root["zones"].is_array()) {
		int i = 0;
		for (const auto& jz : root["zones"]) {
			auto e = ecs.createEntity("workzone-" + std::to_string(i++));
			writeWorkzone(ecs, e, zoneFromJson(jz));
		}
	}
	ensureRootEnvelope(ecs);
	{
		const std::string rootId = resolveWorkspaceId(ecs, kLegacyWorkspaceId);
		for (auto e : ecs.view<ecs::CArtboard, ecs::CArtboardFixture>()) {
			auto& board = ecs.getComponent<ecs::CArtboard>(e);
			if (board.parentId != kLegacyWorkspaceId || board.parentId == rootId) {
				continue;
			}
			board.parentId = rootId;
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
	{
		auto& bed = ecs.getComponent<ecs::CBed>(ensureBedEntity(ecs));
		if (root.contains("axes")) {
			axesFromJson(root["axes"], bed.axes);
		} else {
			bed.axes = ecs::CBed::defaultAxes();
		}
	}
	spdlog::info("[BedPresets] loaded '{}'", path);
	return true;
}

bool readBedFile(MEcs& ecs, const std::string& path) {
	std::ifstream in(path);
	if (!in) {
		return false;
	}
	json root;
	try {
		in >> root;
	} catch (const std::exception& ex) {
		spdlog::error("[BedPresets] parse '{}': {}", path, ex.what());
		return false;
	}
	return applyBedJson(ecs, root, path);
}

std::string sessionFileOs() {
	return AppPaths::joinPath(AppPaths::getOsConfigDir(), "last-bed.json");
}

std::string sessionFileSettings() {
	return AppPaths::joinPath(AppPaths::getUserDataDir(), "settings/last-bed.json");
}

} // namespace

entt::entity ensureBedEntity(MEcs& ecs) {
	for (auto e : ecs.view<ecs::CBed>()) {
		return e;
	}
	auto e = ecs.createEntity("bed");
	ecs.addComponent<ecs::CBed>(e, ecs::CBed{});
	return e;
}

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
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	if (!writeBedFile(bedToJson(ecs, stem), path)) {
		return false;
	}
	ecs.getComponent<ecs::CBed>(ensureBedEntity(ecs)).presetName = stem;
	(void)saveSession(ecs);
	return true;
}

bool BedPresets::loadPreset(MEcs& ecs, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	if (!readBedFile(ecs, path)) {
		spdlog::warn("[BedPresets] missing '{}'", path);
		return false;
	}
	ecs.getComponent<ecs::CBed>(ensureBedEntity(ecs)).presetName = stem;
	return true;
}

bool BedPresets::saveSession(MEcs& ecs) {
	const json root = bedToJson(ecs, "Last");
	const bool os = writeBedFile(root, sessionFileOs());
	const bool settings = writeBedFile(root, sessionFileSettings());
	return os || settings;
}

bool BedPresets::loadSession(MEcs& ecs) {
	if (readBedFile(ecs, sessionFileOs())) {
		return true;
	}
	return readBedFile(ecs, sessionFileSettings());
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
