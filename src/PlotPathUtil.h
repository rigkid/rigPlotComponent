#pragma once

#include "CDocToMachine.h"
#include "CPaths.h"
#include "CToolSettings.h"
#include "ecs/MEcs.h"

namespace rigkit {
namespace plot {

ecs::CDocToMachine docToMachineOf(const MEcs& ecs, entt::entity docEntity);
ecs::CToolSettings emitToolOf(const MEcs& ecs, entt::entity docEntity, const ecs::CToolSettings& tool);
void applyDocToMachine(ecs::CPaths& paths, const ecs::CDocToMachine& t);
void copyPathInto(ecs::CPaths& dst, const ecs::CPaths& src, size_t i);

} // namespace plot
} // namespace rigkit
