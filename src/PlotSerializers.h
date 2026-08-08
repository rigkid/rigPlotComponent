#pragma once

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
