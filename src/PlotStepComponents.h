#pragma once

/**
 * @file
 * @brief Typed POD parameter components for plot prepare-pipeline and layer-effect steps.
 * @details Pure data only - no JSON, no ImGui, no execution code. Member defaults
 * are the single source of truth; `GetProperties()` drives both `RenderProps` UI
 * and generic `.rig` serialization.
 */

#include <cstdint>
#include <vector>

#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief Lateral displacement waveform for `CStepWave`. */
enum class WaveForm : int { Sine = 0, Triangle = 1, Noise = 2 };
inline constexpr const char* kWaveFormNames[] = {"Sine", "Triangle", "Noise"};
inline constexpr const char* kWaveFormIds[] = {"sine", "triangle", "noise"};
inline constexpr int kWaveFormCount = 3;

/** @brief Noise generator mode when `CStepWave::waveform == WaveForm::Noise`. */
enum class WaveNoise : int { Smooth = 0, White = 1, Brown = 2 };
inline constexpr const char* kWaveNoiseNames[] = {"Smooth", "White", "Brown"};
inline constexpr const char* kWaveNoiseIds[] = {"smooth", "white", "brown"};
inline constexpr int kWaveNoiseCount = 3;

/** @brief Z-axis waveform for `CStepZWave`. */
enum class ZWaveForm : int { RectifiedSine = 0, Sine = 1, Square = 2 };
inline constexpr const char* kZWaveFormNames[] = {"Rectified Sine", "Sine", "Square"};
inline constexpr const char* kZWaveFormIds[] = {"rectified_sine", "sine", "square"};
inline constexpr int kZWaveFormCount = 3;

/** @brief Join strokes whose endpoints sit within `toleranceMm`. */
struct CStepLineMerge {
	float toleranceMm = 0.05f;
	bool allowReverse = true;

	bool operator==(const CStepLineMerge&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Tolerance (mm)", EPT_FLOAT, &toleranceMm},
				{1, "Allow reverse", EPT_BOOL, &allowReverse}};
	}
};

/** @brief Greedy nearest-neighbour stroke ordering to cut pen-up travel. */
struct CStepLineSort {
	bool allowReverse = true;

	bool operator==(const CStepLineSort&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Allow reverse", EPT_BOOL, &allowReverse}}; }
};

/** @brief Ramer-Douglas-Peucker simplification on flattened paths. */
struct CStepSimplify {
	float toleranceMm = 0.1f;

	bool operator==(const CStepSimplify&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Tolerance (mm)", EPT_FLOAT, &toleranceMm}}; }
};

/** @brief Author additive Z ramps at stroke start and end. */
struct CStepStrokeDepth {
	float rampInMm = 5.f;
	float rampOutMm = 5.f;
	float depthMm = 2.f;
	float curvePow = 2.f;

	bool operator==(const CStepStrokeDepth&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Ramp in (mm)", EPT_FLOAT, &rampInMm},
				{1, "Ramp out (mm)", EPT_FLOAT, &rampOutMm},
				{2, "Depth (mm)", EPT_FLOAT, &depthMm},
				{3, "Curve pow", EPT_FLOAT, &curvePow}};
	}
};

/** @brief Densify strokes and add a Z waveform onto `pathZOffsets`. */
struct CStepZWave {
	ZWaveForm waveform = ZWaveForm::RectifiedSine;
	float amplitudeMm = 1.f;
	float periodMm = 10.f;
	float phaseMm = 0.f;
	float quantizationMm = 0.5f;

	bool operator==(const CStepZWave&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Waveform", EPT_ENUM, &waveform, kZWaveFormNames, kZWaveFormCount},
				{1, "Amplitude (mm)", EPT_FLOAT, &amplitudeMm},
				{2, "Period (mm)", EPT_FLOAT, &periodMm},
				{3, "Phase (mm)", EPT_FLOAT, &phaseMm},
				{4, "Quantization (mm)", EPT_FLOAT, &quantizationMm}};
	}
};

