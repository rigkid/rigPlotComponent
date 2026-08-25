#pragma once

#include "core/pack/IPack.h"

namespace rigkit {

/**
 * @brief Plotter domain data pack — path bags, layers, artboards, pen, bed.
 * @details Data only. Systems and I/O live in rigPlotter and the format packs.
 */
class rigPlotComponent : public IPack {
  public:
	rigPlotComponent();
	bool init() override;
	void setup() override;
};

} // namespace rigkit
