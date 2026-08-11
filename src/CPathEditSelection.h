#pragma once

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Bed edit tool.
 * @details ObjectSelect = black arrow (whole paths). DirectSelect = white arrow
 * (anchors / handles). Pen* = point ops and draw.
 */
enum class PathEditTool : uint8_t {
	DirectSelect = 0,
	PenAdd = 1,
	PenRemove = 2,
	PenDraw = 3,
	ObjectSelect = 4,
	Text = 5
};

/** @brief Which part of a command is under the cursor / drag. */
enum class PathEditPart : uint8_t {
	None = 0,
	Endpoint = 1,
	Control1 = 2,
	Control2 = 3,
	Segment = 4
};

/** @brief One selected path — layer index in PlotDoc::layerEntities() order. */
struct PathSelRef {
	int layerIndex = -1;
	int pathIndex = -1;

	bool valid() const { return layerIndex >= 0 && pathIndex >= 0; }
	bool operator==(const PathSelRef& o) const {
		return layerIndex == o.layerIndex && pathIndex == o.pathIndex;
	}
};

/**
 * @brief Which layer path / command is under edit — data only.
 * @details Primary `layerIndex` / `pathIndex` is the focus for pen ops.
 * `pathIndices` + parallel `layerIndices` hold multi-select (same length).
 * When `layerIndices` is empty, every entry in `pathIndices` is on `layerIndex`
 * (legacy single-layer multi-select).
 */
struct CPathEditSelection {
	int layerIndex = -1;
	int pathIndex = -1;
	int commandIndex = -1;
	PathEditTool tool = PathEditTool::ObjectSelect;
	PathEditPart part = PathEditPart::None;
	std::vector<int> pathIndices;
	std::vector<int> layerIndices;

	/** Focused live text item on @p layerIndex (−1 = none). */
	int textIndex = -1;
	/** Default / focused text size for Text tool (mm). */
	float textSizeMm = 24.f;

	/** PenDraw in-progress segment (content mm); clear when idle. */
	bool previewActive = false;
	float previewX0 = 0.f;
	float previewY0 = 0.f;
	float previewX1 = 0.f;
	float previewY1 = 0.f;

	/**
	 * @brief Pending outgoing Bezier handle for the open pen path (content mm).
	 * @details Set by pen drag at the last placed point; becomes `c1` of the next CubicTo.
	 */
	bool penHasOutgoing = false;
	float penOutX = 0.f;
	float penOutY = 0.f;

	/** @brief Multi-select as (layer, path) refs; empty if nothing selected. */
	std::vector<PathSelRef> selectedRefs() const {
		std::vector<PathSelRef> out;
		if (!pathIndices.empty()) {
			out.reserve(pathIndices.size());
			for (size_t i = 0; i < pathIndices.size(); ++i) {
				const int li = (i < layerIndices.size()) ? layerIndices[i] : layerIndex;
				out.push_back({li, pathIndices[i]});
			}
			return out;
		}
		if (pathIndex >= 0) {
			out.push_back({layerIndex, pathIndex});
		}
		return out;
	}

	/** @brief Path indices on the primary layer only (legacy helpers / plotter panels). */
	std::vector<int> selectedPaths() const {
		std::vector<int> out;
		for (const auto& r : selectedRefs()) {
			if (r.layerIndex == layerIndex && r.pathIndex >= 0) {
				out.push_back(r.pathIndex);
			}
		}
		return out;
	}

	bool isPathSelected(int layer, int path) const {
		if (path < 0) {
			return false;
		}
		for (const auto& r : selectedRefs()) {
			if (r.layerIndex == layer && r.pathIndex == path) {
				return true;
			}
		}
		return false;
	}

	bool isPathSelected(int path) const { return isPathSelected(layerIndex, path); }

	void selectOnly(int layer, int path) {
		layerIndex = layer;
		pathIndex = path;
		pathIndices.clear();
		layerIndices.clear();
		textIndex = -1;
		if (path >= 0 && layer >= 0) {
			pathIndices.push_back(path);
			layerIndices.push_back(layer);
			commandIndex = 0;
			part = PathEditPart::Endpoint;
		} else {
			commandIndex = -1;
			part = PathEditPart::None;
		}
	}

	void selectOnly(int path) { selectOnly(layerIndex, path); }

	/** @brief Focus one live text item; clears path multi-select. */
	void selectText(int layer, int index) {
		layerIndex = layer;
		textIndex = index;
		pathIndex = -1;
		pathIndices.clear();
		layerIndices.clear();
		commandIndex = -1;
		part = PathEditPart::None;
		clearPreview();
	}

	void togglePath(int layer, int path) {
		if (path < 0 || layer < 0) {
			return;
		}
		// Normalize legacy (pathIndices without layerIndices) onto primary layer.
		if (!pathIndices.empty() && layerIndices.size() != pathIndices.size()) {
			layerIndices.assign(pathIndices.size(), layerIndex);
		}
		for (size_t i = 0; i < pathIndices.size(); ++i) {
			const int li = (i < layerIndices.size()) ? layerIndices[i] : layerIndex;
			if (li == layer && pathIndices[i] == path) {
				pathIndices.erase(pathIndices.begin() + static_cast<std::ptrdiff_t>(i));
				if (i < layerIndices.size()) {
					layerIndices.erase(layerIndices.begin() + static_cast<std::ptrdiff_t>(i));
				}
				if (pathIndex == path && layerIndex == layer) {
					if (pathIndices.empty()) {
						pathIndex = -1;
					} else {
						pathIndex = pathIndices.back();
						layerIndex = layerIndices.empty() ? layerIndex : layerIndices.back();
					}
				}
				commandIndex = pathIndex >= 0 ? 0 : -1;
				part = pathIndex >= 0 ? PathEditPart::Endpoint : PathEditPart::None;
				return;
			}
		}
		pathIndices.push_back(path);
		layerIndices.push_back(layer);
		pathIndex = path;
		layerIndex = layer;
		commandIndex = 0;
		part = PathEditPart::Endpoint;
	}

	void togglePath(int path) { togglePath(layerIndex, path); }

	void clearPreview() { previewActive = false; }

	void setPreview(float x0, float y0, float x1, float y1) {
		previewActive = true;
		previewX0 = x0;
		previewY0 = y0;
		previewX1 = x1;
		previewY1 = y1;
	}

	void clearPenOutgoing() { penHasOutgoing = false; }

	void setPenOutgoing(float x, float y) {
		penHasOutgoing = true;
		penOutX = x;
		penOutY = y;
	}

	void clearPaths() {
		pathIndex = -1;
		pathIndices.clear();
		layerIndices.clear();
		commandIndex = -1;
		part = PathEditPart::None;
		textIndex = -1;
		clearPreview();
		clearPenOutgoing();
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Layer Index", EPT_INT, &layerIndex},
				{1, "Path Index", EPT_INT, &pathIndex},
				{2, "Command Index", EPT_INT, &commandIndex}};
	}
};

} // namespace ecs
} // namespace rigkit
