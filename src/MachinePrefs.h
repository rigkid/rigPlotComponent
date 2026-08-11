#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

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
 * @brief Which corner of the document sheet maps with which XY direction.
 * @details Document space is Y-down (+X right, +Y down). Corner selects signX/signY
 * for document→machine (replaces Invert +X/+Y). Invert Z stays separate.
 */
enum class OriginCorner : int { TopLeft = 0, TopRight = 1, BottomLeft = 2, BottomRight = 3 };

/**
 * @brief Primary artwork zone on the machine bed (where document 0,0 sits).
 * @details Distinct from per-doc fixture zones (CMachineZone). origin* are machine mm.
 */
struct ArtworkZone {
	float originX = 0.f;
	float originY = 0.f;
	OriginCorner corner = OriginCorner::TopLeft;
};

/**
 * @brief Axis signs for document→machine (XY from corner; Z user-set).
 */
struct AxisConvention {
	float signX = 1.f;
	float signY = 1.f;
	float signZ = 1.f;

	void normalize() {
		signX = (signX < 0.f) ? -1.f : 1.f;
		signY = (signY < 0.f) ? -1.f : 1.f;
		signZ = (signZ < 0.f) ? -1.f : 1.f;
	}
};

/** @brief XY signs for a document Y-down sheet at @p corner. */
inline AxisConvention signsForCorner(OriginCorner corner) {
	AxisConvention a;
	switch (corner) {
	case OriginCorner::TopLeft:
		a.signX = 1.f;
		a.signY = 1.f;
		break;
	case OriginCorner::TopRight:
		a.signX = -1.f;
		a.signY = 1.f;
		break;
	case OriginCorner::BottomLeft:
		a.signX = 1.f;
		a.signY = -1.f;
		break;
	case OriginCorner::BottomRight:
		a.signX = -1.f;
		a.signY = -1.f;
		break;
	}
	return a;
}

inline OriginCorner cornerFromSigns(float signX, float signY) {
	const bool nx = signX < 0.f;
	const bool ny = signY < 0.f;
	if (!nx && !ny) {
		return OriginCorner::TopLeft;
	}
	if (nx && !ny) {
		return OriginCorner::TopRight;
	}
	if (!nx && ny) {
		return OriginCorner::BottomLeft;
	}
	return OriginCorner::BottomRight;
}

inline const char* originCornerLabel(OriginCorner c) {
	switch (c) {
	case OriginCorner::TopLeft:
		return "Top Left";
	case OriginCorner::TopRight:
		return "Top Right";
	case OriginCorner::BottomLeft:
		return "Bottom Left";
	case OriginCorner::BottomRight:
		return "Bottom Right";
	}
	return "Top Left";
}

/**
 * @brief Machine-scoped prefs (JSON under data/settings/).
 * @details Geometry (envelope, artwork, axes) also snapshots into the `.rig` as
 * `x.rigkit.machine_settings`. Serial path and baud stay host-local only.
 */
struct MachinePrefs {
	std::string name = "Default"; ///< Active machine preset display name
	Envelope envelope;
	ArtworkZone artwork;
	AxisConvention axes;				   ///< XY synced from artwork.corner; signZ is independent
	std::string serialDevicePath = "stub"; ///< COM/tty path or `"stub"` (log-only)
	int baudRate = 115200;

	static const char* defaultRelativePath() { return "settings/MachinePrefs.json"; }
	/** @brief Directory for named machine presets (`data/settings/machines/`). */
	static std::string presetsDirectory();

	/** @brief Sync axes.signX/Y from artwork.corner; leave signZ. */
	void syncAxesFromCorner() {
		const AxisConvention xy = signsForCorner(artwork.corner);
		axes.signX = xy.signX;
		axes.signY = xy.signY;
		axes.normalize();
	}

	glm::vec2 documentToMachine(const glm::vec2& docMm) const {
		return {artwork.originX + axes.signX * docMm.x, artwork.originY + axes.signY * docMm.y};
	}

	glm::vec2 machineToDocument(const glm::vec2& machineMm) const {
		const float sx = axes.signX != 0.f ? axes.signX : 1.f;
		const float sy = axes.signY != 0.f ? axes.signY : 1.f;
		return {(machineMm.x - artwork.originX) / sx, (machineMm.y - artwork.originY) / sy};
	}

	/** @brief Place artwork origin at envelope corner matching artwork.corner. */
	void resetArtworkOriginToEnvelope() {
		switch (artwork.corner) {
		case OriginCorner::TopLeft:
			artwork.originX = envelope.minX;
			artwork.originY = envelope.minY;
			break;
		case OriginCorner::TopRight:
			artwork.originX = envelope.maxX;
			artwork.originY = envelope.minY;
			break;
		case OriginCorner::BottomLeft:
			artwork.originX = envelope.minX;
			artwork.originY = envelope.maxY;
			break;
		case OriginCorner::BottomRight:
			artwork.originX = envelope.maxX;
			artwork.originY = envelope.maxY;
			break;
		}
		syncAxesFromCorner();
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