/** @brief Displace strokes sideways with a sine, triangle, or noise wave. */
struct CStepWave {
	WaveForm waveform = WaveForm::Sine;
	float amplitudeMm = 1.f;
	float periodMm = 10.f;
	float phaseMm = 0.f;
	bool pin = false;
	float skew = 0.5f;
	float taperInMm = 0.f;
	float taperOutMm = 0.f;
	WaveNoise noiseType = WaveNoise::Smooth;
	int seed = 0;
	float quantizationMm = 0.5f;

	bool operator==(const CStepWave&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Waveform", EPT_ENUM, &waveform, kWaveFormNames, kWaveFormCount},
				{1, "Amplitude (mm)", EPT_FLOAT, &amplitudeMm},
				{2, "Period (mm)", EPT_FLOAT, &periodMm},
				{3, "Phase (mm)", EPT_FLOAT, &phaseMm},
				{4, "Pin start", EPT_BOOL, &pin},
				{5, "Skew (0-1)", EPT_FLOAT, &skew},
				{6, "Taper in (mm)", EPT_FLOAT, &taperInMm},
				{7, "Taper out (mm)", EPT_FLOAT, &taperOutMm},
				{8, "Noise type", EPT_ENUM, &noiseType, kWaveNoiseNames, kWaveNoiseCount},
				{9, "Seed", EPT_INT, &seed},
				{10, "Quantization (mm)", EPT_FLOAT, &quantizationMm}};
	}
};

/** @brief Split strokes into on/off dashes (optional random length bands). */
struct CStepDash {
	float onMm = 0.f;
	float onMaxMm = 0.f;
	float offMm = 0.f;
	float offMaxMm = 0.f;
	int seed = 0;

	bool operator==(const CStepDash&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "On min (mm)", EPT_FLOAT, &onMm},
				{1, "On max (mm)", EPT_FLOAT, &onMaxMm},
				{2, "Off min (mm)", EPT_FLOAT, &offMm},
				{3, "Off max (mm)", EPT_FLOAT, &offMaxMm},
				{4, "Seed", EPT_INT, &seed}};
	}
};

/** @brief Emit short tick marks across each stroke at `spacingMm` intervals. */
struct CStepTick {
	float lengthMm = 2.f;
	float spacingMm = 2.f;
	float phaseMm = 0.f;
	float angleDeg = 90.f;
	bool keepBase = false;

	bool operator==(const CStepTick&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Length (mm)", EPT_FLOAT, &lengthMm},
				{1, "Spacing (mm)", EPT_FLOAT, &spacingMm},
				{2, "Phase (mm)", EPT_FLOAT, &phaseMm},
				{3, "Angle (deg)", EPT_FLOAT, &angleDeg},
				{4, "Keep base", EPT_BOOL, &keepBase}};
	}
};

/** @brief Split or augment stroke ends so tool-down landing covers both ends. */
struct CStepTouchUp {
	float lengthMm = 10.f;
	bool outsideIn = true;
	bool endsOnly = false;

	bool operator==(const CStepTouchUp&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Length (mm)", EPT_FLOAT, &lengthMm},
				{1, "Outside in", EPT_BOOL, &outsideIn},
				{2, "Ends only", EPT_BOOL, &endsOnly}};
	}
};

/** @brief Split strokes at short on/off intervals so the pen lifts along the line. */
struct CStepStrokeLift {
	float onMm = 2.f;
	float offMm = 2.f;

	bool operator==(const CStepStrokeLift&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "On min (mm)", EPT_FLOAT, &onMm}, {1, "Off min (mm)", EPT_FLOAT, &offMm}};
	}
};

/** @brief Drop duplicate segments quantized to `toleranceMm`. */
struct CStepDedupe {
	float toleranceMm = 0.05f;

	bool operator==(const CStepDedupe&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Tolerance (mm)", EPT_FLOAT, &toleranceMm}}; }
};

/** @brief Drop strokes outside a length band or open/closed predicate. */
struct CStepFilter {
	float minLengthMm = 0.f;
	float maxLengthMm = 1e9f;
	bool closedOnly = false;
	bool openOnly = false;
	float closedToleranceMm = 0.05f;

