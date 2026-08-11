#include "ToolSettingsIo.h"

namespace rigkit {
namespace plot {

void toolSettingsToJson(const ecs::CToolSettings& t, json& j) {
	j["presetName"] = t.presetName;
	j["toolDownZ"] = t.toolDownZ;
	j["toolUpZ"] = t.toolUpZ;
	j["drawSpeed"] = t.drawSpeed;
	j["travelSpeed"] = t.travelSpeed;
	j["slowTravels"] = t.slowTravels;
	j["visibleLayersOnly"] = t.visibleLayersOnly;
	j["toolContactZ"] = t.toolContactZ;
	j["toolTipWidthMm"] = t.toolTipWidthMm;
	j["toolMaxWidthMm"] = t.toolMaxWidthMm;
	j["toolTaperHeightMm"] = t.toolTaperHeightMm;
	j["toolTaperCurvePow"] = t.toolTaperCurvePow;
	j["toolTaperBulge"] = t.toolTaperBulge;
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
	t.toolDownZ = j.value("toolDownZ", t.toolDownZ);
	t.toolUpZ = j.value("toolUpZ", t.toolUpZ);
	t.drawSpeed = j.value("drawSpeed", t.drawSpeed);
	t.travelSpeed = j.value("travelSpeed", t.travelSpeed);
	t.slowTravels = j.value("slowTravels", t.slowTravels);
	t.visibleLayersOnly = j.value("visibleLayersOnly", t.visibleLayersOnly);

	t.toolContactZ = j.value("toolContactZ", t.toolContactZ);
	t.toolTipWidthMm = j.value("toolTipWidthMm", t.toolTipWidthMm);
	t.toolMaxWidthMm = j.value("toolMaxWidthMm", t.toolMaxWidthMm);
	t.toolTaperHeightMm = j.value("toolTaperHeightMm", t.toolTaperHeightMm);
	t.toolTaperCurvePow = j.value("toolTaperCurvePow", t.toolTaperCurvePow);
	t.toolTaperBulge = j.value("toolTaperBulge", t.toolTaperBulge);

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
