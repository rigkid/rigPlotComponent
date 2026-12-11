#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "PlotFinderType.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

struct ParallelHatchSettings {
	float angle = 45.f;
	float lineSpacing = 2.f;
	float minBrightness = 0.f;
};

struct SketchLinesSettings {
	float lineMinLength = 5.f;
	float lineMaxLength = 80.f;
	int angleTests = 18;
	float lineDensity = 75.f;
	float eraseMin = 50.f;
	float eraseMax = 125.f;
	int squiggleMin = 3;
	int squiggleMax = 200;
	bool shouldLiftPen = true;
	float plotResolution = 0.5f;
};

struct CrossHatchSettings {
	float angle1 = 45.f;
	float angle2 = 135.f;
	bool useSecondary = true;
	float lineSpacing = 2.f;
	float minBrightness = 0.f;
};

struct GridFinderSettings {
	float lineSpacing = 5.f;
	float minBrightness = 0.f;
	bool drawHorizontal = true;
	bool drawVertical = true;
};

struct PotraceSettings {
	float thresholdMin = 0.f;
	float thresholdMax = 0.5f;
	bool invert = false;
	int turdsize = 2;
	float alphamax = 1.f;
	bool opticurve = true;
	float opttolerance = 0.2f;
	float curveResolution = 0.5f;
	bool traceHoles = true;
	float traceScale = 1.f;
	bool outputPolylines = true; ///< false keeps Potrace cubics (no flatten)
};

struct ContourSettings {
	float cannyLow = 50.f;
	float cannyHigh = 150.f;
	float minContourLen = 5.f;
};

struct StipplingSettings {
	float dotSpacingMin = 0.5f;
	float dotSpacingMax = 5.f;
	float dotRadius = 0.2f;
	int iterations = 50;
};

struct SketchCurvesSettings {
	float lineMinLength = 5.f;
	float lineMaxLength = 80.f;
	int angleTests = 18;
	float lineDensity = 75.f;
	float eraseMin = 50.f;
	float eraseMax = 125.f;
	int squiggleMin = 3;
	int squiggleMax = 200;
	bool shouldLiftPen = true;
	float curviness = 0.5f;
};

struct SketchFlowFieldSettings {
	float lineDensity = 75.f;
	float stepSizeMm = 0.5f;
	float lineMinLength = 5.f;
	float lineMaxLength = 80.f;
	bool shouldLiftPen = true;
	float eraseMin = 30.f;
	float eraseMax = 100.f;
	bool followGradient = false;
};

struct StreamlineHatchSettings {
	float seedSpacing = 2.f;
	float stepSizeMm = 0.5f;
	float lineMinLength = 2.f;
	float lineMaxLength = 200.f;
	bool followGradient = false;
	float minBrightness = 0.f;
};

struct AdaptiveHatchSettings {
	float angle = 45.f;
	float minSpacing = 0.5f;
	float maxSpacing = 5.f;
	float brightnessCurve = 1.f;
	float minBrightness = 0.f;
};

struct SpiralSettings {
	float ringSpacing = 3.f;
	float amplitude = 1.f;
	float velocity = 5.f;
	float centreX = 50.f;
	float centreY = 50.f;
	float spiralSize = 100.f;
	bool ignoreWhite = true;
};

struct ArchimedeanSpiralSettings {
	float ringSpacing = 3.f;
	float centreX = 50.f;
	float centreY = 50.f;
	float spiralSize = 100.f;
	float angleStep = 5.f;
	bool ignoreWhite = true;
};

struct LogarithmicSpiralSettings {
	float growthRate = 0.05f;
	float startRadius = 0.5f;
	float centreX = 50.f;
	float centreY = 50.f;
	float spiralSize = 100.f;
	float angleStep = 5.f;
	bool ignoreWhite = true;
};

struct AdaptiveSpiralSettings {
	float ringSpacing = 3.f;
	float centreX = 50.f;
	float centreY = 50.f;
	float spiralSize = 100.f;
	float minAngleStep = 1.f;
	float maxAngleStep = 10.f;
	float brightnessCurve = 1.f;
	bool ignoreWhite = true;
};

struct SketchSobelEdgesSettings {
	float cannyLow = 30.f;
	float cannyHigh = 100.f;
	float hatchLength = 4.f;
	float hatchSpacing = 1.5f;
	int hatchLayers = 1;
	float minEdgeMm = 2.f;
};

struct VoronoiStipplingSettings {
	int maxSites = 2000;
	int iterations = 20;
	int workSize = 128;
	float dotRadius = 0.2f;
	float minBrightness = 0.05f;
};

struct MazeFinderSettings {
	float cellSizeMm = 5.f;
	float minBrightness = 0.3f;
	int seed = 42;
};

struct VoronoiFillSettings {
	int numSites = 80;
	float hatchSpacing = 2.f;
	float hatchAngle = 45.f;
	float minBrightness = 0.05f;
	int workSize = 128;
};

