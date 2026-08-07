#pragma once
#include "core/U_core.h"

class PathsApp : public rigkit::IApp {
  public:
	PathsApp() {
		window().width = 800;
		window().height = 600;
		window().title = "rigPlotComponent — paths";
	}
	void setup() override;
	void update(float) override {}
	void draw() override {}
};
