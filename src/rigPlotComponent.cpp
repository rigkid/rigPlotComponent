#include "rigPlotComponent.h"

#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CBed.h"
#include "CBedView.h"
#include "CBorderSettings.h"
#include "CBrush.h"
#include "CCompositePass.h"
#include "CCropmarkSettings.h"
#include "CDocToMachine.h"
#include "CFillCache.h"
#include "CFillLibrary.h"
#include "CFinderSettings.h"
#include "CGridSettings.h"
#include "CImages.h"
#include "CImportOptions.h"
#include "CKnife.h"
#include "CPathGpuCache.h"
#include "CPaths.h"
#include "CPlotLayer.h"
#include "CPlotStep.h"
#include "CSnippet.h"
#include "CSourcePlacement.h"
#include "CStamp.h"
#include "CStampPreview.h"
#include "CTexts.h"
#include "CToolPaint.h"
#include "CToolSettings.h"
#include "CToolpath3DPreview.h"
#include "CToolpathStats.h"
#include "CVectorDoc.h"
#include "CWorkingRaster.h"
#include "PlotStepComponents.h"
#include "PlotStepRegistry.h"
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "core/pack/PackRegistry.h"
#include "ecs/MEcs.h"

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
	ecs->registerComponent<ecs::CFillLibrary>("FillLibrary", true);
	ecs->registerComponent<ecs::CFillCache>("FillCache", true);
	ecs->registerComponent<ecs::CImportOptions>("ImportOptions", true);
	ecs->registerComponent<ecs::CPlotLayer>("PlotLayer", true);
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
	ecs->registerComponent<ecs::CPlotStep>("PlotStep", true);
	ecs->registerComponent<ecs::CStepLineMerge>("StepLineMerge", true);
	ecs->registerComponent<ecs::CStepLineSort>("StepLineSort", true);
	ecs->registerComponent<ecs::CStepSimplify>("StepSimplify", true);
	ecs->registerComponent<ecs::CStepStrokeDepth>("StepStrokeDepth", true);
	ecs->registerComponent<ecs::CStepZWave>("StepZWave", true);
	ecs->registerComponent<ecs::CStepWave>("StepWave", true);
	ecs->registerComponent<ecs::CStepDash>("StepDash", true);
	ecs->registerComponent<ecs::CStepTick>("StepTick", true);
	ecs->registerComponent<ecs::CStepTouchUp>("StepTouchUp", true);
	ecs->registerComponent<ecs::CStepStrokeLift>("StepStrokeLift", true);
	ecs->registerComponent<ecs::CStepDedupe>("StepDedupe", true);
	ecs->registerComponent<ecs::CStepFilter>("StepFilter", true);
	ecs->registerComponent<ecs::CStepReverse>("StepReverse", true);
	ecs->registerComponent<ecs::CStepSplitAll>("StepSplitAll", true);
	ecs->registerComponent<ecs::CStepMultipass>("StepMultipass", true);
	ecs->registerComponent<ecs::CStepSnap>("StepSnap", true);
	ecs->registerComponent<ecs::CStepLineShuffle>("StepLineShuffle", true);
	ecs->registerComponent<ecs::CStepTranslate>("StepTranslate", true);
	ecs->registerComponent<ecs::CStepScale>("StepScale", true);
	ecs->registerComponent<ecs::CStepScaleTo>("StepScaleTo", true);
	ecs->registerComponent<ecs::CStepRotate>("StepRotate", true);
	ecs->registerComponent<ecs::CStepSkew>("StepSkew", true);
	ecs->registerComponent<ecs::CStepPageRotate>("StepPageRotate", true);
	ecs->registerComponent<ecs::CCropmarkSettings>("CropmarkSettings", true);
	ecs->registerComponent<ecs::CBorderSettings>("BorderSettings", true);
	ecs->registerComponent<ecs::CGridSettings>("GridSettings", true);
	ecs->registerComponent<ecs::CBedView>("BedView", true);

	plot::registerBuiltinPlotStepTypes(plot::stepRegistry(*ecs));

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