	bool operator==(const CStepFilter&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Minimum length (mm)", EPT_FLOAT, &minLengthMm},
				{1, "Maximum length (mm)", EPT_FLOAT, &maxLengthMm},
				{2, "Closed paths only", EPT_BOOL, &closedOnly},
				{3, "Open paths only", EPT_BOOL, &openOnly},
				{4, "Closed tolerance (mm)", EPT_FLOAT, &closedToleranceMm}};
	}
};

/** @brief Reverse stroke order and/or flip individual stroke directions. */
struct CStepReverse {
	bool reverseOrder = true;
	bool flipLines = false;

	bool operator==(const CStepReverse&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Reverse order", EPT_BOOL, &reverseOrder},
				{1, "Flip lines", EPT_BOOL, &flipLines}};
	}
};

/** @brief Split every polyline into two-point line segments (no settings). */
struct CStepSplitAll {
	static constexpr bool kNoProperties = true;

	uint8_t _ = 0;

	bool operator==(const CStepSplitAll&) const = default;

	std::vector<sProp> GetProperties() { return {}; }
};

/** @brief Repeat every draw stroke `count` times in place. */
struct CStepMultipass {
	int count = 2;

	bool operator==(const CStepMultipass&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Count", EPT_INT, &count}}; }
};

/** @brief Quantize flattened polyline vertices onto a square grid of `pitchMm`. */
struct CStepSnap {
	float pitchMm = 1.f;

	bool operator==(const CStepSnap&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Grid pitch (mm)", EPT_FLOAT, &pitchMm}}; }
};

/** @brief Randomly shuffle stroke order (`seed < 0` uses wall clock). */
struct CStepLineShuffle {
	int seed = -1;

	bool operator==(const CStepLineShuffle&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Seed", EPT_INT, &seed}}; }
};

/** @brief Translate all paths by `(offsetXMm, offsetYMm)`. */
struct CStepTranslate {
	float offsetXMm = 0.f;
	float offsetYMm = 0.f;

	bool operator==(const CStepTranslate&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Offset X (mm)", EPT_FLOAT, &offsetXMm},
				{1, "Offset Y (mm)", EPT_FLOAT, &offsetYMm}};
	}
};

/** @brief Scale all paths around the bag centroid. */
struct CStepScale {
	float scaleX = 1.f;
	float scaleY = 1.f;

	bool operator==(const CStepScale&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Scale X", EPT_FLOAT, &scaleX}, {1, "Scale Y", EPT_FLOAT, &scaleY}};
	}
};

/** @brief Scale paths to target bounds (`fitDimensions` preserves aspect ratio). */
struct CStepScaleTo {
	float widthMm = 100.f;
	float heightMm = 100.f;
	bool fitDimensions = false;

	bool operator==(const CStepScaleTo&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Width (mm)", EPT_FLOAT, &widthMm},
				{1, "Height (mm)", EPT_FLOAT, &heightMm},
				{2, "Fit dimensions", EPT_BOOL, &fitDimensions}};
	}
};

/** @brief Rotate all paths around the bag centroid by `angleDeg`. */
struct CStepRotate {
	float angleDeg = 0.f;

	bool operator==(const CStepRotate&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Angle (deg)", EPT_FLOAT, &angleDeg}}; }
};

/** @brief Shear all paths around the bag centroid by `(skewXDeg, skewYDeg)`. */
struct CStepSkew {
	float skewXDeg = 0.f;
	float skewYDeg = 0.f;

	bool operator==(const CStepSkew&) const = default;

	std::vector<sProp> GetProperties() {
		return {{0, "Skew X (deg)", EPT_FLOAT, &skewXDeg},
				{1, "Skew Y (deg)", EPT_FLOAT, &skewYDeg}};
	}
};

/** @brief Rotate all paths 90 degrees (`clockwise` = -90, counter-clockwise = +90). */
struct CStepPageRotate {
	bool clockwise = false;

	bool operator==(const CStepPageRotate&) const = default;

	std::vector<sProp> GetProperties() { return {{0, "Clockwise", EPT_BOOL, &clockwise}}; }
};

} // namespace ecs
} // namespace rigkit
