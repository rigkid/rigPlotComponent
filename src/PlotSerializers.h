#pragma once

/**
 * @file
 * @brief Register the plot POD codecs that save and load plot data in a `.rig` document.
 * @details The registry is only forward declared here, so plot components stay free of
 * rigProject headers. Register during pack setup, before any document loads.
 */

namespace rigkit {
namespace project {
class ComponentSerializerRegistry;
}

namespace plot {

/**
 * @brief Register plot POD codecs on a document serializer registry.
 * @details Call from rigPlotComponent::setup when rigProject is loaded.
 */
void registerProjectSerializers(project::ComponentSerializerRegistry& registry);

/**
 * @brief ODR-use EnTT view instantiations needed on MinGW (see EnttMingwForce.cpp).
 */
void forcePlotEnttViewSymbols();

} // namespace plot
} // namespace rigkit
