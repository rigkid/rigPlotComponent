#pragma once

#include "core/pack/IPack.h"

namespace rigkit {

/**
 * @brief Plotter domain data pack — CPaths bags, layers, zones, pen.
 * @details NO CODE JUST DATA. Systems and I/O live in rigPlotter / format packs.
 */
class rigPlotComponent : public IPack {
  public:
	rigPlotComponent();
	bool init() override;
	void setup() override;
};

} // namespace rigkit