struct CompositeFinderSettings {
	PlotFinderType darkFinder = PlotFinderType::SketchLines;
	PlotFinderType midFinder = PlotFinderType::ParallelHatch;
	PlotFinderType brightFinder = PlotFinderType::Stippling;
	float darkMaxBrightness = 0.35f;
	float midMaxBrightness = 0.70f;
	bool useMidRegion = true;
	bool useBrightRegion = true;
};

/** @brief How `PaintStrokes` orients each daub. */
enum class PaintStrokeDirection : int {
	FlowTangent = 0, ///< follow Sobel/ETF edge-tangent field
	FixedAngle = 1	 ///< one angle everywhere
};

/** @brief Which orientation field `PaintStrokes` builds. */
enum class PaintStrokeOrientation : int {
	Sobel = 0, ///< raw Sobel tangents
	Etf = 1	   ///< Kang edge-tangent flow (smoother, more coherent)
};

/**
 * @brief Full-coverage brush daubs — density follows brush width, not luma.
 * @details Grey 255 is treated as outside the mask (PixelFeeder stamps that).
 */
struct PaintStrokesSettings {
	float brushWidthMm = 4.f;
	float strokeLenMin = 8.f;
	float strokeLenMax = 40.f;
	float angleJitterDeg = 12.f;
	int direction = static_cast<int>(PaintStrokeDirection::FlowTangent);
	float fixedAngleDeg = 45.f;
	float overlap = 0.25f;
	int orientation = static_cast<int>(PaintStrokeOrientation::Sobel);
};

/** @brief How CurveFit constrains cubic handles after Schneider fit. */
enum class CurveHandleMode : int {
	Free = 0,			 ///< Schneider handles as solved
	CollinearSmooth = 1, ///< shared tangent at smooth joints
	AxisStraight = 2	 ///< snap each handle to horizontal or vertical
};

/**
 * @brief Threshold silhouette + cubic bezier fit.
 * @details Pixel units for area / simplify / fit so the same bag works at any
 * draw-rect scale. Handle constraint is a named choice (`CurveHandleMode`).
 */
struct CurveFitSettings {
	float threshold = 0.5f;
	bool invert = false;
	float despeckleArea = 8.f;
	float simplifyTolerance = 1.25f;
	float fitError = 1.5f;
	float cornerAngleDeg = 35.f;
	int handleMode = static_cast<int>(CurveHandleMode::CollinearSmooth);
};

/** @brief Dither for stamp-resolution process (before gradation map). */
enum class StampDither : int { None = 0, FloydSteinberg = 1, Bayer = 2 };

/**
 * @brief Where gap burns go when a pad load walks empty steps.
 * @details ExcessZone fills the excess workzone. Redistribute overstamps the
 * darkest artwork cells. Pattern walks a geometric order inside the excess
 * zone. SecondaryPlate ranks excess cells by the greyscale image assigned to
 * that excess workzone (`ImageItem.zoneId`) as a density field (dark cells
 * first). Burn opacity stays whatever the pad schedule already is.
 */
enum class StampLeftoverMode : int {
	ExcessZone = 0,
	Redistribute = 1,
	Pattern = 2,
	SecondaryPlate = 3
};

inline constexpr const char* kStampLeftoverModeNames[] = {"Excess zone", "Redistribute", "Pattern",
														  "Secondary plate"};
inline constexpr int kStampLeftoverModeCount = 4;

/**
 * @brief Fill order for Pattern leftover mode inside the excess zone.
 * @details Nearest keeps tip-aware unused-cell picks (legacy Excess zone).
 * Spiral / Phyllotaxis / Hilbert precompute a unique cell order, then wrap.
 */
enum class StampExcessPattern : int { Nearest = 0, Spiral = 1, Phyllotaxis = 2, Hilbert = 3 };

inline constexpr const char* kStampExcessPatternNames[] = {"Nearest", "Spiral", "Phyllotaxis",
														   "Hilbert"};
inline constexpr int kStampExcessPatternCount = 4;

/**
 * @brief Which ink plate StampGrid pulls from a colour source.
 * @details Grey keeps the existing greyscale working raster. Process and RGB
 * channels separate a colour file; CustomInk projects onto `inkRgb`.
 */
enum class StampSeparation : int {
	Grey = 0,
	Cyan = 1,
	Magenta = 2,
	Yellow = 3,
	Key = 4,
	Red = 5,
	Green = 6,
	Blue = 7,
	CustomInk = 8
};

inline constexpr const char* kStampSeparationNames[] = {
	"Grey", "Cyan", "Magenta", "Yellow", "Key", "Red", "Green", "Blue", "Custom Ink"};
inline constexpr const char* kStampSeparationIds[] = {"grey", "cyan",  "magenta", "yellow", "key",
													  "red",  "green", "blue",	  "custom"};
