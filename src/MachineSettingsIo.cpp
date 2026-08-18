#include "MachineSettingsIo.h"
#include <fstream>
#include "OriginAnchor.h"
#include "core/util/AppPaths.h"

namespace rigkit {
namespace plot {
namespace {

/** @brief Map retired 4-corner ints (and old sign pairs) onto a 3×3 cell. */
int cellFromLegacyCorner(int corner) {
	switch (corner) {
	case 1:
		return kAnchorTopRight;
	case 2:
		return kAnchorBottomLeft;
	case 3:
		return kAnchorBottomRight;
	case 0:
	default:
		return kAnchorTopLeft;
	}
}

int cellFromLegacySigns(float signX, float signY) {
	const bool nx = signX < 0.f;
	const bool ny = signY < 0.f;
	if (!nx && !ny) {
		return kAnchorTopLeft;
	}
	if (nx && !ny) {
		return kAnchorTopRight;
	}
	if (!nx && ny) {
		return kAnchorBottomLeft;
	}
	return kAnchorBottomRight;
}

} // namespace

void machineSettingsToJson(const ecs::CMachineSettings& m, json& j) {
	j["presetName"] = m.presetName;
	j["envelope"] = {{"minX", m.envelope.minX}, {"minY", m.envelope.minY},
					 {"minZ", m.envelope.minZ}, {"maxX", m.envelope.maxX},
					 {"maxY", m.envelope.maxY}, {"maxZ", m.envelope.maxZ}};
	j["artwork"] = {{"originX", m.artwork.originX},
					{"originY", m.artwork.originY},
					{"originAnchor", originAnchorToId(m.artwork.originAnchor)},
					{"originHeight", originAnchorHeightToId(m.artwork.originHeight)}};
}

void machineSettingsFromJson(const json& j, ecs::CMachineSettings& m) {
	m.presetName = j.value("presetName", j.value("name", m.presetName));
	if (j.contains("envelope") && j["envelope"].is_object()) {
		const auto& e = j["envelope"];
		m.envelope.minX = e.value("minX", m.envelope.minX);
		m.envelope.minY = e.value("minY", m.envelope.minY);
		m.envelope.minZ = e.value("minZ", m.envelope.minZ);
		m.envelope.maxX = e.value("maxX", m.envelope.maxX);
		m.envelope.maxY = e.value("maxY", m.envelope.maxY);
		m.envelope.maxZ = e.value("maxZ", m.envelope.maxZ);
	}
	bool haveCell = false;
	if (j.contains("artwork") && j["artwork"].is_object()) {
		const auto& a = j["artwork"];
		m.artwork.originX = a.value("originX", m.artwork.originX);
		m.artwork.originY = a.value("originY", m.artwork.originY);
		if (a.contains("originAnchor") && a["originAnchor"].is_string()) {
			m.artwork.originAnchor = originAnchorFromId(a["originAnchor"].get<std::string>());
			haveCell = true;
		} else if (a.contains("corner")) {
			m.artwork.originAnchor =
				cellFromLegacyCorner(a.value("corner", 0));
			haveCell = true;
		}
		if (a.contains("originHeight") && a["originHeight"].is_string()) {
			m.artwork.originHeight =
				originAnchorHeightFromId(a["originHeight"].get<std::string>());
		}
	} else if (j.contains("bed") && j["bed"].is_object()) {
		const auto& b = j["bed"];
		m.artwork.originX = b.value("paperOriginX", m.artwork.originX);
		m.artwork.originY = b.value("paperOriginY", m.artwork.originY);
	}
	if (!haveCell && j.contains("axes") && j["axes"].is_object()) {
		const auto& a = j["axes"];
		m.artwork.originAnchor =
			cellFromLegacySigns(a.value("signX", 1.f), a.value("signY", 1.f));
	}
	if (m.artwork.originAnchor < 0 || m.artwork.originAnchor >= kOriginAnchorCount) {
		m.artwork.originAnchor = kAnchorBottomLeft;
	}
	if (m.artwork.originHeight < 0 || m.artwork.originHeight >= kOriginAnchorHeightCount) {
		m.artwork.originHeight = kAnchorHeightMin;
	}
}

ecs::CMachineSettings machineSettingsFromPrefs(const MachinePrefs& prefs) {
	ecs::CMachineSettings m;
	m.presetName = prefs.name;
	m.envelope = prefs.envelope;
	m.artwork = prefs.artwork;
	return m;
}

void applyMachineSettingsToPrefs(const ecs::CMachineSettings& m, MachinePrefs& prefs) {
	prefs.name = m.presetName;
	prefs.envelope = m.envelope;
	prefs.artwork = m.artwork;
}

bool machineSettingsEqual(const ecs::CMachineSettings& a, const ecs::CMachineSettings& b) {
	json ja;
	json jb;
	machineSettingsToJson(a, ja);
	machineSettingsToJson(b, jb);
	return ja == jb;
}

bool machineNamedPresetDiffers(const MachinePrefs& prefs) {
	if (prefs.name.empty()) {
		return false;
	}
	const std::string path =
		AppPaths::joinPath(MachinePrefs::presetsDirectory(), prefs.name + ".json");
	std::ifstream in(path);
	if (!in) {
		return true; // missing local preset → mark dirty so Save can create it
	}
	try {
		json j;
		in >> j;
		ecs::CMachineSettings fromFile;
		machineSettingsFromJson(j, fromFile);
		return !machineSettingsEqual(machineSettingsFromPrefs(prefs), fromFile);
	} catch (...) {
		return true;
	}
}

} // namespace plot
} // namespace rigkit
