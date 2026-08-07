#pragma once

#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief One prepare-pipeline step (processor id + options).
 * @details `optionsJson` is a small JSON object string read by rigPlotProcessors.
 */
struct CPipelineStep {
	std::string processorId;
	bool enabled = true;
	std::string optionsJson;
};

/**
 * @brief Ordered prepare pipeline on the plot doc entity — data only.
 * @details Default steps match OF Phase 0 prepare: merge → sort → simplify.
 */
struct CPlotPipeline {
	std::vector<CPipelineStep> steps;

	/** @brief Install merge / sort / simplify defaults when empty. */
	void ensureDefaults() {
		if (!steps.empty()) {
			return;
		}
		steps.push_back({"line_merge", true, R"({"tolerance_mm":0.05,"allow_reverse":true})"});
		steps.push_back({"line_sort", true, R"({"allow_reverse":true})"});
		steps.push_back({"simplify", true, R"({"tolerance_mm":0.1})"});
	}

	std::vector<sProp> GetProperties() {
		return {};
	}
};

} // namespace ecs
} // namespace rigkit
