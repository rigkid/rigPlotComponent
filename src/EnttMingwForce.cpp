/**
 * @file EnttMingwForce.cpp
 * @brief Force-emit EnTT view / libstdc++ tuple symbols for MinGW link.
 * @details Large TUs (notably PlotSerializers.cpp) can reference
 * `std::_Head_base<..., T const&, ...>` from `registry.view<T>()` without emitting
 * definitions - a MinGW/GCC COMDAT quirk on very large objects. Keep this file
 * small so those instantiations are reliably defined, then call
 * @ref forcePlotEnttViewSymbols from an always-linked TU.
 */
#include "CAssetRef.h"
#include "CArtboard.h"
#include "CArtboardFixture.h"
#include "CBed.h"
#include "CBedView.h"
#include "CBorderSettings.h"
#include "CCompositePass.h"
#include "CCropmarkSettings.h"
#include "CDocToMachine.h"
#include "CFillCache.h"
#include "CFillLibrary.h"
#include "CFinderSettings.h"
#include "CImportOptions.h"
#include "CPaintLibrary.h"
#include "CPathEditSelection.h"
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
#include "CWorkingRaster.h"

#include <entt/entt.hpp>

namespace rigkit {
namespace plot {
namespace {

template <typename T> void forceViewSymbols() {
	entt::registry reg;
	for (auto e : reg.view<T>()) {
		(void)e;
	}
	const entt::registry& creg = reg;
	for (auto e : creg.view<T>()) {
		(void)e;
	}
}

} // namespace

void forcePlotEnttViewSymbols() {
	forceViewSymbols<ecs::CPaths>();
	forceViewSymbols<ecs::CTexts>();
	forceViewSymbols<ecs::CToolPaint>();
	forceViewSymbols<ecs::CPaintLibrary>();
	forceViewSymbols<ecs::CFillLibrary>();
	forceViewSymbols<ecs::CFillCache>();
	forceViewSymbols<ecs::CResourceLibrary>();
	forceViewSymbols<ecs::CResource>();
	forceViewSymbols<ecs::CAssetRef>();
	forceViewSymbols<ecs::CImportOptions>();
	forceViewSymbols<ecs::CPlotLayer>();
	forceViewSymbols<ecs::CVectorDoc>();
	forceViewSymbols<ecs::CVectorDocRef>();
	forceViewSymbols<ecs::CToolSettings>();
	forceViewSymbols<ecs::CArtboard>();
	forceViewSymbols<ecs::CArtboardFixture>();
	forceViewSymbols<ecs::CSnippet>();
	forceViewSymbols<ecs::CDocToMachine>();
	forceViewSymbols<ecs::CBed>();
	forceViewSymbols<ecs::CBedView>();
	forceViewSymbols<ecs::CCompositePass>();
	forceViewSymbols<ecs::CSourcePlacement>();
	forceViewSymbols<ecs::CToolpathStats>();
	forceViewSymbols<ecs::CFinderSettings>();
	forceViewSymbols<ecs::CWorkingRaster>();
	forceViewSymbols<ecs::CPlotPipeline>();
	forceViewSymbols<ecs::CCropmarkSettings>();
	forceViewSymbols<ecs::CBorderSettings>();
	forceViewSymbols<ecs::CToolpath3DPreview>();
	forceViewSymbols<ecs::CPathEditSelection>();
}

} // namespace plot
} // namespace rigkit
