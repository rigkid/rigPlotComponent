#pragma once

/**
 * @file MachinePrefs.h
 * @brief Machine envelope + artwork origin (offset only — no axis invert).
 */

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "OriginAnchor.h"

namespace rigkit {
namespace plot {

/**
 * @brief Software work envelope in machine coordinates (mm).
 * @details Not GRBL $130–132 — used to clamp / soft-check outbound paths.
 */
struct Envelope {
	float minX = 0.f;
	float minY = 0.f;
	float minZ = -10.f;
	float maxX = 420.f;
	float maxY = 297.f;
	float maxZ = 40.f;

	float spanX() const { return maxX - minX; }
	float spanY() const { return maxY - minY; }
};

/**
 * @brief Where document (0,0) sits on the machine bed (machine mm).
 * @details Distinct from per-doc fixture zones (CMachineZone). Axes stay +X +Y;
 * pick a cuboid cell via @ref originAnchor / @ref originHeight when snapping to
 * the envelope.
 */
struct ArtworkZone {
	float originX = 0.f;
	float originY = 0.f;
	/// 3×3 face cell used when placing origin on the envelope (not a sign map).
	int originAnchor = kAnchorBottomLeft;
	/// Z slice for envelope home (`min` / `center` / `max`).
	int originHeight = kAnchorHeightMin;
};

/**
 * @brief Machine-scoped prefs (JSON under data/settings/).
 * @details Geometry (envelope, artwork) also snapshots into the `.rig` as
 * `x.rigkit.machine_settings`. Serial path and baud stay host-local only.
 */
struct MachinePrefs {
	std::string name = "Default"; ///< Active machine preset display name
	Envelope envelope;
	ArtworkZone artwork;
	std::string serialDevicePath = "stub"; ///< COM/tty path or `"stub"` (log-only)
	int baudRate = 115200;

	static const char* defaultRelativePath() { return "settings/MachinePrefs.json"; }
	/** @brief Directory for named machine presets (`data/settings/machines/`). */
	static std::string presetsDirectory();

	/** @brief Document mm → machine mm (origin offset only). */
	glm::vec2 documentToMachine(const glm::vec2& docMm) const {
		return {artwork.originX + docMm.x, artwork.originY + docMm.y};
	}

	/** @brief Machine mm → document mm. */
	glm::vec2 machineToDocument(const glm::vec2& machineMm) const {
		return {machineMm.x - artwork.originX, machineMm.y - artwork.originY};
	}

	/** @brief Place artwork origin at the envelope cell named by artwork.origin*. */
	void resetArtworkOriginToEnvelope() {
		const glm::vec2 size{envelope.spanX(), envelope.spanY()};
		const glm::vec2 off = anchorOffsetMmYUp(artwork.originAnchor, size);
		artwork.originX = envelope.minX + off.x;
		artwork.originY = envelope.minY + off.y;
	}

	/** @brief Machine Z of the envelope home cell. */
	float envelopeHomeZ() const {
		return anchorOffsetZ(artwork.originHeight, envelope.minZ, envelope.maxZ);
	}

	/** @brief Load from data-relative or absolute path; missing file keeps defaults. */
	bool load(const std::string& jsonPath = {}, bool jsonPathIsAbsolute = false);

	/** @brief Save pretty JSON; creates parent directories as needed. */
	bool save(const std::string& jsonPath = {}, bool jsonPathIsAbsolute = false) const;

	/** @brief Stem names of `*.json` files under presetsDirectory(). */
	static std::vector<std::string> listPresetNames();
	/** @brief Save this prefs as `settings/machines/<name>.json` and set @ref name. */
	bool savePreset(const std::string& presetName);
	/** @brief Load `settings/machines/<name>.json` into this object. */
	bool loadPreset(const std::string& presetName);
	/** @brief Delete a named preset file (does not clear active prefs). */
	static bool deletePreset(const std::string& presetName);
};

} // namespace plot
} // namespace rigkit