inline constexpr int kStampSeparationCount = 9;

inline const char* stampSeparationId(int separation) {
	if (separation < 0 || separation >= kStampSeparationCount) {
		return kStampSeparationIds[0];
	}
	return kStampSeparationIds[separation];
}

inline int stampSeparationFromId(const std::string& id) {
	for (int i = 0; i < kStampSeparationCount; ++i) {
		if (id == kStampSeparationIds[i]) {
			return i;
		}
	}
	return static_cast<int>(StampSeparation::Grey);
}

/**
 * @brief Resize / filter / process before StampGrid maps to gradation.
 * @details Cell pitch comes from the tool die when `useToolStampSize` is set.
 * Separation picks an ink plate from a colour source; Grey leaves the
 * greyscale working raster alone. Tone filters (contrast / black / white /
 * invert / dither) are the ink-matching controls after separation.
 * A load stops at its lightest artwork stamp. Empty steps before that stamp
 * follow `leftoverMode` (excess zone, redistribute, pattern, or secondary
 * plate). A darker recipe with no cell is not required. Lighter stamps are
 * left alone. Leftover ink after the lightest artwork stamp is not dumped
 * before reload.
 */
struct StampProcessSettings {
	int dither = static_cast<int>(StampDither::FloydSteinberg);
	bool invert = false;
	float contrast = 1.f;	///< 1 = linear; >1 expands midtones
	float blackPoint = 0.f; ///< brightness 0..1 crushed to black
	float whitePoint = 1.f; ///< brightness 0..1 crushed to white
	bool useToolStampSize = true;
	float cellWMm = 10.f;
	float cellHMm = 10.f;
	float skipWhite = 0.92f; ///< brightness above this → no stamp
	/// Bed workzone id for production gap burns and calibration prefix burns
	/// (overstamp / gradient sheets). Empty = skip those presses (unless
	/// redistributed onto the heaviest stamps).
	std::string excessZoneId = "stamp_excess";
	/// Where gap burns land (`StampLeftoverMode`).
	int leftoverMode = static_cast<int>(StampLeftoverMode::ExcessZone);
	/// Geometric fill order when `leftoverMode` is Pattern.
	int excessPattern = static_cast<int>(StampExcessPattern::Nearest);
	/// Ink plate from a colour source (`Grey` = keep greyscale raster).
	int separation = static_cast<int>(StampSeparation::Grey);
	/// Custom-ink preview colour (sRGB 0-1). Used when separation is CustomInk.
	glm::vec3 inkRgb{0.f, 0.f, 0.f};
	/// Ink gain for separation (matches `color::separateCmyk` strength).
	float inkStrength = 1.f;

	bool redistributeLeftovers() const {
		return leftoverMode == static_cast<int>(StampLeftoverMode::Redistribute);
	}
};

/**
 * @brief Per-layer finder selection + settings bag - data only.
 * @details Holds tuning for every finder type so switching does not lose fields.
 * Algorithms live in rigPlotFinders. `presetName` tracks the last loaded/saved
 * host finder preset stem under user/settings/finders/.
 */
struct CFinderSettings {
	std::string presetName;
	int brushIndex = 0;
	PlotFinderType plotFinderType = PlotFinderType::ParallelHatch;

	ParallelHatchSettings parallelHatch;
	SketchLinesSettings sketchLines;
	CrossHatchSettings crossHatch;
	GridFinderSettings gridFinder;
	PotraceSettings potrace;
	ContourSettings contours;
	StipplingSettings stippling;
	SketchCurvesSettings sketchCurves;
	SketchFlowFieldSettings sketchFlowField;
	StreamlineHatchSettings streamlineHatch;
	AdaptiveHatchSettings adaptiveHatch;
	SpiralSettings spiral;
	ArchimedeanSpiralSettings archimedeanSpiral;
	LogarithmicSpiralSettings logarithmicSpiral;
	AdaptiveSpiralSettings adaptiveSpiral;
	SketchSobelEdgesSettings sketchSobelEdges;
	VoronoiStipplingSettings voronoiStippling;
	MazeFinderSettings mazeFinder;
	VoronoiFillSettings voronoiFill;
	CompositeFinderSettings compositeFinder;
	PaintStrokesSettings paintStrokes;
	CurveFitSettings curveFit;
	StampProcessSettings stampProcess;

	std::vector<sProp> GetProperties() {
		return {{0, "Preset Name", EPT_STRING, &presetName},
				{1, "Brush Index", EPT_INT, &brushIndex},
				{2, "Hatch Angle", EPT_FLOAT, &parallelHatch.angle},
				{3, "Hatch Spacing", EPT_FLOAT, &parallelHatch.lineSpacing},
				{4, "Hatch Min Bright", EPT_FLOAT, &parallelHatch.minBrightness}};
	}
};

} // namespace ecs
} // namespace rigkit
