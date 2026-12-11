#pragma once

/**
 * @file
 * @brief Per-MEcs open registry of plot pipeline and layer-effect step types.
 * @details Data packs register step component types (`registerType<T>`); code
 * packs bind typed execution functions (`bindRunner<T>`). Stored on
 * `ecs.hostCtx()` so descriptors survive document exchange. Any external pack
 * can add custom step types without editing `rigPlotComponent`.
 */

#include <entt/entt.hpp>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "CPaths.h"
#include "CToolSettings.h"
#include "ecs/PropertyReflection.h"

namespace rigkit {

class MEcs;

namespace plot {

/** @brief Per-invocation execution context passed to step runners. */
struct StepRunContext {
	const ecs::CToolSettings* tool = nullptr;
	std::vector<std::string>* codes = nullptr;
	float flattenTol = 0.25f;
};

/**
 * @brief Metadata, reflection hooks, and optional runner for one plot step type.
 * @details Filled by `PlotStepRegistry::registerType<T>()` (data) and
 * `PlotStepRegistry::bindRunner<T>()` (code).
 */
struct PlotStepDescriptor {
	std::string id;
	std::string displayName;
	std::string tip;
	bool isLayerEffect = false;
	bool isFillStep = false;
	bool changesPathCount = false;

	bool (*has)(const entt::registry&, entt::entity) = nullptr;
	void (*attachDefault)(entt::registry&, entt::entity) = nullptr;
	void (*reset)(entt::registry&, entt::entity) = nullptr;
	std::vector<sProp> (*props)(entt::registry&, entt::entity) = nullptr;
	void (*clone)(const entt::registry& src, entt::entity srcE, entt::registry& dst,
				  entt::entity dstE) = nullptr;
	std::function<void(entt::registry&, entt::entity)> (*capture)(const entt::registry&,
																  entt::entity) = nullptr;
	std::function<void(const entt::registry&, entt::entity, ecs::CPaths&, const StepRunContext&)>
		run;
};

/**
 * @brief Open per-MEcs catalog of plot pipeline / layer-effect step types.
 * @details Built-in `rigPlotComponent` types register automatically on first
 * access via `stepRegistry(ecs)`. Code packs bind `.run` in `setup()`.
 */
class PlotStepRegistry {
  public:
	/** @brief Register (or update) a step component type `T` with its metadata. */
	template <typename T>
	void registerType(std::string id, std::string displayName, std::string tip = {},
					  bool isLayerEffect = false, bool isFillStep = false,
					  bool changesPathCount = false) {
		PlotStepDescriptor desc;
		desc.id = std::move(id);
		desc.displayName = std::move(displayName);
		desc.tip = std::move(tip);
		desc.isLayerEffect = isLayerEffect;
		desc.isFillStep = isFillStep;
		desc.changesPathCount = changesPathCount;
		desc.has = [](const entt::registry& reg, entt::entity e) { return reg.all_of<T>(e); };
		desc.attachDefault = [](entt::registry& reg, entt::entity e) {
			reg.emplace_or_replace<T>(e, T{});
		};
		desc.reset = [](entt::registry& reg, entt::entity e) { reg.emplace_or_replace<T>(e, T{}); };
		desc.props = [](entt::registry& reg, entt::entity e) -> std::vector<sProp> {
			if (!reg.all_of<T>(e)) {
				return {};
			}
			return TryGetProperties(reg.get<T>(e));
		};
		desc.clone = [](const entt::registry& src, entt::entity srcE, entt::registry& dst,
						entt::entity dstE) {
			if (src.all_of<T>(srcE)) {
				dst.emplace_or_replace<T>(dstE, src.get<T>(srcE));
			}
		};
		desc.capture = [](const entt::registry& reg,
						  entt::entity e) -> std::function<void(entt::registry&, entt::entity)> {
			if (!reg.all_of<T>(e)) {
				return {};
			}
			T copy = reg.get<T>(e);
			return [copy = std::move(copy)](entt::registry& dst, entt::entity dstE) {
				dst.emplace_or_replace<T>(dstE, copy);
			};
		};
		registerDescriptor(std::move(desc));
	}

	/**
	 * @brief Bind a typed runner `void(const T&, ecs::CPaths&, const StepRunContext&)` for @p id.
	 */
	template <typename T, typename Fn> void bindRunner(std::string_view id, Fn&& fn) {
		auto* desc = findMutable(id);
		if (!desc) {
			return;
		}
		auto handler = std::forward<Fn>(fn);
		desc->run = [handler = std::move(handler)](const entt::registry& reg, entt::entity e,
												   ecs::CPaths& paths, const StepRunContext& ctx) {
			if (!reg.all_of<T>(e)) {
				return;
			}
			handler(reg.get<T>(e), paths, ctx);
		};
	}

	void registerDescriptor(PlotStepDescriptor desc);

	/** @return Descriptor for @p id, or nullptr if unregistered. */
	const PlotStepDescriptor* find(std::string_view id) const;

	/** @return Descriptor matching the `CStep*` component attached to @p e, or nullptr. */
	const PlotStepDescriptor* findForEntity(const entt::registry& reg, entt::entity e) const;

	/** @brief All descriptors in registration order (menu order). */
	std::vector<const PlotStepDescriptor*> all() const;

	bool empty() const { return m_order.empty(); }

  private:
	PlotStepDescriptor* findMutable(std::string_view id);

	std::unordered_map<std::string, PlotStepDescriptor> m_byId;
	std::vector<std::string> m_order;
};

/** @brief Register the 23 built-in `CStep*` data descriptors onto @p reg. */
void registerBuiltinPlotStepTypes(PlotStepRegistry& reg);

/** @brief Step registry for @p ecs (created and populated with built-in types on first use). */
PlotStepRegistry& stepRegistry(MEcs& ecs);
const PlotStepRegistry& stepRegistry(const MEcs& ecs);

} // namespace plot
} // namespace rigkit
