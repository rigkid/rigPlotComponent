#include "MachinePrefs.h"
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <spdlog/spdlog.h>
#include "core/json.h"
#include "core/util/AppPaths.h"

namespace rigkit {
namespace plot {
namespace {

std::string resolvePrefsPath(const std::string& jsonPath, bool absolute) {
	if (jsonPath.empty()) {
		return AppPaths::joinPath(AppPaths::getDataDir(), MachinePrefs::defaultRelativePath());
	}
	if (absolute) {
		return jsonPath;
	}
	return AppPaths::joinPath(AppPaths::getDataDir(), jsonPath);
}

OriginCorner cornerFromInt(int v) {
	switch (v) {
	case 1:
		return OriginCorner::TopRight;
	case 2:
		return OriginCorner::BottomLeft;
	case 3:
		return OriginCorner::BottomRight;
	default:
		return OriginCorner::TopLeft;
	}
}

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
	return name.empty() ? "Machine" : name;
}

} // namespace

std::string MachinePrefs::presetsDirectory() {
	return AppPaths::joinPath(AppPaths::getDataDir(), "settings/machines");
}

bool MachinePrefs::load(const std::string& jsonPath, bool jsonPathIsAbsolute) {
	const std::string path = resolvePrefsPath(jsonPath, jsonPathIsAbsolute);
	std::ifstream in(path);
	if (!in) {
		spdlog::info("[MachinePrefs] no file at '{}' — using defaults", path);
		syncAxesFromCorner();
		return false;
	}
	try {
		json j;
		in >> j;
		if (j.contains("name") && j["name"].is_string()) {
			name = j["name"].get<std::string>();
		}
		if (j.contains("envelope") && j["envelope"].is_object()) {
			const auto& e = j["envelope"];
			envelope.minX = e.value("minX", envelope.minX);
			envelope.minY = e.value("minY", envelope.minY);
			envelope.minZ = e.value("minZ", envelope.minZ);
			envelope.maxX = e.value("maxX", envelope.maxX);
			envelope.maxY = e.value("maxY", envelope.maxY);
			envelope.maxZ = e.value("maxZ", envelope.maxZ);
		}

		bool haveArtwork = false;
		if (j.contains("artwork") && j["artwork"].is_object()) {
			const auto& a = j["artwork"];
			artwork.originX = a.value("originX", artwork.originX);
			artwork.originY = a.value("originY", artwork.originY);
			artwork.corner = cornerFromInt(a.value("corner", static_cast<int>(artwork.corner)));
			haveArtwork = true;
		} else if (j.contains("bed") && j["bed"].is_object()) {
			const auto& b = j["bed"];
			artwork.originX = b.value("paperOriginX", artwork.originX);
			artwork.originY = b.value("paperOriginY", artwork.originY);
		}

		if (j.contains("axes") && j["axes"].is_object()) {
			const auto& a = j["axes"];
			axes.signX = a.value("signX", axes.signX);
			axes.signY = a.value("signY", axes.signY);
			axes.signZ = a.value("signZ", axes.signZ);
			axes.normalize();
			if (!haveArtwork || !j["artwork"].contains("corner")) {
				artwork.corner = cornerFromSigns(axes.signX, axes.signY);
			}
		}
		if (j.contains("serialDevicePath") && j["serialDevicePath"].is_string()) {
			serialDevicePath = j["serialDevicePath"].get<std::string>();
		} else if (j.contains("port") && j["port"].is_string()) {
			serialDevicePath = j["port"].get<std::string>();
		}
		if (j.contains("baudRate") && j["baudRate"].is_number_integer()) {
			baudRate = j["baudRate"].get<int>();
		} else if (j.contains("baud") && j["baud"].is_number_integer()) {
			baudRate = j["baud"].get<int>();
		}
		if (baudRate < 9600) {
			baudRate = 9600;
		}
		if (serialDevicePath.empty()) {
			serialDevicePath = "stub";
		}
		syncAxesFromCorner();
		spdlog::info("[MachinePrefs] loaded '{}'", path);
		return true;
	} catch (const std::exception& ex) {
		spdlog::warn("[MachinePrefs] load failed '{}': {}", path, ex.what());
		syncAxesFromCorner();
		return false;
	}
}

bool MachinePrefs::save(const std::string& jsonPath, bool jsonPathIsAbsolute) const {
	const std::string path = resolvePrefsPath(jsonPath, jsonPathIsAbsolute);
	try {
		std::filesystem::path p(path);
		if (p.has_parent_path()) {
			std::filesystem::create_directories(p.parent_path());
		}
		MachinePrefs copy = *this;
		copy.syncAxesFromCorner();
		json j;
		j["name"] = copy.name;
		j["envelope"] = {{"minX", copy.envelope.minX}, {"minY", copy.envelope.minY},
						 {"minZ", copy.envelope.minZ}, {"maxX", copy.envelope.maxX},
						 {"maxY", copy.envelope.maxY}, {"maxZ", copy.envelope.maxZ}};
		j["artwork"] = {{"originX", copy.artwork.originX},
						{"originY", copy.artwork.originY},
						{"corner", static_cast<int>(copy.artwork.corner)}};
		j["axes"] = {{"signX", copy.axes.signX},
					 {"signY", copy.axes.signY},
					 {"signZ", copy.axes.signZ}};
		j["serialDevicePath"] = copy.serialDevicePath;
		j["baudRate"] = copy.baudRate;
		std::ofstream out(path);
		if (!out) {
			spdlog::error("[MachinePrefs] cannot write '{}'", path);
			return false;
		}
		out << j.dump(2);
		spdlog::info("[MachinePrefs] saved '{}'", path);
		return true;
	} catch (const std::exception& ex) {
		spdlog::error("[MachinePrefs] save failed '{}': {}", path, ex.what());
		return false;
	}
}

std::vector<std::string> MachinePrefs::listPresetNames() {
	std::vector<std::string> names;
	const std::filesystem::path dir(presetsDirectory());
	std::error_code ec;
	if (!std::filesystem::is_directory(dir, ec)) {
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

bool MachinePrefs::savePreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	name = stem;
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	if (!save(path, true)) {
		return false;
	}
	return save();
}

bool MachinePrefs::loadPreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::string path = AppPaths::joinPath(presetsDirectory(), stem + ".json");
	if (!load(path, true)) {
		return false;
	}
	name = stem;
	return save();
}

bool MachinePrefs::deletePreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const std::filesystem::path path(AppPaths::joinPath(presetsDirectory(), stem + ".json"));
	std::error_code ec;
	return std::filesystem::remove(path, ec);
}

} // namespace plot
} // namespace rigkit
