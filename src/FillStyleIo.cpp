#include "FillStyleIo.h"

namespace rigkit {
namespace plot {

void fillStyleToJson(const ecs::FillStyle& s, json& j) {
	j["name"] = s.name;
	j["presetName"] = s.presetName;
	j["type"] = s.type == ecs::FillType::Hatch	 ? "hatch"
				: s.type == ecs::FillType::Inset ? "inset"
				: s.type == ecs::FillType::Flow	 ? "flow"
												 : "sfill";
	j["angleDeg"] = s.angleDeg;
	j["intervalMm"] = s.intervalMm;
	j["roundMm"] = s.roundMm;
	j["roundOutside"] = s.roundOutside;
	j["roundInside"] = s.roundInside;
	j["offsetOutsideMm"] = s.offsetOutsideMm;
	j["offsetInsideMm"] = s.offsetInsideMm;
	j["keepOutline"] = s.keepOutline;
	j["cleanOutline"] = s.cleanOutline;
	j["clipToOutline"] = s.clipToOutline;
	j["clipOffsetOutsideMm"] = s.clipOffsetOutsideMm;
	j["clipOffsetInsideMm"] = s.clipOffsetInsideMm;
	j["seam"] = s.seam == ecs::FillSeam::Offset	  ? "offset"
				: s.seam == ecs::FillSeam::Random ? "random"
												  : "source";
	j["seamOffsetMm"] = s.seamOffsetMm;
	j["flowFalloff"] = s.flowFalloff;
	j["flowMaxLenMm"] = s.flowMaxLenMm;
	j["flowStepMm"] = s.flowStepMm;
	if (!s.flowGuides.empty()) {
		json guides = json::array();
		for (const auto& g : s.flowGuides) {
			json pts = json::array();
			for (const auto& p : g) {
				pts.push_back({p.x, p.y});
			}
			guides.push_back(std::move(pts));
		}
		j["flowGuides"] = std::move(guides);
	}
	if (!s.steps.empty()) {
		json steps = json::array();
		for (const auto& step : s.steps) {
			steps.push_back({{"processorId", step.processorId},
							 {"enabled", step.enabled},
							 {"optionsJson", step.optionsJson}});
		}
		j["steps"] = std::move(steps);
	}
}

void fillStyleFromJson(const json& j, ecs::FillStyle& s) {
	s = ecs::FillStyle{};
	s.name = j.value("name", s.name);
	s.presetName = j.value("presetName", s.presetName);
	if (j.contains("type") && j["type"].is_string()) {
		const auto t = j["type"].get<std::string>();
		s.type = t == "hatch"	? ecs::FillType::Hatch
				 : t == "inset" ? ecs::FillType::Inset
				 : t == "flow"	? ecs::FillType::Flow
								: ecs::FillType::SFill;
	}
	s.angleDeg = j.value("angleDeg", s.angleDeg);
	s.intervalMm = j.value("intervalMm", s.intervalMm);
	s.roundMm = j.value("roundMm", s.roundMm);
	s.roundOutside = j.value("roundOutside", s.roundOutside);
	s.roundInside = j.value("roundInside", s.roundInside);
	s.offsetOutsideMm = j.value("offsetOutsideMm", s.offsetOutsideMm);
	s.offsetInsideMm = j.value("offsetInsideMm", s.offsetInsideMm);
	s.keepOutline = j.value("keepOutline", s.keepOutline);
	s.cleanOutline = j.value("cleanOutline", s.cleanOutline);
	s.clipToOutline = j.value("clipToOutline", s.clipToOutline);
	s.clipOffsetOutsideMm = j.value("clipOffsetOutsideMm", s.clipOffsetOutsideMm);
	s.clipOffsetInsideMm = j.value("clipOffsetInsideMm", s.clipOffsetInsideMm);
	if (j.contains("seam") && j["seam"].is_string()) {
		const auto seam = j["seam"].get<std::string>();
		s.seam = seam == "offset"	? ecs::FillSeam::Offset
				 : seam == "random" ? ecs::FillSeam::Random
									: ecs::FillSeam::Source;
	}
	s.seamOffsetMm = j.value("seamOffsetMm", s.seamOffsetMm);
	s.flowFalloff = j.value("flowFalloff", s.flowFalloff);
	s.flowMaxLenMm = j.value("flowMaxLenMm", s.flowMaxLenMm);
	s.flowStepMm = j.value("flowStepMm", s.flowStepMm);
	if (j.contains("flowGuides") && j["flowGuides"].is_array()) {
		for (const auto& g : j["flowGuides"]) {
			if (!g.is_array()) {
				continue;
			}
			std::vector<glm::vec2> pts;
			for (const auto& p : g) {
				if (p.is_array() && p.size() >= 2) {
					pts.push_back({p[0].get<float>(), p[1].get<float>()});
				}
			}
			if (pts.size() >= 2) {
				s.flowGuides.push_back(std::move(pts));
			}
		}
	}
	if (j.contains("steps") && j["steps"].is_array()) {
		for (const auto& stepJ : j["steps"]) {
			ecs::CPipelineStep step;
			step.processorId = stepJ.value("processorId", step.processorId);
			step.enabled = stepJ.value("enabled", step.enabled);
			step.optionsJson = stepJ.value("optionsJson", step.optionsJson);
			s.steps.push_back(std::move(step));
		}
	}
}

} // namespace plot
} // namespace rigkit
