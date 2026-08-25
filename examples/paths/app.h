#pragma once
#include "core/U_core.h"

class PathsApp : public rigkit::IApp {
  public:
	PathsApp() {
		window().width = 1120;
		window().height = 760;
		window().samples = 0;
		window().title = "rigPlotComponent — paths";
	}
	void setup() override;
	void update(float dt) override;
	void draw() override {}

  private:
	float m_turn = 0.f;
};
