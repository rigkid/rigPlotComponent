#include "FinderSettingsIo.h"

namespace rigkit {
namespace plot {
namespace {

ecs::PlotFinderType clampFinderType(int raw) {
	constexpr int kMax = static_cast<int>(ecs::PlotFinderType::StampGrid);
	if (raw < 0 || raw > kMax) {
		return ecs::PlotFinderType::ParallelHatch;
	}
	return static_cast<ecs::PlotFinderType>(raw);
}

} // namespace

void finderSettingsToJson(const ecs::CFinderSettings& s, json& j) {
	j["presetName"] = s.presetName;
	j["brushIndex"] = s.brushIndex;
	j["plotFinderType"] = static_cast<int>(s.plotFinderType);
	j["parallelHatch"] = {{"angle", s.parallelHatch.angle},
						  {"lineSpacing", s.parallelHatch.lineSpacing},
						  {"minBrightness", s.parallelHatch.minBrightness}};
	j["sketchLines"] = {{"lineMinLength", s.sketchLines.lineMinLength},
						{"lineMaxLength", s.sketchLines.lineMaxLength},
						{"angleTests", s.sketchLines.angleTests},
						{"lineDensity", s.sketchLines.lineDensity},
						{"eraseMin", s.sketchLines.eraseMin},
						{"eraseMax", s.sketchLines.eraseMax},
						{"squiggleMin", s.sketchLines.squiggleMin},
						{"squiggleMax", s.sketchLines.squiggleMax},
						{"shouldLiftPen", s.sketchLines.shouldLiftPen},
						{"plotResolution", s.sketchLines.plotResolution}};
	j["crossHatch"] = {{"angle1", s.crossHatch.angle1},
					   {"angle2", s.crossHatch.angle2},
					   {"useSecondary", s.crossHatch.useSecondary},
					   {"lineSpacing", s.crossHatch.lineSpacing},
					   {"minBrightness", s.crossHatch.minBrightness}};
	j["gridFinder"] = {{"lineSpacing", s.gridFinder.lineSpacing},
					   {"minBrightness", s.gridFinder.minBrightness},
					   {"drawHorizontal", s.gridFinder.drawHorizontal},
					   {"drawVertical", s.gridFinder.drawVertical}};
	j["potrace"] = {{"thresholdMin", s.potrace.thresholdMin},
					{"thresholdMax", s.potrace.thresholdMax},
					{"invert", s.potrace.invert},
					{"turdsize", s.potrace.turdsize},
					{"alphamax", s.potrace.alphamax},
					{"opticurve", s.potrace.opticurve},
					{"opttolerance", s.potrace.opttolerance},
					{"curveResolution", s.potrace.curveResolution},
					{"traceHoles", s.potrace.traceHoles},
					{"traceScale", s.potrace.traceScale},
					{"outputPolylines", s.potrace.outputPolylines}};
	j["contours"] = {{"cannyLow", s.contours.cannyLow},
					 {"cannyHigh", s.contours.cannyHigh},
					 {"minContourLen", s.contours.minContourLen}};
	j["stippling"] = {{"dotSpacingMin", s.stippling.dotSpacingMin},
					  {"dotSpacingMax", s.stippling.dotSpacingMax},
					  {"dotRadius", s.stippling.dotRadius},
					  {"iterations", s.stippling.iterations}};
	j["sketchCurves"] = {{"lineMinLength", s.sketchCurves.lineMinLength},
						 {"lineMaxLength", s.sketchCurves.lineMaxLength},
						 {"angleTests", s.sketchCurves.angleTests},
						 {"lineDensity", s.sketchCurves.lineDensity},
						 {"eraseMin", s.sketchCurves.eraseMin},
						 {"eraseMax", s.sketchCurves.eraseMax},
						 {"squiggleMin", s.sketchCurves.squiggleMin},
						 {"squiggleMax", s.sketchCurves.squiggleMax},
						 {"shouldLiftPen", s.sketchCurves.shouldLiftPen},
						 {"curviness", s.sketchCurves.curviness}};
	j["sketchFlowField"] = {{"lineDensity", s.sketchFlowField.lineDensity},
							{"stepSizeMm", s.sketchFlowField.stepSizeMm},
							{"lineMinLength", s.sketchFlowField.lineMinLength},
							{"lineMaxLength", s.sketchFlowField.lineMaxLength},
							{"shouldLiftPen", s.sketchFlowField.shouldLiftPen},
							{"eraseMin", s.sketchFlowField.eraseMin},
							{"eraseMax", s.sketchFlowField.eraseMax},
							{"followGradient", s.sketchFlowField.followGradient}};
	j["streamlineHatch"] = {{"seedSpacing", s.streamlineHatch.seedSpacing},
							{"stepSizeMm", s.streamlineHatch.stepSizeMm},
							{"lineMinLength", s.streamlineHatch.lineMinLength},
							{"lineMaxLength", s.streamlineHatch.lineMaxLength},
							{"followGradient", s.streamlineHatch.followGradient},
							{"minBrightness", s.streamlineHatch.minBrightness}};
	j["adaptiveHatch"] = {{"angle", s.adaptiveHatch.angle},
						  {"minSpacing", s.adaptiveHatch.minSpacing},
						  {"maxSpacing", s.adaptiveHatch.maxSpacing},
						  {"brightnessCurve", s.adaptiveHatch.brightnessCurve},
						  {"minBrightness", s.adaptiveHatch.minBrightness}};
	j["spiral"] = {{"ringSpacing", s.spiral.ringSpacing}, {"amplitude", s.spiral.amplitude},
				   {"velocity", s.spiral.velocity},		  {"centreX", s.spiral.centreX},
				   {"centreY", s.spiral.centreY},		  {"spiralSize", s.spiral.spiralSize},
				   {"ignoreWhite", s.spiral.ignoreWhite}};
	j["archimedeanSpiral"] = {{"ringSpacing", s.archimedeanSpiral.ringSpacing},
							  {"centreX", s.archimedeanSpiral.centreX},
							  {"centreY", s.archimedeanSpiral.centreY},
							  {"spiralSize", s.archimedeanSpiral.spiralSize},
							  {"angleStep", s.archimedeanSpiral.angleStep},
							  {"ignoreWhite", s.archimedeanSpiral.ignoreWhite}};
	j["logarithmicSpiral"] = {{"growthRate", s.logarithmicSpiral.growthRate},
							  {"startRadius", s.logarithmicSpiral.startRadius},
							  {"centreX", s.logarithmicSpiral.centreX},
							  {"centreY", s.logarithmicSpiral.centreY},
							  {"spiralSize", s.logarithmicSpiral.spiralSize},
							  {"angleStep", s.logarithmicSpiral.angleStep},
							  {"ignoreWhite", s.logarithmicSpiral.ignoreWhite}};
	j["adaptiveSpiral"] = {{"ringSpacing", s.adaptiveSpiral.ringSpacing},
						   {"centreX", s.adaptiveSpiral.centreX},
						   {"centreY", s.adaptiveSpiral.centreY},
						   {"spiralSize", s.adaptiveSpiral.spiralSize},
						   {"minAngleStep", s.adaptiveSpiral.minAngleStep},
						   {"maxAngleStep", s.adaptiveSpiral.maxAngleStep},
						   {"brightnessCurve", s.adaptiveSpiral.brightnessCurve},
						   {"ignoreWhite", s.adaptiveSpiral.ignoreWhite}};
	j["sketchSobelEdges"] = {{"cannyLow", s.sketchSobelEdges.cannyLow},
							 {"cannyHigh", s.sketchSobelEdges.cannyHigh},
							 {"hatchLength", s.sketchSobelEdges.hatchLength},
							 {"hatchSpacing", s.sketchSobelEdges.hatchSpacing},
							 {"hatchLayers", s.sketchSobelEdges.hatchLayers},
							 {"minEdgeMm", s.sketchSobelEdges.minEdgeMm}};
	j["voronoiStippling"] = {{"maxSites", s.voronoiStippling.maxSites},
							 {"iterations", s.voronoiStippling.iterations},
							 {"workSize", s.voronoiStippling.workSize},
							 {"dotRadius", s.voronoiStippling.dotRadius},
							 {"minBrightness", s.voronoiStippling.minBrightness}};
	j["mazeFinder"] = {{"cellSizeMm", s.mazeFinder.cellSizeMm},
					   {"minBrightness", s.mazeFinder.minBrightness},
					   {"seed", s.mazeFinder.seed}};
	j["voronoiFill"] = {{"numSites", s.voronoiFill.numSites},
						{"hatchSpacing", s.voronoiFill.hatchSpacing},
						{"hatchAngle", s.voronoiFill.hatchAngle},
						{"minBrightness", s.voronoiFill.minBrightness},
						{"workSize", s.voronoiFill.workSize}};
	j["compositeFinder"] = {{"darkFinder", static_cast<int>(s.compositeFinder.darkFinder)},
							{"midFinder", static_cast<int>(s.compositeFinder.midFinder)},
							{"brightFinder", static_cast<int>(s.compositeFinder.brightFinder)},
							{"darkMaxBrightness", s.compositeFinder.darkMaxBrightness},
							{"midMaxBrightness", s.compositeFinder.midMaxBrightness},
							{"useMidRegion", s.compositeFinder.useMidRegion},
							{"useBrightRegion", s.compositeFinder.useBrightRegion}};
	j["paintStrokes"] = {{"brushWidthMm", s.paintStrokes.brushWidthMm},
						 {"strokeLenMin", s.paintStrokes.strokeLenMin},
						 {"strokeLenMax", s.paintStrokes.strokeLenMax},
						 {"angleJitterDeg", s.paintStrokes.angleJitterDeg},
						 {"direction", s.paintStrokes.direction},
						 {"fixedAngleDeg", s.paintStrokes.fixedAngleDeg},
						 {"overlap", s.paintStrokes.overlap},
						 {"orientation", s.paintStrokes.orientation}};
	j["curveFit"] = {{"threshold", s.curveFit.threshold},
					 {"invert", s.curveFit.invert},
					 {"despeckleArea", s.curveFit.despeckleArea},
					 {"simplifyTolerance", s.curveFit.simplifyTolerance},
					 {"fitError", s.curveFit.fitError},
					 {"cornerAngleDeg", s.curveFit.cornerAngleDeg},
					 {"handleMode", s.curveFit.handleMode}};
	j["stampProcess"] = {
		{"dither", s.stampProcess.dither},
		{"invert", s.stampProcess.invert},
		{"contrast", s.stampProcess.contrast},
		{"blackPoint", s.stampProcess.blackPoint},
		{"whitePoint", s.stampProcess.whitePoint},
		{"useToolStampSize", s.stampProcess.useToolStampSize},
		{"cellWMm", s.stampProcess.cellWMm},
		{"cellHMm", s.stampProcess.cellHMm},
		{"skipWhite", s.stampProcess.skipWhite},
		{"excessZoneId", s.stampProcess.excessZoneId},
		{"leftoverMode", s.stampProcess.leftoverMode},
		{"excessPattern", s.stampProcess.excessPattern},
		{"separation", ecs::stampSeparationId(s.stampProcess.separation)},
		{"inkRgb", {s.stampProcess.inkRgb.x, s.stampProcess.inkRgb.y, s.stampProcess.inkRgb.z}},
		{"inkStrength", s.stampProcess.inkStrength}};
}

void finderSettingsFromJson(const json& j, ecs::CFinderSettings& s) {
	s.presetName = j.value("presetName", s.presetName);
	s.brushIndex = j.value("brushIndex", s.brushIndex);
	s.plotFinderType =
		clampFinderType(j.value("plotFinderType", static_cast<int>(s.plotFinderType)));
	if (j.contains("parallelHatch")) {
		const auto& p = j["parallelHatch"];
		s.parallelHatch.angle = p.value("angle", s.parallelHatch.angle);
		s.parallelHatch.lineSpacing = p.value("lineSpacing", s.parallelHatch.lineSpacing);
		s.parallelHatch.minBrightness = p.value("minBrightness", s.parallelHatch.minBrightness);
	}
	if (j.contains("sketchLines")) {
		const auto& p = j["sketchLines"];
		s.sketchLines.lineMinLength = p.value("lineMinLength", s.sketchLines.lineMinLength);
		s.sketchLines.lineMaxLength = p.value("lineMaxLength", s.sketchLines.lineMaxLength);
		s.sketchLines.angleTests = p.value("angleTests", s.sketchLines.angleTests);
		s.sketchLines.lineDensity = p.value("lineDensity", s.sketchLines.lineDensity);
		s.sketchLines.eraseMin = p.value("eraseMin", s.sketchLines.eraseMin);
		s.sketchLines.eraseMax = p.value("eraseMax", s.sketchLines.eraseMax);
		s.sketchLines.squiggleMin = p.value("squiggleMin", s.sketchLines.squiggleMin);
		s.sketchLines.squiggleMax = p.value("squiggleMax", s.sketchLines.squiggleMax);
		s.sketchLines.shouldLiftPen = p.value("shouldLiftPen", s.sketchLines.shouldLiftPen);
		s.sketchLines.plotResolution = p.value("plotResolution", s.sketchLines.plotResolution);
	}
	if (j.contains("crossHatch")) {
		const auto& p = j["crossHatch"];
		s.crossHatch.angle1 = p.value("angle1", s.crossHatch.angle1);
		s.crossHatch.angle2 = p.value("angle2", s.crossHatch.angle2);
		s.crossHatch.useSecondary = p.value("useSecondary", s.crossHatch.useSecondary);
		s.crossHatch.lineSpacing = p.value("lineSpacing", s.crossHatch.lineSpacing);
		s.crossHatch.minBrightness = p.value("minBrightness", s.crossHatch.minBrightness);
	}
	if (j.contains("gridFinder")) {
		const auto& p = j["gridFinder"];
		s.gridFinder.lineSpacing = p.value("lineSpacing", s.gridFinder.lineSpacing);
		s.gridFinder.minBrightness = p.value("minBrightness", s.gridFinder.minBrightness);
		s.gridFinder.drawHorizontal = p.value("drawHorizontal", s.gridFinder.drawHorizontal);
		s.gridFinder.drawVertical = p.value("drawVertical", s.gridFinder.drawVertical);
	}
	if (j.contains("potrace")) {
		const auto& p = j["potrace"];
		s.potrace.thresholdMin = p.value("thresholdMin", s.potrace.thresholdMin);
		s.potrace.thresholdMax = p.value("thresholdMax", s.potrace.thresholdMax);
		s.potrace.invert = p.value("invert", s.potrace.invert);
		s.potrace.turdsize = p.value("turdsize", s.potrace.turdsize);
		s.potrace.alphamax = p.value("alphamax", s.potrace.alphamax);
		s.potrace.opticurve = p.value("opticurve", s.potrace.opticurve);
		s.potrace.opttolerance = p.value("opttolerance", s.potrace.opttolerance);
		s.potrace.curveResolution = p.value("curveResolution", s.potrace.curveResolution);
		s.potrace.traceHoles = p.value("traceHoles", s.potrace.traceHoles);
		s.potrace.traceScale = p.value("traceScale", s.potrace.traceScale);
		s.potrace.outputPolylines = p.value("outputPolylines", s.potrace.outputPolylines);
	}
	if (j.contains("contours")) {
		const auto& p = j["contours"];
		s.contours.cannyLow = p.value("cannyLow", s.contours.cannyLow);
		s.contours.cannyHigh = p.value("cannyHigh", s.contours.cannyHigh);
		s.contours.minContourLen = p.value("minContourLen", s.contours.minContourLen);
	}
	if (j.contains("stippling")) {
		const auto& p = j["stippling"];
		s.stippling.dotSpacingMin = p.value("dotSpacingMin", s.stippling.dotSpacingMin);
		s.stippling.dotSpacingMax = p.value("dotSpacingMax", s.stippling.dotSpacingMax);
		s.stippling.dotRadius = p.value("dotRadius", s.stippling.dotRadius);
		s.stippling.iterations = p.value("iterations", s.stippling.iterations);
	}
	if (j.contains("sketchCurves")) {
		const auto& p = j["sketchCurves"];
		s.sketchCurves.lineMinLength = p.value("lineMinLength", s.sketchCurves.lineMinLength);
		s.sketchCurves.lineMaxLength = p.value("lineMaxLength", s.sketchCurves.lineMaxLength);
		s.sketchCurves.angleTests = p.value("angleTests", s.sketchCurves.angleTests);
		s.sketchCurves.lineDensity = p.value("lineDensity", s.sketchCurves.lineDensity);
		s.sketchCurves.eraseMin = p.value("eraseMin", s.sketchCurves.eraseMin);
		s.sketchCurves.eraseMax = p.value("eraseMax", s.sketchCurves.eraseMax);
		s.sketchCurves.squiggleMin = p.value("squiggleMin", s.sketchCurves.squiggleMin);
		s.sketchCurves.squiggleMax = p.value("squiggleMax", s.sketchCurves.squiggleMax);
		s.sketchCurves.shouldLiftPen = p.value("shouldLiftPen", s.sketchCurves.shouldLiftPen);
		s.sketchCurves.curviness = p.value("curviness", s.sketchCurves.curviness);
	}
	if (j.contains("sketchFlowField")) {
		const auto& p = j["sketchFlowField"];
		s.sketchFlowField.lineDensity = p.value("lineDensity", s.sketchFlowField.lineDensity);
		s.sketchFlowField.stepSizeMm = p.value("stepSizeMm", s.sketchFlowField.stepSizeMm);
		s.sketchFlowField.lineMinLength = p.value("lineMinLength", s.sketchFlowField.lineMinLength);
		s.sketchFlowField.lineMaxLength = p.value("lineMaxLength", s.sketchFlowField.lineMaxLength);
		s.sketchFlowField.shouldLiftPen = p.value("shouldLiftPen", s.sketchFlowField.shouldLiftPen);
		s.sketchFlowField.eraseMin = p.value("eraseMin", s.sketchFlowField.eraseMin);
		s.sketchFlowField.eraseMax = p.value("eraseMax", s.sketchFlowField.eraseMax);
		s.sketchFlowField.followGradient =
			p.value("followGradient", s.sketchFlowField.followGradient);
	}
	if (j.contains("streamlineHatch")) {
		const auto& p = j["streamlineHatch"];
		s.streamlineHatch.seedSpacing = p.value("seedSpacing", s.streamlineHatch.seedSpacing);
		s.streamlineHatch.stepSizeMm = p.value("stepSizeMm", s.streamlineHatch.stepSizeMm);
		s.streamlineHatch.lineMinLength = p.value("lineMinLength", s.streamlineHatch.lineMinLength);
		s.streamlineHatch.lineMaxLength = p.value("lineMaxLength", s.streamlineHatch.lineMaxLength);
		s.streamlineHatch.followGradient =
			p.value("followGradient", s.streamlineHatch.followGradient);
		s.streamlineHatch.minBrightness = p.value("minBrightness", s.streamlineHatch.minBrightness);
	}
	if (j.contains("adaptiveHatch")) {
		const auto& p = j["adaptiveHatch"];
		s.adaptiveHatch.angle = p.value("angle", s.adaptiveHatch.angle);
		s.adaptiveHatch.minSpacing = p.value("minSpacing", s.adaptiveHatch.minSpacing);
		s.adaptiveHatch.maxSpacing = p.value("maxSpacing", s.adaptiveHatch.maxSpacing);
		s.adaptiveHatch.brightnessCurve =
			p.value("brightnessCurve", s.adaptiveHatch.brightnessCurve);
		s.adaptiveHatch.minBrightness = p.value("minBrightness", s.adaptiveHatch.minBrightness);
	}
	if (j.contains("spiral")) {
		const auto& p = j["spiral"];
		s.spiral.ringSpacing = p.value("ringSpacing", s.spiral.ringSpacing);
		s.spiral.amplitude = p.value("amplitude", s.spiral.amplitude);
		s.spiral.velocity = p.value("velocity", s.spiral.velocity);
		s.spiral.centreX = p.value("centreX", s.spiral.centreX);
		s.spiral.centreY = p.value("centreY", s.spiral.centreY);
		s.spiral.spiralSize = p.value("spiralSize", s.spiral.spiralSize);
		s.spiral.ignoreWhite = p.value("ignoreWhite", s.spiral.ignoreWhite);
	}
	if (j.contains("archimedeanSpiral")) {
		const auto& p = j["archimedeanSpiral"];
		s.archimedeanSpiral.ringSpacing = p.value("ringSpacing", s.archimedeanSpiral.ringSpacing);
		s.archimedeanSpiral.centreX = p.value("centreX", s.archimedeanSpiral.centreX);
		s.archimedeanSpiral.centreY = p.value("centreY", s.archimedeanSpiral.centreY);
		s.archimedeanSpiral.spiralSize = p.value("spiralSize", s.archimedeanSpiral.spiralSize);
		s.archimedeanSpiral.angleStep = p.value("angleStep", s.archimedeanSpiral.angleStep);
		s.archimedeanSpiral.ignoreWhite = p.value("ignoreWhite", s.archimedeanSpiral.ignoreWhite);
	}
	if (j.contains("logarithmicSpiral")) {
		const auto& p = j["logarithmicSpiral"];
		s.logarithmicSpiral.growthRate = p.value("growthRate", s.logarithmicSpiral.growthRate);
		s.logarithmicSpiral.startRadius = p.value("startRadius", s.logarithmicSpiral.startRadius);
		s.logarithmicSpiral.centreX = p.value("centreX", s.logarithmicSpiral.centreX);
		s.logarithmicSpiral.centreY = p.value("centreY", s.logarithmicSpiral.centreY);
		s.logarithmicSpiral.spiralSize = p.value("spiralSize", s.logarithmicSpiral.spiralSize);
		s.logarithmicSpiral.angleStep = p.value("angleStep", s.logarithmicSpiral.angleStep);
		s.logarithmicSpiral.ignoreWhite = p.value("ignoreWhite", s.logarithmicSpiral.ignoreWhite);
	}
	if (j.contains("adaptiveSpiral")) {
		const auto& p = j["adaptiveSpiral"];
		s.adaptiveSpiral.ringSpacing = p.value("ringSpacing", s.adaptiveSpiral.ringSpacing);
		s.adaptiveSpiral.centreX = p.value("centreX", s.adaptiveSpiral.centreX);
		s.adaptiveSpiral.centreY = p.value("centreY", s.adaptiveSpiral.centreY);
		s.adaptiveSpiral.spiralSize = p.value("spiralSize", s.adaptiveSpiral.spiralSize);
		s.adaptiveSpiral.minAngleStep = p.value("minAngleStep", s.adaptiveSpiral.minAngleStep);
		s.adaptiveSpiral.maxAngleStep = p.value("maxAngleStep", s.adaptiveSpiral.maxAngleStep);
		s.adaptiveSpiral.brightnessCurve =
			p.value("brightnessCurve", s.adaptiveSpiral.brightnessCurve);
		s.adaptiveSpiral.ignoreWhite = p.value("ignoreWhite", s.adaptiveSpiral.ignoreWhite);
	}
	if (j.contains("sketchSobelEdges")) {
		const auto& p = j["sketchSobelEdges"];
		s.sketchSobelEdges.cannyLow = p.value("cannyLow", s.sketchSobelEdges.cannyLow);
		s.sketchSobelEdges.cannyHigh = p.value("cannyHigh", s.sketchSobelEdges.cannyHigh);
		s.sketchSobelEdges.hatchLength = p.value("hatchLength", s.sketchSobelEdges.hatchLength);
		s.sketchSobelEdges.hatchSpacing = p.value("hatchSpacing", s.sketchSobelEdges.hatchSpacing);
		s.sketchSobelEdges.hatchLayers = p.value("hatchLayers", s.sketchSobelEdges.hatchLayers);
		s.sketchSobelEdges.minEdgeMm = p.value("minEdgeMm", s.sketchSobelEdges.minEdgeMm);
	}
	if (j.contains("voronoiStippling")) {
		const auto& p = j["voronoiStippling"];
		s.voronoiStippling.maxSites = p.value("maxSites", s.voronoiStippling.maxSites);
		s.voronoiStippling.iterations = p.value("iterations", s.voronoiStippling.iterations);
		s.voronoiStippling.workSize = p.value("workSize", s.voronoiStippling.workSize);
		s.voronoiStippling.dotRadius = p.value("dotRadius", s.voronoiStippling.dotRadius);
		s.voronoiStippling.minBrightness =
			p.value("minBrightness", s.voronoiStippling.minBrightness);
	}
	if (j.contains("mazeFinder")) {
		const auto& p = j["mazeFinder"];
		s.mazeFinder.cellSizeMm = p.value("cellSizeMm", s.mazeFinder.cellSizeMm);
		s.mazeFinder.minBrightness = p.value("minBrightness", s.mazeFinder.minBrightness);
		s.mazeFinder.seed = p.value("seed", s.mazeFinder.seed);
	}
	if (j.contains("voronoiFill")) {
		const auto& p = j["voronoiFill"];
		s.voronoiFill.numSites = p.value("numSites", s.voronoiFill.numSites);
		s.voronoiFill.hatchSpacing = p.value("hatchSpacing", s.voronoiFill.hatchSpacing);
		s.voronoiFill.hatchAngle = p.value("hatchAngle", s.voronoiFill.hatchAngle);
		s.voronoiFill.minBrightness = p.value("minBrightness", s.voronoiFill.minBrightness);
		s.voronoiFill.workSize = p.value("workSize", s.voronoiFill.workSize);
	}
	if (j.contains("compositeFinder")) {
		const auto& p = j["compositeFinder"];
		s.compositeFinder.darkFinder =
			clampFinderType(p.value("darkFinder", static_cast<int>(s.compositeFinder.darkFinder)));
		s.compositeFinder.midFinder =
			clampFinderType(p.value("midFinder", static_cast<int>(s.compositeFinder.midFinder)));
		s.compositeFinder.brightFinder = clampFinderType(
			p.value("brightFinder", static_cast<int>(s.compositeFinder.brightFinder)));
		s.compositeFinder.darkMaxBrightness =
			p.value("darkMaxBrightness", s.compositeFinder.darkMaxBrightness);
		s.compositeFinder.midMaxBrightness =
			p.value("midMaxBrightness", s.compositeFinder.midMaxBrightness);
		s.compositeFinder.useMidRegion = p.value("useMidRegion", s.compositeFinder.useMidRegion);
		s.compositeFinder.useBrightRegion =
			p.value("useBrightRegion", s.compositeFinder.useBrightRegion);
	}
	if (j.contains("paintStrokes")) {
		const auto& p = j["paintStrokes"];
		s.paintStrokes.brushWidthMm = p.value("brushWidthMm", s.paintStrokes.brushWidthMm);
		s.paintStrokes.strokeLenMin = p.value("strokeLenMin", s.paintStrokes.strokeLenMin);
		s.paintStrokes.strokeLenMax = p.value("strokeLenMax", s.paintStrokes.strokeLenMax);
		s.paintStrokes.angleJitterDeg = p.value("angleJitterDeg", s.paintStrokes.angleJitterDeg);
		s.paintStrokes.direction = p.value("direction", s.paintStrokes.direction);
		s.paintStrokes.fixedAngleDeg = p.value("fixedAngleDeg", s.paintStrokes.fixedAngleDeg);
		s.paintStrokes.overlap = p.value("overlap", s.paintStrokes.overlap);
		s.paintStrokes.orientation = p.value("orientation", s.paintStrokes.orientation);
	}
	if (j.contains("curveFit")) {
		const auto& p = j["curveFit"];
		s.curveFit.threshold = p.value("threshold", s.curveFit.threshold);
		s.curveFit.invert = p.value("invert", s.curveFit.invert);
		s.curveFit.despeckleArea = p.value("despeckleArea", s.curveFit.despeckleArea);
		s.curveFit.simplifyTolerance = p.value("simplifyTolerance", s.curveFit.simplifyTolerance);
		s.curveFit.fitError = p.value("fitError", s.curveFit.fitError);
		s.curveFit.cornerAngleDeg = p.value("cornerAngleDeg", s.curveFit.cornerAngleDeg);
		s.curveFit.handleMode = p.value("handleMode", s.curveFit.handleMode);
	}
	if (j.contains("stampProcess")) {
		const auto& p = j["stampProcess"];
		s.stampProcess.dither = p.value("dither", s.stampProcess.dither);
		s.stampProcess.invert = p.value("invert", s.stampProcess.invert);
		s.stampProcess.contrast = p.value("contrast", s.stampProcess.contrast);
		s.stampProcess.blackPoint = p.value("blackPoint", s.stampProcess.blackPoint);
		s.stampProcess.whitePoint = p.value("whitePoint", s.stampProcess.whitePoint);
		s.stampProcess.useToolStampSize =
			p.value("useToolStampSize", s.stampProcess.useToolStampSize);
		s.stampProcess.cellWMm = p.value("cellWMm", s.stampProcess.cellWMm);
		s.stampProcess.cellHMm = p.value("cellHMm", s.stampProcess.cellHMm);
		s.stampProcess.skipWhite = p.value("skipWhite", s.stampProcess.skipWhite);
		s.stampProcess.excessZoneId = p.value("excessZoneId", s.stampProcess.excessZoneId);
		if (p.contains("leftoverMode")) {
			s.stampProcess.leftoverMode = p.value("leftoverMode", s.stampProcess.leftoverMode);
		} else if (p.value("redistributeLeftovers", false)) {
			// Older presets stored a bool; map onto Redistribute.
			s.stampProcess.leftoverMode =
				static_cast<int>(ecs::StampLeftoverMode::Redistribute);
		}
		s.stampProcess.excessPattern = p.value("excessPattern", s.stampProcess.excessPattern);
		if (p.contains("separation")) {
			if (p["separation"].is_string()) {
				s.stampProcess.separation =
					ecs::stampSeparationFromId(p["separation"].get<std::string>());
			} else {
				s.stampProcess.separation = p.value("separation", s.stampProcess.separation);
			}
		}
		if (p.contains("inkRgb") && p["inkRgb"].is_array() && p["inkRgb"].size() >= 3) {
			s.stampProcess.inkRgb = {p["inkRgb"][0].get<float>(), p["inkRgb"][1].get<float>(),
									 p["inkRgb"][2].get<float>()};
		}
		s.stampProcess.inkStrength = p.value("inkStrength", s.stampProcess.inkStrength);
	}
}

} // namespace plot
} // namespace rigkit
