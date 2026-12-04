#include "rigPlotComponent.h"

#include "core/pack/MPack.h"
#include "core/pack/PackRegistry.h"
#include "core/RigKitEngine.h"
#include "ecs/MEcs.h"
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CBed.h"
#include "CBrush.h"
#include "CKnife.h"
#include "CStamp.h"
#include "CBedView.h"
#include "CBorderSettings.h"
#include "CCompositePass.h"
#include "CCropmarkSettings.h"
#include "CDocToMachine.h"
#include "CFillCache.h"
#include "CFillLibrary.h"
#include "CFinderSettings.h"
#include "CGridSettings.h"
#include "CImages.h"
#include "CImportOptions.h"
#include "CLayerEffects.h"
#include "CPaintLibrary.h"
#include "CPathEditSelection.h"
#include "CPathGpuCache.h"
#include "CPaths.h"
#include "CVectorDoc.h"
#include "CPlotLayer.h"
#include "CPlotPipeline.h"
#include "CResourceLibrary.h"
#include "CSnippet.h"
#include "CSourcePlacement.h"
#include "CTexts.h"
#include "CToolPaint.h"
#include "CToolpath3DPreview.h"
#include "CToolpathStats.h"
#include "CToolSettings.h"
#include "CStampPreview.h"
#include "CWorkingRaster.h"
#include "PlotSerializers.h"
#include "rigProject.h"

#include <spdlog/spdlog.h>

namespace rigkit {

rigPlotComponent::rigPlotComponent() : IPack("rigPlotComponent") {}

bool rigPlotComponent::init() {
	spdlog::info("[rigPlotComponent] init (data-only)");
	return true;
}

void rigPlotComponent::setup() {
	auto* engine = getEngine();
	if (!engine) {
		return;
	}
	auto* ecs = engine->getECSManager();
	if (!ecs) {
		return;
	}

	ecs->registerComponent<ecs::CPaths>("Paths", true);
	ecs->registerComponent<ecs::CTexts>("Texts", true);
	ecs->registerComponent<ecs::CImages>("Images", true);
	ecs->registerComponent<ecs::CToolPaint>("ToolPaint", true);
	ecs->registerComponent<ecs::CPaintLibrary>("PaintLibrary", true);
	ecs->registerComponent<ecs::CFillLibrary>("FillLibrary", true);
	ecs->registerComponent<ecs::CFillCache>("FillCache", true);
	ecs->registerComponent<ecs::CResource>("Resource", true);
	ecs->registerComponent<ecs::CResourceLibrary>("ResourceLibrary", true);
	ecs->registerComponent<ecs::CImportOptions>("ImportOptions", true);
	ecs->registerComponent<ecs::CPlotLayer>("PlotLayer", true);
	ecs->registerComponent<ecs::CLayerEffects>("LayerEffects", true);
	ecs->registerComponent<ecs::CCompositePass>("CompositePass", true);
	ecs->registerComponent<ecs::CPathGpuCache>("PathGpuCache", true);
	ecs->registerComponent<ecs::CVectorDoc>("VectorDoc", true);
	ecs->registerComponent<ecs::CVectorDocRef>("VectorDocRef", true);
	ecs->registerComponent<ecs::CDocToMachine>("DocToMachine", true);
	ecs->registerComponent<ecs::CBed>("Bed", true);
	ecs->registerComponent<ecs::CToolSettings>("ToolSettings", true);
	ecs->registerComponent<ecs::CBrush>("Brush", true);
	ecs->registerComponent<ecs::CStamp>("Stamp", true);
	ecs->registerComponent<ecs::CKnife>("Knife", true);
	ecs->registerComponent<ecs::CArtboard>("Artboard", true);
	ecs->registerComponent<ecs::CArtboardFixture>("ArtboardFixture", true);
	ecs->registerComponent<ecs::CSnippet>("Snippet", true);
	ecs->registerComponent<ecs::CSourcePlacement>("SourcePlacement", true);
	ecs->registerComponent<ecs::CToolpathStats>("ToolpathStats", true);
	ecs->registerComponent<ecs::CToolpath3DPreview>("Toolpath3DPreview", true);
	ecs->registerComponent<ecs::CFinderSettings>("FinderSettings", true);
	ecs->registerComponent<ecs::CWorkingRaster>("WorkingRaster", true);
	ecs->registerComponent<ecs::CStampPreview>("StampPreview", true);
	ecs->registerComponent<ecs::CPlotPipeline>("PlotPipeline", true);
	ecs->registerComponent<ecs::CCropmarkSettings>("CropmarkSettings", true);
	ecs->registerComponent<ecs::CBorderSettings>("BorderSettings", true);
	ecs->registerComponent<ecs::CGridSettings>("GridSettings", true);
	ecs->registerComponent<ecs::CPathEditSelection>("PathEditSelection", true);
	ecs->registerComponent<ecs::CBedView>("BedView", true);

	if (auto* packs = engine->getPackManager()) {
		if (auto doc = std::dynamic_pointer_cast<rigProject>(packs->getPack("rigProject"))) {
			plot::registerProjectSerializers(doc->serializer().registry());
			spdlog::info("[rigPlotComponent] registered plot codecs on rigProject");
		} else {
			spdlog::warn("[rigPlotComponent] rigProject not loaded - plot .rig codecs skipped");
		}
	}

	spdlog::info("[rigPlotComponent] registered {} component types", ecs->componentTypes().size());
}

} // namespace rigkit

namespace {
struct rigPlotComponentRegistrar {
	rigPlotComponentRegistrar() {
		rigkit::PackRegistry::instance().addFactory("rigPlotComponent", []() {
			return std::shared_ptr<rigkit::IPack>(std::make_shared<rigkit::rigPlotComponent>());
		});
	}
};
static rigPlotComponentRegistrar rigPlotComponent_auto_reg;
} // namespace
