#include "FillPresets.h"

#include "FillStyleIo.h"
#include "core/json.h"
#include "core/util/AppPaths.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <spdlog/spdlog.h>

namespace rigkit {
namespace plot {
namespace {

constexpr const char* kWaveSineJson =
	R"({"waveform":"sine","amplitude_mm":1.0,"period_mm":10.0,"phase_mm":0.0,"pin":false,"skew":0.5,"taper_in_mm":0.0,"taper_out_mm":0.0,"noise_type":"smooth","seed":0,"quantization_mm":0.5})";
constexpr const char* kWaveTriangleJson =
	R"({"waveform":"triangle","amplitude_mm":1.5,"period_mm":8.0,"phase_mm":0.0,"pin":false,"skew":0.5,"taper_in_mm":0.0,"taper_out_mm":0.0,"noise_type":"smooth","seed":0,"quantization_mm":0.5})";
constexpr const char* kDashJson =
	R"({"on_mm":4.0,"on_max_mm":0.0,"off_mm":2.0,"off_max_mm":0.0,"seed":0})";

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
	return name.empty() ? "Fill" : name;
}

void applyBare(ecs::FillStyle& s, ecs::FillType type, const char* name, bool clipToOutline) {
	s = ecs::FillStyle{};
	s.name = name;
	s.presetName = name;
	s.type = type;
	s.clipToOutline = clipToOutline;
}

void applyWaveHatch(ecs::FillStyle& s, const char* name, const char* optionsJson) {
	applyBare(s, ecs::FillType::Hatch, name, false);
	s.steps.push_back({"wave", true, optionsJson});
}

bool applyFactoryPreset(ecs::FillStyle& s, const std::string& stem) {
	if (stem == "S Fill") {
		applyBare(s, ecs::FillType::SFill, "S Fill", false);
		return true;
	}
	if (stem == "Hatch") {
		applyBare(s, ecs::FillType::Hatch, "Hatch", false);
		return true;
	}
	if (stem == "Inset") {
		applyBare(s, ecs::FillType::Inset, "Inset", false);
		return true;
	}
	if (stem == "Flow") {
		applyBare(s, ecs::FillType::Flow, "Flow", true);
		return true;
	}
	if (stem == "ZigZag") {
		applyWaveHatch(s, "ZigZag", kWaveTriangleJson);
		return true;
	}
	if (stem == "Wavy") {
		applyWaveHatch(s, "Wavy", kWaveSineJson);
		return true;
	}
	if (stem == "Dashed") {
		applyBare(s, ecs::FillType::Hatch, "Dashed", false);
		s.steps.push_back({"dash", true, kDashJson});
		return true;
	}
	return false;
}

void appendFactoryNames(std::vector<std::string>& names) {
	static const char* kFactory[] = {"S Fill", "Hatch", "Inset", "Flow", "ZigZag", "Wavy", "Dashed"};
	for (const char* n : kFactory) {
		if (std::find(names.begin(), names.end(), n) == names.end()) {
			names.emplace_back(n);
		}
	}
}

std::string shippedPresetsDirectory() {
	return AppPaths::joinPath(AppPaths::getDataDir(), "settings/fills");
}

std::string userPresetsDirectory() {
	return AppPaths::joinPath(AppPaths::getUserDataDir(), "user/settings/fills");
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

bool loadFromFile(ecs::FillStyle& style, const std::string& path) {
	std::ifstream in(path);
	if (!in) {
		return false;
	}
	json root;
	try {
		in >> root;
	} catch (const std::exception& ex) {
		spdlog::error("[FillPresets] parse '{}': {}", path, ex.what());
		return false;
	}
	fillStyleFromJson(root, style);
	return true;
}

bool loadNamed(ecs::FillStyle& style, const std::string& stem) {
	const std::string user = AppPaths::joinPath(userPresetsDirectory(), stem + ".json");
	std::error_code ec;
	if (std::filesystem::is_regular_file(user, ec) && loadFromFile(style, user)) {
		style.presetName = stem;
		return true;
	}
	const std::string shipped = AppPaths::joinPath(shippedPresetsDirectory(), stem + ".json");
	if (std::filesystem::is_regular_file(shipped, ec) && loadFromFile(style, shipped)) {
		style.presetName = stem;
		return true;
	}
	if (applyFactoryPreset(style, stem)) {
		style.presetName = stem;
		return true;
	}
	return false;
}

json recipeJson(const ecs::FillStyle& style) {
	json j;
	fillStyleToJson(style, j);
	j.erase("presetName");
	j.erase("name");
	return j;
}

} // namespace

std::string FillPresets::presetsDirectory() {
	return userPresetsDirectory();
}

std::vector<std::string> FillPresets::listPresetNames() {
	std::vector<std::string> names;
	collectPresetStems(userPresetsDirectory(), names);
	collectPresetStems(shippedPresetsDirectory(), names);
	appendFactoryNames(names);
	std::sort(names.begin(), names.end());
	return names;
}

bool FillPresets::savePreset(ecs::FillStyle& style, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	const auto dir = userPresetsDirectory();
	std::error_code ec;
	std::filesystem::create_directories(dir, ec);

	json root;
	style.presetName = stem;
	fillStyleToJson(style, root);
	root["name"] = stem;
	root["presetName"] = stem;

	const std::string path = AppPaths::joinPath(dir, stem + ".json");
	std::ofstream out(path);
	if (!out) {
		spdlog::error("[FillPresets] failed to write '{}'", path);
		return false;
	}
	out << root.dump(2);
	spdlog::info("[FillPresets] saved '{}'", path);
	return true;
}

bool FillPresets::loadPreset(ecs::FillStyle& style, const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	if (!loadNamed(style, stem)) {
		spdlog::warn("[FillPresets] missing '{}'", stem);
		return false;
	}
	spdlog::info("[FillPresets] loaded '{}'", stem);
	return true;
}

bool FillPresets::deletePreset(const std::string& presetName) {
	const std::string stem = sanitizePresetStem(presetName);
	std::error_code ec;
	const std::string user = AppPaths::joinPath(userPresetsDirectory(), stem + ".json");
	if (std::filesystem::remove(user, ec)) {
		return true;
	}
	const std::string shipped = AppPaths::joinPath(shippedPresetsDirectory(), stem + ".json");
	if (std::filesystem::remove(shipped, ec)) {
		return true;
	}
	spdlog::warn("[FillPresets] delete failed '{}'", stem);
	return false;
}

bool FillPresets::namedPresetDiffers(const ecs::FillStyle& style) {
	if (style.presetName.empty()) {
		return false;
	}
	ecs::FillStyle fromNamed;
	if (!loadNamed(fromNamed, style.presetName)) {
		return true;
	}
	return recipeJson(style) != recipeJson(fromNamed);
}

} // namespace plot
} // namespace rigkit
