#include "ToolPresets.h"

#include "core/json.h"
#include "core/util/AppPaths.h"
#include "ToolSettingsIo.h"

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
	return name.empty() ? "Tool" : name;
}

} // namespace

std::string ToolPresets::presetsDirectory() {
	return AppPaths::joinPath(AppPaths::getDataDir(), "settings/tools");
}

std::vector<std::string> ToolPresets::listPresetNames() {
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

bool ToolPresets::savePreset(ecs::CToolSettings& tool, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const auto dir = presetsDirectory();
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);

	json root;
	toolSettingsToJson(tool, root);
	root["name"] = stem;
	tool.presetName = stem;
	root["presetName"] = stem;

	const std::string path = AppPaths::joinPath(dir, stem + ".json");
	std::ofstream out(path);
	if (!out) {
		spdlog::error("[ToolPresets] failed to write '{}'", path);
		return false;
	}
	out << root.dump(2);
	spdlog::info("[ToolPresets] saved '{}'", path);
	return true;
}

bool ToolPresets::loadPreset(ecs::CToolSettings& tool, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	std::ifstream in(path);
	if (!in) {
		spdlog::warn("[ToolPresets] missing '{}'", path);
		return false;
	}
	json root;
	try {
		in >> root;
	} catch (const std::exception& ex) {
		spdlog::error("[ToolPresets] parse '{}': {}", path, ex.what());
		return false;
	}
	toolSettingsFromJson(root, tool);
	tool.presetName = stem;
	spdlog::info("[ToolPresets] loaded '{}'", path);
	return true;
}

bool ToolPresets::deletePreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	std::error_code ec;
	const bool ok = std::filesystem::remove(path, ec);
	if (!ok) {
		spdlog::warn("[ToolPresets] delete failed '{}': {}", path, ec.message());
	}
	return ok;
}

bool ToolPresets::namedPresetDiffers(const ecs::CToolSettings& tool) {
	if (tool.presetName.empty()) {
		return false;
	}
	const std::string path = AppPaths::joinPath(presetsDirectory(), tool.presetName + ".json");
	std::ifstream in(path);
	if (!in) {
		return true;
	}
	try {
		json root;
		in >> root;
		ecs::CToolSettings fromFile;
		toolSettingsFromJson(root, fromFile);
		// Compare field payloads; ignore presetName / name key drift.
		json cur;
		json file;
		toolSettingsToJson(tool, cur);
		toolSettingsToJson(fromFile, file);
		cur.erase("presetName");
		file.erase("presetName");
		return cur != file;
	} catch (...) {
		return true;
	}
}

} // namespace plot
} // namespace rigkit
