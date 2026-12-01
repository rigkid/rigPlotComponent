#include "StampPresets.h"

#include "ToolSettingsIo.h"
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
	return name.empty() ? "Stamp" : name;
}

std::string shippedPresetsDirectory() {
	return AppPaths::joinPath(AppPaths::getDataDir(), "settings/stamps");
}

std::string userPresetsDirectory() {
	return AppPaths::joinPath(AppPaths::getUserDataDir(), "user/settings/stamps");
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

std::string StampPresets::presetsDirectory() {
	return userPresetsDirectory();
}

std::vector<std::string> StampPresets::listPresetNames() {
	std::vector<std::string> names;
	collectPresetStems(userPresetsDirectory(), names);
	collectPresetStems(shippedPresetsDirectory(), names);
	std::sort(names.begin(), names.end());
	return names;
}

bool StampPresets::savePreset(ecs::CStamp& stamp, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const auto dir = userPresetsDirectory();
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);

	json root;
	stampToJson(stamp, root);
	root["name"] = stem;
	stamp.presetName = stem;
	root["presetName"] = stem;

	const std::string path = AppPaths::joinPath(dir, stem + ".json");
	std::ofstream out(path);
	if (!out) {
		spdlog::error("[StampPresets] failed to write '{}'", path);
		return false;
	}
	out << root.dump(2);
	spdlog::info("[StampPresets] saved '{}'", path);
	return true;
}

bool StampPresets::loadPreset(ecs::CStamp& stamp, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = resolvePresetPath(stem);
	std::ifstream in(path);
	if (!in) {
		spdlog::warn("[StampPresets] missing '{}'", path);
		return false;
	}
	json root;
	try {
		in >> root;
	} catch (const std::exception& ex) {
		spdlog::error("[StampPresets] parse '{}': {}", path, ex.what());
		return false;
	}
	stampFromJson(root, stamp);
	stamp.presetName = stem;
	spdlog::info("[StampPresets] loaded '{}'", path);
	return true;
}

bool StampPresets::deletePreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	std::error_code ec;
	const std::string user = AppPaths::joinPath(userPresetsDirectory(), stem + ".json");
	if (std::filesystem::remove(user, ec)) {
		return true;
	}
	const std::string shipped = AppPaths::joinPath(shippedPresetsDirectory(), stem + ".json");
	const bool ok = std::filesystem::remove(shipped, ec);
	if (!ok) {
		spdlog::warn("[StampPresets] delete failed '{}': {}", shipped, ec.message());
	}
	return ok;
}

bool StampPresets::namedPresetDiffers(const ecs::CStamp& stamp) {
	if (stamp.presetName.empty()) {
		return false;
	}
	const std::string path = resolvePresetPath(stamp.presetName);
	std::ifstream in(path);
	if (!in) {
		return true;
	}
	try {
		json root;
		in >> root;
		ecs::CStamp fromFile;
		stampFromJson(root, fromFile);
		json cur;
		json file;
		stampToJson(stamp, cur);
		stampToJson(fromFile, file);
		cur.erase("presetName");
		file.erase("presetName");
		return cur != file;
	} catch (...) {
		return true;
	}
}

} // namespace plot
} // namespace rigkit
