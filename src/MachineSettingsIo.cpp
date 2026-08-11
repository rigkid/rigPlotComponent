#include "MachineSettingsIo.h"
#include <fstream>
#include "core/util/AppPaths.h"

namespace rigkit {
namespace plot {
namespace {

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

} // namespace

void machineSettingsToJson(const ecs::CMachineSettings& m, json& j) {
	j["presetName"] = m.presetName;
	j["envelope"] = {{"minX", m.envelope.minX}, {"minY", m.envelope.minY},
					 {"minZ", m.envelope.minZ}, {"maxX", m.envelope.maxX},
					 {"maxY", m.envelope.maxY}, {"maxZ", m.envelope.maxZ}};
	j["artwork"] = {{"originX", m.artwork.originX},
					{"originY", m.artwork.originY},
					{"corner", static_cast<int>(m.artwork.corner)}};
	j["signZ"] = m.signZ;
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
	bool haveArtworkCorner = false;
	if (j.contains("artwork") && j["artwork"].is_object()) {
		const auto& a = j["artwork"];
		m.artwork.originX = a.value("originX", m.artwork.originX);
		m.artwork.originY = a.value("originY", m.artwork.originY);
		if (a.contains("corner")) {
			m.artwork.corner = cornerFromInt(a.value("corner", static_cast<int>(m.artwork.corner)));
			haveArtworkCorner = true;
		}
	} else if (j.contains("bed") && j["bed"].is_object()) {
		const auto& b = j["bed"];
		m.artwork.originX = b.value("paperOriginX", m.artwork.originX);
		m.artwork.originY = b.value("paperOriginY", m.artwork.originY);
	}
	if (j.contains("signZ") && j["signZ"].is_number()) {
		m.signZ = j["signZ"].get<float>();
	} else if (j.contains("axes") && j["axes"].is_object()) {
		const auto& a = j["axes"];
		m.signZ = a.value("signZ", m.signZ);
		if (!haveArtworkCorner) {
			const float sx = a.value("signX", 1.f);
			const float sy = a.value("signY", 1.f);
			m.artwork.corner = cornerFromSigns(sx, sy);
		}
	}
	m.signZ = (m.signZ < 0.f) ? -1.f : 1.f;
}

ecs::CMachineSettings machineSettingsFromPrefs(const MachinePrefs& prefs) {
	ecs::CMachineSettings m;
	m.presetName = prefs.name;
	m.envelope = prefs.envelope;
	m.artwork = prefs.artwork;
	m.signZ = (prefs.axes.signZ < 0.f) ? -1.f : 1.f;
	return m;
}

void applyMachineSettingsToPrefs(const ecs::CMachineSettings& m, MachinePrefs& prefs) {
	prefs.name = m.presetName;
	prefs.envelope = m.envelope;
	prefs.artwork = m.artwork;
	prefs.axes.signZ = (m.signZ < 0.f) ? -1.f : 1.f;
	prefs.syncAxesFromCorner();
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
