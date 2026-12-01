#include "ToolSettingsIo.h"
#include "core/TypeJson.h"

#include <algorithm>
#include <string>

namespace rigkit {
namespace plot {

void brushToJson(const ecs::CBrush& b, json& j) {
	j["shape"] = ecs::brushShapeId(b.shape);
	j["ferruleWidthMm"] = b.ferruleWidthMm;
	j["bristleLengthMm"] = b.bristleLengthMm;
	j["tipWidthMm"] = b.tipWidthMm;
	j["maxWidthMm"] = b.maxWidthMm;
	j["taperHeightMm"] = b.taperHeightMm;
	j["taperP1"] = {b.taperP1.x, b.taperP1.y};
	j["taperP2"] = {b.taperP2.x, b.taperP2.y};
	j["loadCapacityMm"] = b.loadCapacityMm;
	j["lagTipMm"] = b.lagTipMm;
	j["lagMaxMm"] = b.lagMaxMm;
	j["lagP1"] = {b.lagP1.x, b.lagP1.y};
	j["lagP2"] = {b.lagP2.x, b.lagP2.y};
	j["gapMaxMm"] = b.gapMaxMm;
}

void brushFromJson(const json& j, ecs::CBrush& b) {
	if (j.contains("shape") && j["shape"].is_string()) {
		b.shape = ecs::brushShapeFromId(j["shape"].get<std::string>());
	}
	b.ferruleWidthMm = j.value("ferruleWidthMm", b.ferruleWidthMm);
	b.bristleLengthMm = j.value("bristleLengthMm", b.bristleLengthMm);
	b.tipWidthMm = j.value("tipWidthMm", b.tipWidthMm);
	b.maxWidthMm = j.value("maxWidthMm", b.maxWidthMm);
	b.taperHeightMm = j.value("taperHeightMm", b.taperHeightMm);
	if (j.contains("taperP1") && j["taperP1"].is_array() && j["taperP1"].size() >= 2) {
		b.taperP1.x = j["taperP1"][0].get<float>();
		b.taperP1.y = j["taperP1"][1].get<float>();
	}
	if (j.contains("taperP2") && j["taperP2"].is_array() && j["taperP2"].size() >= 2) {
		b.taperP2.x = j["taperP2"][0].get<float>();
		b.taperP2.y = j["taperP2"][1].get<float>();
	}
	b.loadCapacityMm = j.value("loadCapacityMm", b.loadCapacityMm);
	b.lagTipMm = j.value("lagTipMm", b.lagTipMm);
	b.lagMaxMm = j.value("lagMaxMm", b.lagTipMm);
	if (j.contains("lagP1") && j["lagP1"].is_array() && j["lagP1"].size() >= 2) {
		b.lagP1.x = j["lagP1"][0].get<float>();
		b.lagP1.y = j["lagP1"][1].get<float>();
	}
	if (j.contains("lagP2") && j["lagP2"].is_array() && j["lagP2"].size() >= 2) {
		b.lagP2.x = j["lagP2"][0].get<float>();
		b.lagP2.y = j["lagP2"][1].get<float>();
	}
	b.gapMaxMm = j.value("gapMaxMm", b.gapMaxMm);
}

void stampToJson(const ecs::CStamp& s, json& j) {
	j["presetName"] = s.presetName;
	j["shape"] = ecs::stampShapeId(s.shape);
	j["widthMm"] = s.widthMm;
	j["heightMm"] = s.heightMm;
	json outline = json::array();
	for (const auto& p : s.outline) {
		outline.push_back({p.x, p.y});
	}
	j["outline"] = outline;
	json gradation = json::array();
	for (float v : s.gradation) {
		gradation.push_back(v);
	}
	j["gradation"] = gradation;
	// 1-based base-stamp numbers, as shown in the tool panel (Stamp 1 = first).
	json gradientMakeup = json::array();
	for (const auto& level : s.gradientMakeup) {
		json presses = json::array();
		for (const int step : level) {
			presses.push_back(step + 1);
		}
		gradientMakeup.push_back(presses);
	}
	j["gradientMakeup"] = gradientMakeup;
	j["pressureFullMm"] = s.pressureFullMm;
	j["pressureLightMm"] = s.pressureLightMm;
	json pressureMix = json::array();
	for (float v : s.pressureMix) {
		pressureMix.push_back(v);
	}
	j["pressureMix"] = pressureMix;
}

void stampFromJson(const json& j, ecs::CStamp& s) {
	s.presetName = j.value("presetName", s.presetName);
	if (j.contains("shape") && j["shape"].is_string()) {
		s.shape = ecs::stampShapeFromId(j["shape"].get<std::string>());
	}
	s.widthMm = j.value("widthMm", s.widthMm);
	s.heightMm = j.value("heightMm", s.heightMm);
	if (j.contains("outline") && j["outline"].is_array()) {
		s.outline.clear();
		for (const auto& pt : j["outline"]) {
			if (pt.is_array() && pt.size() >= 2) {
				s.outline.push_back({pt[0].get<float>(), pt[1].get<float>()});
			}
		}
		if (s.outline.empty()) {
			s.outline = ecs::defaultStampOutline();
		}
	}
	if (j.contains("gradation") && j["gradation"].is_array()) {
		s.gradation.clear();
		for (const auto& v : j["gradation"]) {
			if (v.is_number()) {
				s.gradation.push_back(std::clamp(v.get<float>(), 0.f, 1.f));
			}
		}
		if (s.gradation.empty()) {
			s.gradation = ecs::defaultStampGradation();
		}
	}
	if (j.contains("gradientMakeup") && j["gradientMakeup"].is_array()) {
		s.gradientMakeup.clear();
		const int bases = static_cast<int>(s.gradation.size());
		for (const auto& level : j["gradientMakeup"]) {
			if (!level.is_array()) {
				continue;
			}
			std::vector<int> presses;
			for (const auto& v : level) {
				if (v.is_number()) {
					const int step = v.get<int>() - 1; // JSON is 1-based.
					if (step >= 0 && step < bases) {
						presses.push_back(step);
					}
				}
			}
			if (!presses.empty()) {
				s.gradientMakeup.push_back(std::move(presses));
			}
		}
		if (s.gradientMakeup.empty()) {
			s.gradientMakeup = ecs::defaultStampGradientMakeup();
		}
	}
	// Full is signed (negative = plunge). Max offset is abs lift; ≥ Full.
	s.pressureFullMm = j.value("pressureFullMm", s.pressureFullMm);
	s.pressureLightMm = std::abs(j.value("pressureLightMm", s.pressureLightMm));
	if (s.pressureLightMm < s.pressureFullMm) {
		s.pressureLightMm = s.pressureFullMm;
	}
	if (j.contains("pressureMix") && j["pressureMix"].is_array()) {
		s.pressureMix.clear();
		for (const auto& v : j["pressureMix"]) {
			if (v.is_number()) {
				s.pressureMix.push_back(std::clamp(v.get<float>(), 0.f, 1.f));
			}
		}
	}
}

void knifeToJson(const ecs::CKnife& k, json& j) {
	j["kerfMm"] = k.kerfMm;
	j["offsetMm"] = k.offsetMm;
	j["angleDeg"] = k.angleDeg;
}

void knifeFromJson(const json& j, ecs::CKnife& k) {
	k.kerfMm = j.value("kerfMm", k.kerfMm);
	k.offsetMm = j.value("offsetMm", k.offsetMm);
	k.angleDeg = j.value("angleDeg", k.angleDeg);
}

void toolSettingsToJson(const ecs::CToolSettings& t, json& j) {
	j["presetName"] = t.presetName;
	j["color"] = colorToJson(t.color);
	j["profileKind"] = ecs::toolProfileKindId(t.profileKind);
	j["toolDownZ"] = t.toolDownZ;
	j["toolUpZ"] = t.toolUpZ;
	j["drawSpeed"] = t.drawSpeed;
	j["travelSpeed"] = t.travelSpeed;
	j["extrudeSpeedMmS"] = t.extrudeSpeedMmS;
	j["extrudeMode"] = ecs::extrudeModeId(t.extrudeMode);
	j["extrudeAxis"] = ecs::extrudeAxisId(t.extrudeAxis);
	j["axisMaxMmS"] = t.axisMaxMmS;
	j["kickstartMm"] = t.kickstartMm;
	j["retractStartMm"] = t.retractStartMm;
	j["retractFinishMm"] = t.retractFinishMm;
	j["retractMm"] = t.retractMm;
	j["primeMode"] = ecs::primeModeId(t.primeMode);
	j["primeMm"] = t.primeMm;
	j["cornerFromDeg"] = t.cornerFromDeg;
	j["cornerToDeg"] = t.cornerToDeg;
	j["cornerExtrudeMmS"] = t.cornerExtrudeMmS;
	j["cornerDistanceMm"] = t.cornerDistanceMm;
	j["cornerEnabled"] = t.cornerEnabled;
	j["slowTravels"] = t.slowTravels;
	j["visibleLayersOnly"] = t.visibleLayersOnly;
	j["strokeDropMm"] = t.strokeDropMm;
	j["strokeDropDistanceMm"] = t.strokeDropDistanceMm;
	j["toolContactZ"] = t.toolContactZ;
	json brush;
	brushToJson(t.brush, brush);
	j["brush"] = brush;
	json stamp;
	stampToJson(t.stamp, stamp);
	j["stamp"] = stamp;
	json knife;
	knifeToJson(t.knife, knife);
	j["knife"] = knife;
	j["backToBack"] = t.backToBack;
	j["lagCompensation"] = t.lagCompensation;
	j["smoothLeads"] = t.smoothLeads;
	j["leadInMm"] = t.leadInMm;
	j["leadOutMm"] = t.leadOutMm;
	j["leadOverlapMm"] = t.leadOverlapMm;
	j["leadSteps"] = t.leadSteps;
	j["leadTolMm"] = t.leadTolMm;
	j["leadHeightMm"] = t.leadHeightMm;
	j["leadInCurvePow"] = t.leadInCurvePow;
	j["leadOutCurvePow"] = t.leadOutCurvePow;
	j["leadHopCompensation"] = t.leadHopCompensation;
	j["travelFilletMm"] = t.travelFilletMm;
	j["arcOutput"] = t.arcOutput;
	j["arcTolMm"] = t.arcTolMm;
	j["feedEasing"] = t.feedEasing;
	j["easeInMm"] = t.easeInMm;
	j["easeOutMm"] = t.easeOutMm;
	j["easeMinFeedFrac"] = t.easeMinFeedFrac;
}

void toolSettingsFromJson(const json& j, ecs::CToolSettings& t) {
	t.presetName = j.value("presetName", t.presetName);
	if (j.contains("color")) {
		t.color = colorFromJson(j["color"], t.color);
	}
	if (j.contains("profileKind") && j["profileKind"].is_string()) {
		t.profileKind = ecs::toolProfileKindFromId(j["profileKind"].get<std::string>());
	}
	t.toolDownZ = j.value("toolDownZ", t.toolDownZ);
	t.toolUpZ = j.value("toolUpZ", t.toolUpZ);
	t.drawSpeed = j.value("drawSpeed", t.drawSpeed);
	t.travelSpeed = j.value("travelSpeed", t.travelSpeed);
	t.extrudeSpeedMmS = j.value("extrudeSpeedMmS", t.extrudeSpeedMmS);
	if (j.contains("extrudeMode") && j["extrudeMode"].is_string()) {
		t.extrudeMode = ecs::extrudeModeFromId(j["extrudeMode"].get<std::string>());
	}
	if (j.contains("extrudeAxis") && j["extrudeAxis"].is_string()) {
		t.extrudeAxis = ecs::extrudeAxisFromId(j["extrudeAxis"].get<std::string>());
	}
	t.axisMaxMmS = j.value("axisMaxMmS", t.axisMaxMmS);
	t.kickstartMm = j.value("kickstartMm", t.kickstartMm);
	if (j.contains("retractStartMm")) {
		t.retractStartMm = j.value("retractStartMm", t.retractStartMm);
	} else {
		t.retractStartMm = j.value("retractBeforeEndMm", t.retractStartMm);
	}
	t.retractFinishMm = j.value("retractFinishMm", t.retractFinishMm);
	if (j.contains("retractMm")) {
		t.retractMm = j.value("retractMm", t.retractMm);
	} else if (j.contains("retractSpeedMmS")) {
		const float windowMm = std::max(0.f, t.retractStartMm - t.retractFinishMm);
		const float windowS = windowMm * 60.f / std::max(1.f, t.drawSpeed);
		t.retractMm = j.value("retractSpeedMmS", 0.f) * windowS;
	}
	if (j.contains("primeMode") && j["primeMode"].is_string()) {
		t.primeMode = ecs::primeModeFromId(j["primeMode"].get<std::string>());
	}
	t.primeMm = j.value("primeMm", t.primeMm);
	t.cornerFromDeg = j.value("cornerFromDeg", t.cornerFromDeg);
	t.cornerToDeg = j.value("cornerToDeg", t.cornerToDeg);
	t.cornerExtrudeMmS = j.value("cornerExtrudeMmS", t.cornerExtrudeMmS);
	t.cornerDistanceMm = j.value("cornerDistanceMm", t.cornerDistanceMm);
	t.cornerEnabled = j.value("cornerEnabled", t.cornerEnabled);
	t.slowTravels = j.value("slowTravels", t.slowTravels);
	t.visibleLayersOnly = j.value("visibleLayersOnly", t.visibleLayersOnly);
	t.strokeDropMm = j.value("strokeDropMm", t.strokeDropMm);
	t.strokeDropDistanceMm = j.value("strokeDropDistanceMm", t.strokeDropDistanceMm);

	t.toolContactZ = j.value("toolContactZ", t.toolContactZ);
	if (j.contains("brush") && j["brush"].is_object()) {
		brushFromJson(j["brush"], t.brush);
	} else {
		// Pre-nested presets stored the taper on the tool itself.
		t.brush.tipWidthMm = j.value("toolTipWidthMm", t.brush.tipWidthMm);
		t.brush.maxWidthMm = j.value("toolMaxWidthMm", t.brush.maxWidthMm);
		t.brush.taperHeightMm = j.value("toolTaperHeightMm", t.brush.taperHeightMm);
		t.brush.taperP1.x = j.value("toolTaperP1x", t.brush.taperP1.x);
		t.brush.taperP1.y = j.value("toolTaperP1y", t.brush.taperP1.y);
		t.brush.taperP2.x = j.value("toolTaperP2x", t.brush.taperP2.x);
		t.brush.taperP2.y = j.value("toolTaperP2y", t.brush.taperP2.y);
	}
	if (j.contains("stamp") && j["stamp"].is_object()) {
		stampFromJson(j["stamp"], t.stamp);
	}
	if (j.contains("knife") && j["knife"].is_object()) {
		knifeFromJson(j["knife"], t.knife);
	}
	t.backToBack = j.value("backToBack", t.backToBack);
	t.lagCompensation = j.value("lagCompensation", t.lagCompensation);

	t.smoothLeads = j.value("smoothLeads", t.smoothLeads);
	t.leadInMm = j.value("leadInMm", t.leadInMm);
	t.leadOutMm = j.value("leadOutMm", t.leadOutMm);
	t.leadOverlapMm = j.value("leadOverlapMm", t.leadOverlapMm);
	t.leadSteps = j.value("leadSteps", t.leadSteps);
	t.leadTolMm = j.value("leadTolMm", t.leadTolMm);
	t.leadHeightMm = j.value("leadHeightMm", t.leadHeightMm);
	t.leadInCurvePow = j.value("leadInCurvePow", t.leadInCurvePow);
	t.leadOutCurvePow = j.value("leadOutCurvePow", t.leadOutCurvePow);
	t.leadHopCompensation = j.value("leadHopCompensation", t.leadHopCompensation);
	t.travelFilletMm = j.value("travelFilletMm", t.travelFilletMm);
	t.arcOutput = j.value("arcOutput", t.arcOutput);
	t.arcTolMm = j.value("arcTolMm", t.arcTolMm);
	t.feedEasing = j.value("feedEasing", t.feedEasing);
	t.easeInMm = j.value("easeInMm", t.easeInMm);
	t.easeOutMm = j.value("easeOutMm", t.easeOutMm);
	t.easeMinFeedFrac = j.value("easeMinFeedFrac", t.easeMinFeedFrac);
}

} // namespace plot
} // namespace rigkit
