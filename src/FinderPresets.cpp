#include "FinderPresets.h"

#include "FinderSettingsIo.h"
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
	return name.empty() ? "Finder" : name;
}

std::string shippedPresetsDirectory() {
	return AppPaths::joinPath(AppPaths::getDataDir(), "settings/finders");
}

std::string userPresetsDirectory() {
	return AppPaths::joinPath(AppPaths::getUserDataDir(), "user/settings/finders");
}

void collectPresetStems(const std::string& dir, std::vector<std::string>& names) {
	std::error_code ec;
	if (!std::filesystem::exists(dir, ec)) {
		return;
	}
	for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
		if (!entry.is_regular_file(ec)) {
			continue;
		}
		if (entry.path().extension() != ".json") {
			continue;
		}
		const std::string stem = entry.path().stem().string();
		if (std::find(names.begin(), names.end(), stem) == names.end()) {
			names.push_back(stem);
		}
	}
}

std::string resolvePresetPath(const std::string& stem) {
	const std::string user = AppPaths::joinPath(userPresetsDirectory(), stem + ".json");
	std::error_code ec;
	if (std::filesystem::is_regular_file(user, ec)) {
		return user;
	}
	return AppPaths::joinPath(shippedPresetsDirectory(), stem + ".json");
}

} // namespace

std::string FinderPresets::presetsDirectory() {
	return userPresetsDirectory();
}

std::vector<std::string> FinderPresets::listPresetNames() {
	std::vector<std::string> names;
	collectPresetStems(userPresetsDirectory(), names);
	collectPresetStems(shippedPresetsDirectory(), names);
	std::sort(names.begin(), names.end());
	return names;
}

bool FinderPresets::savePreset(ecs::CFinderSettings& settings, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const auto dir = userPresetsDirectory();
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);

	json root;
	finderSettingsToJson(settings, root);
	root["name"] = stem;
	settings.presetName = stem;
	root["presetName"] = stem;

	const std::string path = AppPaths::joinPath(dir, stem + ".json");
	std::ofstream out(path);
	if (!out) {
		spdlog::error("[FinderPresets] failed to write '{}'", path);
		return false;
	}
	out << root.dump(2);
	spdlog::info("[FinderPresets] saved '{}'", path);
	return true;
}

bool FinderPresets::loadPreset(ecs::CFinderSettings& settings, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = resolvePresetPath(stem);
	std::ifstream in(path);
	if (!in) {
		spdlog::warn("[FinderPresets] missing '{}'", path);
		return false;
	}
	json root;
	try {
		in >> root;
	} catch (const std::exception& ex) {
		spdlog::error("[FinderPresets] parse '{}': {}", path, ex.what());
		return false;
	}
	finderSettingsFromJson(root, settings);
	settings.presetName = stem;
	spdlog::info("[FinderPresets] loaded '{}'", path);
	return true;
}

bool FinderPresets::deletePreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	std::error_code ec;
	const std::string user = AppPaths::joinPath(userPresetsDirectory(), stem + ".json");
	if (std::filesystem::remove(user, ec)) {
		return true;
	}
	const std::string shipped = AppPaths::joinPath(shippedPresetsDirectory(), stem + ".json");
	const bool ok = std::filesystem::remove(shipped, ec);
	if (!ok) {
		spdlog::warn("[FinderPresets] delete failed '{}': {}", shipped, ec.message());
	}
	return ok;
}

bool FinderPresets::namedPresetDiffers(const ecs::CFinderSettings& settings) {
	if (settings.presetName.empty()) {
		return false;
	}
	const std::string path = resolvePresetPath(settings.presetName);
	std::ifstream in(path);
	if (!in) {
		return true;
	}
	try {
		json root;
		in >> root;
		ecs::CFinderSettings fromFile;
		finderSettingsFromJson(root, fromFile);
		json cur;
		json file;
		finderSettingsToJson(settings, cur);
		finderSettingsToJson(fromFile, file);
		cur.erase("presetName");
		file.erase("presetName");
		return cur != file;
	} catch (...) {
		return true;
	}
}

} // namespace plot
} // namespace rigkit
