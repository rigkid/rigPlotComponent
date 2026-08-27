#include "app.h"

#include "core/pack/MPack.h"
#include "core/RigKitEngine.h"
#include "ecs/SystemRegistry.h"
#include "rendering/IRenderer.h"
#include "packs/rigComponent/src/PathEllipticArc.h"
#include "packs/rigComponent/src/rig.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigPlotComponent/src/CArtboard.h"
#include "packs/rigPlotComponent/src/CPaths.h"
#include "packs/rigPlotComponent/src/CPlotDoc.h"
#include "packs/rigPlotComponent/src/CPlotLayer.h"
#include "packs/rigPlotComponent/src/PathFlatten.h"
#include "packs/rigPlotComponent/src/rigPlotComponent.h"
#include "packs/rigSystems/src/rigSystems.h"
#include "CCamera.h"
#include "COrbitDrive.h"
#include "CTransform.h"
#include "OrbitNav.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <GLFW/glfw3.h>
#include <glm/gtc/quaternion.hpp>
#include <string>
#include <vector>

namespace {

using Cmd = rigkit::ecs::CPath::Cmd;
using rigkit::ecs::CPath;
using rigkit::ecs::CPaths;

constexpr float kPi = 3.14159265f;
constexpr float kCardW = 148.f;
constexpr float kCardH = 210.f;
constexpr float kCorner = 10.f;
constexpr float kHalfT = 0.45f;
constexpr float kFlatten = 0.12f;

constexpr glm::vec4 kStockFront{0.11f, 0.12f, 0.20f, 1.f};
constexpr glm::vec4 kStockBack{0.07f, 0.06f, 0.11f, 1.f};
constexpr glm::vec4 kGold{0.86f, 0.70f, 0.34f, 1.f};
constexpr glm::vec4 kPale{0.94f, 0.88f, 0.68f, 1.f};
constexpr glm::vec4 kCopper{0.86f, 0.36f, 0.22f, 1.f};
constexpr glm::vec4 kMoon{0.70f, 0.76f, 0.84f, 1.f};

void moveTo(CPath& path, glm::vec2 p) {
	path.commands.push_back({Cmd::MoveTo, p, {}, {}});
}

void lineTo(CPath& path, glm::vec2 p) {
	path.commands.push_back({Cmd::LineTo, p, {}, {}});
}

void closePath(CPath& path) {
	path.commands.push_back({Cmd::Close, {}, {}, {}});
}

void addArc(CPath& path, glm::vec2 end, float radius, bool sweep) {
	path.commands.push_back(rigkit::path::makeArcTo(end, radius, radius, 0.f, false, sweep));
}

CPath line(glm::vec2 a, glm::vec2 b) {
	CPath path;
	moveTo(path, a);
	lineTo(path, b);
	return path;
}

CPath roundedRect(glm::vec2 pos, glm::vec2 size, float radius) {
	const float r = std::min(radius, std::min(size.x, size.y) * 0.5f);
	const float x0 = pos.x;
	const float y0 = pos.y;
	const float x1 = pos.x + size.x;
	const float y1 = pos.y + size.y;
	CPath path;
	moveTo(path, {x0 + r, y0});
	lineTo(path, {x1 - r, y0});
	addArc(path, {x1, y0 + r}, r, true);
	lineTo(path, {x1, y1 - r});
	addArc(path, {x1 - r, y1}, r, true);
	lineTo(path, {x0 + r, y1});
	addArc(path, {x0, y1 - r}, r, true);
	lineTo(path, {x0, y0 + r});
	addArc(path, {x0 + r, y0}, r, true);
	closePath(path);
	return path;
}

CPath circle(glm::vec2 center, float radius) {
	CPath path;
	moveTo(path, {center.x + radius, center.y});
	addArc(path, {center.x, center.y + radius}, radius, true);
	addArc(path, {center.x - radius, center.y}, radius, true);
	addArc(path, {center.x, center.y - radius}, radius, true);
	addArc(path, {center.x + radius, center.y}, radius, true);
	closePath(path);
	return path;
}

CPath star2d(glm::vec2 c, float rOut, float rIn, int points, float rot) {
	CPath path;
	const int n = std::max(3, points);
	for (int i = 0; i < n * 2; ++i) {
		const float a = rot - kPi * 0.5f + static_cast<float>(i) * (kPi / static_cast<float>(n));
		const float r = (i % 2 == 0) ? rOut : rIn;
		const glm::vec2 p{c.x + std::cos(a) * r, c.y + std::sin(a) * r};
		if (i == 0) {
			moveTo(path, p);
		} else {
			lineTo(path, p);
		}
	}
	closePath(path);
	return path;
}

void pushPath(CPaths& bag, CPath path, float widthMm, std::vector<float> dash = {},
			  glm::vec4 color = {0.f, 0.f, 0.f, 0.f}) {
	bag.paths.push_back(std::move(path));
	bag.pathStrokeWidths.push_back(widthMm);
	if (!dash.empty()) {
		bag.pathDash.resize(bag.paths.size());
		bag.pathDash.back() = std::move(dash);
	}
	if (color.a > 0.f) {
		bag.pathColors.resize(bag.paths.size(), {0.f, 0.f, 0.f, 0.f});
		bag.pathColors.back() = color;
	}
}

CPath glyphPath(char c, glm::vec2 o, float w, float h) {
	auto p = [&](float u, float v) { return glm::vec2{o.x + u * w, o.y + v * h}; };
	CPath path;
	auto stroke = [&](std::initializer_list<glm::vec2> pts) {
		bool first = true;
		for (const auto& q : pts) {
			if (first) {
				moveTo(path, q);
				first = false;
			} else {
				lineTo(path, q);
			}
		}
	};
	switch (c) {
	case 'A':
		stroke({p(0.08f, 0.08f), p(0.50f, 0.92f), p(0.92f, 0.08f)});
		stroke({p(0.28f, 0.38f), p(0.72f, 0.38f)});
		break;
	case 'E':
		stroke({p(0.82f, 0.92f), p(0.18f, 0.92f), p(0.18f, 0.08f), p(0.82f, 0.08f)});
		stroke({p(0.18f, 0.50f), p(0.68f, 0.50f)});
		break;
	case 'H':
		stroke({p(0.18f, 0.08f), p(0.18f, 0.92f)});
		stroke({p(0.82f, 0.08f), p(0.82f, 0.92f)});
		stroke({p(0.18f, 0.50f), p(0.82f, 0.50f)});
		break;
	case 'I':
		stroke({p(0.50f, 0.08f), p(0.50f, 0.92f)});
		stroke({p(0.28f, 0.08f), p(0.72f, 0.08f)});
		stroke({p(0.28f, 0.92f), p(0.72f, 0.92f)});
		break;
	case 'R':
		stroke({p(0.18f, 0.08f), p(0.18f, 0.92f), p(0.68f, 0.92f), p(0.84f, 0.78f), p(0.84f, 0.64f),
				p(0.68f, 0.50f), p(0.18f, 0.50f)});
		stroke({p(0.52f, 0.50f), p(0.84f, 0.08f)});
		break;
	case 'S':
		stroke({p(0.80f, 0.82f), p(0.68f, 0.92f), p(0.28f, 0.92f), p(0.16f, 0.80f), p(0.22f, 0.64f),
				p(0.78f, 0.40f), p(0.84f, 0.24f), p(0.70f, 0.08f), p(0.28f, 0.08f), p(0.16f, 0.18f)});
		break;
	case 'T':
		stroke({p(0.10f, 0.92f), p(0.90f, 0.92f)});
		stroke({p(0.50f, 0.92f), p(0.50f, 0.08f)});
		break;
	case 'V':
		stroke({p(0.10f, 0.92f), p(0.50f, 0.08f), p(0.90f, 0.92f)});
		break;
	case 'X':
		stroke({p(0.14f, 0.08f), p(0.86f, 0.92f)});
		stroke({p(0.86f, 0.08f), p(0.14f, 0.92f)});
		break;
	default:
		break;
	}
	return path;
}

void pushText(CPaths& bag, const char* text, glm::vec2 center, float glyphH, float widthMm,
			  const glm::vec4& ink) {
	const float glyphW = glyphH * 0.62f;
	const float gap = glyphH * 0.18f;
	size_t n = std::strlen(text);
	float span = 0.f;
	for (size_t i = 0; i < n; ++i) {
		span += (text[i] == ' ') ? glyphW * 0.45f : glyphW + gap;
	}
	if (n > 0) {
		span -= gap;
	}
	float x = center.x - span * 0.5f;
	const float y = center.y - glyphH * 0.5f;
	for (size_t i = 0; i < n; ++i) {
		if (text[i] == ' ') {
			x += glyphW * 0.45f;
			continue;
		}
		auto path = glyphPath(text[i], {x, y}, glyphW, glyphH);
		if (!path.commands.empty()) {
			pushPath(bag, std::move(path), widthMm, {}, ink);
		}
		x += glyphW + gap;
	}
}

CPath wave(float x0, float x1, float y, float amp, float periods, int samples) {
	CPath path;
	for (int i = 0; i <= samples; ++i) {
		const float t = static_cast<float>(i) / static_cast<float>(samples);
		const glm::vec2 p{x0 + (x1 - x0) * t, y + amp * std::sin(t * periods * 2.f * kPi)};
		if (i == 0) {
			moveTo(path, p);
		} else {
			lineTo(path, p);
		}
	}
	return path;
}

glm::vec3 spin(glm::vec3 p, float yaw, float pitch) {
	const float cp = std::cos(pitch);
	const float sp = std::sin(pitch);
	const glm::vec3 q{p.x, p.y * cp - p.z * sp, p.y * sp + p.z * cp};
	const float cy = std::cos(yaw);
	const float sy = std::sin(yaw);
	return {q.x * cy + q.z * sy, q.y, -q.x * sy + q.z * cy};
}

glm::vec4 shade(const glm::vec4& base, float z) {
	const float t = std::clamp(z * 0.5f + 0.5f, 0.f, 1.f);
	const float k = 0.40f + 0.60f * t;
	return {base.r * k, base.g * k, base.b * k, base.a};
}

struct EdgeSeg {
	glm::vec2 a;
	glm::vec2 b;
	float z = 0.f;
	glm::vec4 color{1.f};
};

void pushEdges(CPaths& bag, std::vector<EdgeSeg> segs, float widthMm) {
	std::sort(segs.begin(), segs.end(),
			  [](const EdgeSeg& l, const EdgeSeg& r) { return l.z < r.z; });
	for (const auto& s : segs) {
		pushPath(bag, line(s.a, s.b), widthMm, {}, s.color);
	}
}

std::vector<std::pair<int, int>> nearestEdges(const std::vector<glm::vec3>& verts) {
	const int n = static_cast<int>(verts.size());
	float minD = 1e9f;
	for (int i = 0; i < n; ++i) {
		for (int j = i + 1; j < n; ++j) {
			minD = std::min(minD, glm::length(verts[static_cast<size_t>(i)] -
											  verts[static_cast<size_t>(j)]));
		}
	}
	std::vector<std::pair<int, int>> edges;
	for (int i = 0; i < n; ++i) {
		for (int j = i + 1; j < n; ++j) {
			const float d = glm::length(verts[static_cast<size_t>(i)] -
										verts[static_cast<size_t>(j)]);
			if (d <= minD * 1.06f) {
				edges.push_back({i, j});
			}
		}
	}
	return edges;
}

std::vector<EdgeSeg> projectEdges(const std::vector<glm::vec3>& local,
								  const std::vector<std::pair<int, int>>& edges, glm::vec2 center,
								  float radius, float yaw, float pitch, const glm::vec4& ink) {
	std::vector<glm::vec3> world(local.size());
	for (size_t i = 0; i < local.size(); ++i) {
		world[i] = spin(local[i], yaw, pitch);
	}
	std::vector<EdgeSeg> segs;
	segs.reserve(edges.size());
	for (const auto& e : edges) {
		const glm::vec3& a = world[static_cast<size_t>(e.first)];
		const glm::vec3& b = world[static_cast<size_t>(e.second)];
		segs.push_back({center + glm::vec2{a.x, a.y} * radius, center + glm::vec2{b.x, b.y} * radius,
						0.5f * (a.z + b.z), shade(ink, 0.5f * (a.z + b.z))});
	}
	std::sort(segs.begin(), segs.end(),
			  [](const EdgeSeg& l, const EdgeSeg& r) { return l.z < r.z; });
	return segs;
}

struct SolidTopo {
	std::vector<glm::vec3> verts;
	std::vector<std::pair<int, int>> edges;
};

const SolidTopo& starTopo() {
	static const SolidTopo t = [] {
		SolidTopo s;
		s.verts.resize(5);
		for (int i = 0; i < 5; ++i) {
			const float a = -kPi * 0.5f + static_cast<float>(i) * (2.f * kPi / 5.f);
			s.verts[static_cast<size_t>(i)] = {std::cos(a), std::sin(a), 0.f};
			s.edges.push_back({i, (i + 2) % 5});
			s.edges.push_back({i, (i + 1) % 5});
		}
		return s;
	}();
	return t;
}

const SolidTopo& icosaTopo() {
	static const SolidTopo t = [] {
		const float phi = (1.f + std::sqrt(5.f)) * 0.5f;
		SolidTopo s;
		s.verts = {
			{0.f, 1.f, phi}, {0.f, 1.f, -phi},	{0.f, -1.f, phi},  {0.f, -1.f, -phi},
			{1.f, phi, 0.f}, {1.f, -phi, 0.f},	{-1.f, phi, 0.f},  {-1.f, -phi, 0.f},
			{phi, 0.f, 1.f}, {phi, 0.f, -1.f},	{-phi, 0.f, 1.f},  {-phi, 0.f, -1.f},
		};
		for (auto& p : s.verts) {
			p = glm::normalize(p);
		}
		s.edges = nearestEdges(s.verts);
		return s;
	}();
	return t;
}

void writeBag(CPaths& bag, const std::vector<EdgeSeg>& segs, float widthMm) {
	if (bag.paths.size() != segs.size()) {
		bag.clear();
		pushEdges(bag, segs, widthMm);
		return;
	}
	bag.pathColors.resize(segs.size());
	bag.pathStrokeWidths.assign(segs.size(), widthMm);
	for (size_t i = 0; i < segs.size(); ++i) {
		auto& cmds = bag.paths[i].commands;
		if (cmds.size() < 2) {
			bag.clear();
			pushEdges(bag, segs, widthMm);
			return;
		}
		cmds[0].p = segs[i].a;
		cmds[1].p = segs[i].b;
		bag.pathColors[i] = segs[i].color;
	}
}

void addLayer(rigkit::MEcs& ecs, int index, const std::string& name, const glm::vec4& color,
			  CPaths bag) {
	auto layer = ecs.createEntity("layer-" + name);
	rigkit::ecs::CPlotLayer meta;
	meta.index = index;
	meta.name = name;
	meta.color = color;
	ecs.addComponent<rigkit::ecs::CPlotLayer>(layer, meta);
	ecs.addComponent<CPaths>(layer, bag);
	ecs.addComponent<rigkit::ecs::CPlotDocRef>(layer, rigkit::ecs::CPlotDocRef{1});
}

CPaths buildFront() {
	CPaths bag;
	const glm::vec2 c{kCardW * 0.5f, kCardH * 0.5f + 6.f};
	pushPath(bag, roundedRect({5.f, 5.f}, {kCardW - 10.f, kCardH - 10.f}, kCorner - 1.f), 1.15f, {},
			 kGold);
	pushPath(bag, roundedRect({10.f, 10.f}, {kCardW - 20.f, kCardH - 20.f}, kCorner - 3.f), 0.45f, {},
			 kPale);
	pushPath(bag, roundedRect({14.5f, 14.5f}, {kCardW - 29.f, kCardH - 29.f}, 5.f), 0.28f, {2.2f, 1.4f},
			 kGold);

	const glm::vec2 corners[] = {{18.f, 18.f},
								 {kCardW - 18.f, 18.f},
								 {18.f, kCardH - 18.f},
								 {kCardW - 18.f, kCardH - 18.f}};
	const glm::vec2 inward[] = {{1.f, 1.f}, {-1.f, 1.f}, {1.f, -1.f}, {-1.f, -1.f}};
	for (int i = 0; i < 4; ++i) {
		for (int k = 0; k < 3; ++k) {
			const float len = 7.f + static_cast<float>(k) * 2.2f;
			pushPath(bag, line(corners[i], corners[i] + glm::vec2{inward[i].x * len, 0.f}), 0.32f,
					 {}, kGold);
			pushPath(bag, line(corners[i], corners[i] + glm::vec2{0.f, inward[i].y * len}), 0.32f,
					 {}, kGold);
		}
	}

	for (int i = 0; i < 24; ++i) {
		const float a = static_cast<float>(i) * (2.f * kPi / 24.f);
		const float ca = std::cos(a);
		const float sa = std::sin(a);
		pushPath(bag, line(c + glm::vec2{ca, sa} * 36.f, c + glm::vec2{ca, sa} * 54.f), 0.22f, {},
				 kGold);
	}
	pushPath(bag, star2d(c, 32.f, 14.f, 8, 0.f), 0.55f, {}, kPale);
	pushPath(bag, circle(c, 38.f), 0.28f, {1.6f, 1.2f}, kGold);

	for (int i = 0; i < 7; ++i) {
		const float t = (static_cast<float>(i) - 3.f) / 3.f;
		const float a = kPi * 0.5f + t * 0.72f;
		const glm::vec2 p{c.x + std::cos(a) * 62.f, c.y + 8.f + std::sin(a) * 58.f};
		pushPath(bag, star2d(p, 5.2f, 2.2f, 5, t * 0.2f), 0.32f, {}, kPale);
	}

	pushText(bag, "XVII", {c.x, kCardH - 28.f}, 9.5f, 0.55f, kGold);
	pushText(bag, "THE STAR", {c.x, 28.f}, 7.2f, 0.48f, kPale);
	pushPath(bag, wave(28.f, kCardW - 28.f, 40.f, 1.8f, 2.2f, 28), 0.32f, {}, kGold);
	pushPath(bag, wave(32.f, kCardW - 32.f, 44.5f, 1.4f, 2.6f, 28), 0.24f, {}, kPale);
	pushPath(bag, wave(36.f, kCardW - 36.f, 48.5f, 1.1f, 3.0f, 28), 0.22f, {}, kGold);
	return bag;
}

CPaths buildBack() {
	CPaths bag;
	const glm::vec2 c{kCardW * 0.5f, kCardH * 0.5f};
	pushPath(bag, roundedRect({5.f, 5.f}, {kCardW - 10.f, kCardH - 10.f}, kCorner - 1.f), 1.15f, {},
			 kGold);
	pushPath(bag, roundedRect({11.f, 11.f}, {kCardW - 22.f, kCardH - 22.f}, kCorner - 3.5f), 0.40f,
			 {}, kGold);

	for (int row = 0; row < 8; ++row) {
		for (int col = 0; col < 5; ++col) {
			const float x = 28.f + static_cast<float>(col) * 23.f + ((row & 1) ? 11.5f : 0.f);
			const float y = 30.f + static_cast<float>(row) * 20.f;
			if (glm::length(glm::vec2{x, y} - c) < 28.f) {
				continue;
			}
			if (x < 16.f || x > kCardW - 16.f || y < 22.f || y > kCardH - 22.f) {
				continue;
			}
			pushPath(bag, star2d({x, y}, 5.4f, 2.3f, 8, 0.f), 0.22f, {}, kGold);
		}
	}

	pushPath(bag, circle(c, 26.f), 0.55f, {}, kPale);
	pushPath(bag, circle(c, 21.f), 0.28f, {1.8f, 1.3f}, kGold);
	pushPath(bag, star2d(c, 16.f, 7.f, 8, kPi / 8.f), 0.40f, {}, kPale);
	return bag;
}

struct StrokeRun {
	std::vector<glm::vec2> pts;
	glm::vec4 color{1.f};
	float widthMm = 0.5f;
};

void flattenBag(std::vector<StrokeRun>& out, const CPaths& bag, const glm::vec4& layerColor) {
	out.clear();
	for (size_t i = 0; i < bag.paths.size(); ++i) {
		glm::vec4 color = layerColor;
		if (i < bag.pathColors.size() && bag.pathColors[i].a > 0.f) {
			color = bag.pathColors[i];
		}
		const float widthMm = bag.strokeWidth(i, 0.5f);
		const auto contours = rigkit::plot::flattenPathContours(bag.paths[i], kFlatten);
		auto pushPoly = [&](const std::vector<glm::vec2>& mm) {
			if (mm.size() < 2) {
				return;
			}
			StrokeRun run;
			run.color = color;
			run.widthMm = widthMm;
			run.pts = mm;
			out.push_back(std::move(run));
		};
		for (const auto& contour : contours) {
			if (!bag.isDashed(i)) {
				pushPoly(contour);
				continue;
			}
			float total = 0.f;
			for (size_t p = 1; p < contour.size(); ++p) {
				total += glm::length(contour[p] - contour[p - 1]);
			}
			for (const auto& span :
				 rigkit::plot::dashOnSpans(total, bag.pathDash[i], bag.dashOffset(i))) {
				const auto piece =
					rigkit::plot::extractPolylineSpan(contour, {}, span.first, span.second);
				pushPoly(piece.pts);
			}
		}
	}
}

void flattenEdges(std::vector<StrokeRun>& out, const std::vector<EdgeSeg>& segs, float widthMm) {
	out.clear();
	out.reserve(segs.size());
	for (const auto& s : segs) {
		StrokeRun run;
		run.color = s.color;
		run.widthMm = widthMm;
		run.pts = {s.a, s.b};
		out.push_back(std::move(run));
	}
}

struct CardSpin {
	glm::quat rot = glm::angleAxis(0.35f, glm::vec3{0.f, 1.f, 0.f});
	glm::vec3 omega{0.f};
	bool dragging = false;
	float lastX = 0.f;
	float lastY = 0.f;
};

CardSpin g_spin;

glm::quat cardRotation() {
	return g_spin.rot;
}

bool projectCard(const rigkit::ecs::CCamera& cam, const rigkit::ecs::CTransform& xf, glm::vec2 mm,
				 float z, float viewW, float viewH, bool mirrorX, glm::vec2& outPx);

void spinCard(const glm::vec3& worldAxis, float angle) {
	if (angle < 1e-8f) {
		return;
	}
	const float len = glm::length(worldAxis);
	if (len < 1e-8f) {
		return;
	}
	g_spin.rot = glm::normalize(glm::angleAxis(angle, worldAxis / len) * g_spin.rot);
}

glm::vec3 arcballPoint(float mx, float my, float cx, float cy, float radius) {
	const float x = (mx - cx) / radius;
	const float y = (cy - my) / radius;
	const float d2 = x * x + y * y;
	if (d2 > 1.f) {
		const float inv = 1.f / std::sqrt(d2);
		return {x * inv, y * inv, 0.f};
	}
	return {x, y, std::sqrt(1.f - d2)};
}

void dragCard(rigkit::MEcs& ecs, entt::entity cam, float x, float y, float viewW, float viewH,
			  float dt) {
	const float prevX = g_spin.lastX;
	const float prevY = g_spin.lastY;
	g_spin.lastX = x;
	g_spin.lastY = y;
	if (std::fabs(x - prevX) < 1e-4f && std::fabs(y - prevY) < 1e-4f) {
		g_spin.omega = {0.f, 0.f, 0.f};
		return;
	}

	glm::mat3 camWorld{1.f};
	glm::vec2 center{viewW * 0.5f, viewH * 0.5f};
	float radius = 0.42f * std::min(viewW, viewH);
	if (cam != entt::null && ecs.hasComponent<rigkit::ecs::CCamera>(cam) &&
		ecs.hasComponent<rigkit::ecs::CTransform>(cam)) {
		const auto& camPod = ecs.getComponent<rigkit::ecs::CCamera>(cam);
		const auto& xf = ecs.getComponent<rigkit::ecs::CTransform>(cam);
		camWorld = glm::mat3(xf.localMatrix());
		glm::vec2 top;
		glm::vec2 bot;
		glm::vec2 mid;
		if (projectCard(camPod, xf, {kCardW * 0.5f, kCardH * 0.5f}, 0.f, viewW, viewH, false,
						mid)) {
			center = mid;
		}
		if (projectCard(camPod, xf, {kCardW * 0.5f, kCardH}, 0.f, viewW, viewH, false, top) &&
			projectCard(camPod, xf, {kCardW * 0.5f, 0.f}, 0.f, viewW, viewH, false, bot)) {
			radius = std::max(48.f, 0.55f * glm::length(top - bot));
		}
	}

	const glm::vec3 a = arcballPoint(prevX, prevY, center.x, center.y, radius);
	const glm::vec3 b = arcballPoint(x, y, center.x, center.y, radius);
	const glm::vec3 axisView = glm::cross(a, b);
	const float axisLen = glm::length(axisView);
	const float angle = std::atan2(axisLen, glm::clamp(glm::dot(a, b), -1.f, 1.f));
	if (axisLen < 1e-8f || angle < 1e-8f) {
		g_spin.omega = {0.f, 0.f, 0.f};
		return;
	}
	// View X right, Y up, Z toward the camera. Camera local +Z looks backward.
	const glm::vec3 worldAxis = axisView.x * glm::vec3(camWorld[0]) +
								axisView.y * glm::vec3(camWorld[1]) -
								axisView.z * glm::vec3(camWorld[2]);
	spinCard(worldAxis, angle);
	if (dt > 1e-5f) {
		g_spin.omega = (worldAxis / glm::length(worldAxis)) * (angle / dt);
	}
}

void coastCard(float dt) {
	const float speed = glm::length(g_spin.omega);
	if (speed < 0.012f) {
		g_spin.omega = {0.f, 0.f, 0.f};
		return;
	}
	spinCard(g_spin.omega, speed * dt);
	g_spin.omega *= std::exp(-0.25f * dt);
}

glm::vec3 cardToWorld(glm::vec2 mm, float z, bool mirrorX) {
	glm::vec3 local{mm.x - kCardW * 0.5f, mm.y - kCardH * 0.5f, z};
	if (mirrorX) {
		local.x = -local.x;
	}
	return cardRotation() * local;
}

bool projectCard(const rigkit::ecs::CCamera& cam, const rigkit::ecs::CTransform& xf, glm::vec2 mm,
				 float z, float viewW, float viewH, bool mirrorX, glm::vec2& outPx) {
	return rigkit::ecs::CCamera::projectToViewport(cam, xf, cardToWorld(mm, z, mirrorX), viewW,
												  viewH, outPx);
}

void emitProjected(const std::vector<StrokeRun>& runs, const rigkit::ecs::CCamera& cam,
				   const rigkit::ecs::CTransform& xf, float viewW, float viewH, float z,
				   bool mirrorX, float pxPerMm, std::vector<glm::vec2>& pts,
				   std::vector<glm::vec4>& cols, std::vector<float>& widths) {
	for (const auto& run : runs) {
		const float wpx = std::max(1.1f, run.widthMm * pxPerMm);
		for (size_t i = 1; i < run.pts.size(); ++i) {
			glm::vec2 a;
			glm::vec2 b;
			if (!projectCard(cam, xf, run.pts[i - 1], z, viewW, viewH, mirrorX, a) ||
				!projectCard(cam, xf, run.pts[i], z, viewW, viewH, mirrorX, b)) {
				continue;
			}
			if (glm::length(b - a) < 0.4f) {
				continue;
			}
			pts.push_back(a);
			pts.push_back(b);
			cols.push_back(run.color);
			cols.push_back(run.color);
			widths.push_back(wpx);
		}
	}
}

void uploadColored(IRenderer& r, GpuMeshId& id, const std::vector<glm::vec2>& pts,
				   const std::vector<glm::vec4>& cols) {
	if (!id) {
		id = r.createGpuMesh(true);
	}
	if (!id || pts.size() < 2) {
		return;
	}
	GpuMeshData data;
	data.positions = pts.data();
	data.positionCount = pts.size();
	data.colors = cols.data();
	data.colorCount = cols.size();
	data.mode = GpuMeshMode::Lines;
	r.updateGpuMesh(id, data);
}

int g_fpsShown = 0;
int g_fpsFrames = 0;
float g_fpsAge = 0.f;

using Stroke = std::vector<glm::vec2>;
using Glyph = std::vector<Stroke>;

const Glyph* fpsGlyph(char c) {
	static const Glyph g0 = {{{0.18f, 0.10f},
							  {0.82f, 0.10f},
							  {0.90f, 0.20f},
							  {0.90f, 0.80f},
							  {0.82f, 0.90f},
							  {0.18f, 0.90f},
							  {0.10f, 0.80f},
							  {0.10f, 0.20f},
							  {0.18f, 0.10f}}};
	static const Glyph g1 = {{{0.32f, 0.28f}, {0.52f, 0.10f}, {0.52f, 0.90f}},
							 {{0.28f, 0.90f}, {0.76f, 0.90f}}};
	static const Glyph g2 = {{{0.12f, 0.28f},
							  {0.16f, 0.16f},
							  {0.32f, 0.10f},
							  {0.70f, 0.10f},
							  {0.86f, 0.16f},
							  {0.88f, 0.30f},
							  {0.70f, 0.42f},
							  {0.16f, 0.68f},
							  {0.12f, 0.90f},
							  {0.88f, 0.90f}}};
	static const Glyph g3 = {{{0.14f, 0.14f},
							  {0.72f, 0.10f},
							  {0.86f, 0.22f},
							  {0.86f, 0.38f},
							  {0.62f, 0.48f},
							  {0.28f, 0.48f}},
							 {{0.62f, 0.48f},
							  {0.88f, 0.58f},
							  {0.88f, 0.76f},
							  {0.72f, 0.90f},
							  {0.18f, 0.88f},
							  {0.12f, 0.76f}}};
	static const Glyph g4 = {{{0.72f, 0.10f}, {0.18f, 0.58f}, {0.88f, 0.58f}},
							 {{0.68f, 0.10f}, {0.68f, 0.90f}}};
	static const Glyph g5 = {{{0.86f, 0.10f},
							  {0.18f, 0.10f},
							  {0.16f, 0.44f},
							  {0.68f, 0.42f},
							  {0.88f, 0.54f},
							  {0.86f, 0.78f},
							  {0.68f, 0.90f},
							  {0.22f, 0.88f},
							  {0.12f, 0.74f}}};
	static const Glyph g6 = {{{0.78f, 0.12f},
							  {0.30f, 0.12f},
							  {0.12f, 0.30f},
							  {0.12f, 0.78f},
							  {0.24f, 0.90f},
							  {0.72f, 0.90f},
							  {0.88f, 0.76f},
							  {0.86f, 0.56f},
							  {0.70f, 0.46f},
							  {0.14f, 0.50f}}};
	static const Glyph g7 = {{{0.12f, 0.12f}, {0.88f, 0.12f}, {0.38f, 0.90f}}};
	static const Glyph g8 = {{{0.22f, 0.48f},
							  {0.14f, 0.28f},
							  {0.22f, 0.10f},
							  {0.78f, 0.10f},
							  {0.86f, 0.28f},
							  {0.78f, 0.48f},
							  {0.22f, 0.48f},
							  {0.14f, 0.70f},
							  {0.22f, 0.90f},
							  {0.78f, 0.90f},
							  {0.86f, 0.70f},
							  {0.78f, 0.48f}}};
	static const Glyph g9 = {{{0.22f, 0.88f},
							  {0.70f, 0.88f},
							  {0.88f, 0.70f},
							  {0.88f, 0.22f},
							  {0.76f, 0.10f},
							  {0.28f, 0.10f},
							  {0.12f, 0.24f},
							  {0.14f, 0.44f},
							  {0.30f, 0.54f},
							  {0.86f, 0.50f}}};
	static const Glyph gf = {{{0.22f, 0.90f}, {0.22f, 0.18f}, {0.32f, 0.10f}, {0.86f, 0.10f}},
							 {{0.22f, 0.48f}, {0.70f, 0.48f}}};
	static const Glyph gp = {{{0.20f, 0.90f}, {0.20f, 0.10f}, {0.70f, 0.10f}, {0.86f, 0.22f},
							  {0.86f, 0.40f}, {0.70f, 0.52f}, {0.20f, 0.52f}}};
	static const Glyph gs = {{{0.80f, 0.16f},
							  {0.70f, 0.10f},
							  {0.28f, 0.10f},
							  {0.14f, 0.22f},
							  {0.20f, 0.38f},
							  {0.78f, 0.58f},
							  {0.86f, 0.74f},
							  {0.72f, 0.90f},
							  {0.26f, 0.90f},
							  {0.14f, 0.80f}}};
	switch (c) {
	case '0':
		return &g0;
	case '1':
		return &g1;
	case '2':
		return &g2;
	case '3':
		return &g3;
	case '4':
		return &g4;
	case '5':
		return &g5;
	case '6':
		return &g6;
	case '7':
		return &g7;
	case '8':
		return &g8;
	case '9':
		return &g9;
	case 'f':
		return &gf;
	case 'p':
		return &gp;
	case 's':
		return &gs;
	default:
		return nullptr;
	}
}

void emitPairs(std::vector<glm::vec2>& segs, const std::vector<glm::vec2>& pts) {
	for (size_t i = 1; i < pts.size(); ++i) {
		if (glm::length(pts[i] - pts[i - 1]) < 1e-4f) {
			continue;
		}
		segs.push_back(pts[i - 1]);
		segs.push_back(pts[i]);
	}
}

void drawFps(IRenderer& r, int instantFps, float dt) {
	if (dt > 0.f) {
		++g_fpsFrames;
		g_fpsAge += dt;
		if (g_fpsAge >= 0.25f) {
			g_fpsShown = static_cast<int>(static_cast<float>(g_fpsFrames) / g_fpsAge + 0.5f);
			g_fpsAge = 0.f;
			g_fpsFrames = 0;
		}
	}
	if (g_fpsShown <= 0) {
		g_fpsShown = instantFps;
	}
	if (g_fpsShown <= 0) {
		return;
	}
	char buf[16];
	std::snprintf(buf, sizeof(buf), "%d fps", g_fpsShown);
	const float glyphW = 16.f;
	const float glyphH = 26.f;
	const float gap = 5.f;
	const float pad = 10.f;
	const size_t n = std::strlen(buf);
	const float boxW = pad * 2.f + static_cast<float>(n) * (glyphW + gap) - gap;
	const float boxH = pad * 2.f + glyphH;
	const float x0 = 20.f;
	const float y0 = 16.f;
	r.resetMatrix();
	r.drawRect(x0, y0, boxW, boxH, Paint::fill({0.02f, 0.02f, 0.03f, 0.78f}));
	std::vector<glm::vec2> segs;
	float x = x0 + pad;
	const float y = y0 + pad;
	for (size_t i = 0; i < n; ++i) {
		const Glyph* g = fpsGlyph(buf[i]);
		if (g) {
			for (const auto& stroke : *g) {
				std::vector<glm::vec2> pts;
				pts.reserve(stroke.size());
				for (const auto& u : stroke) {
					pts.push_back({x + u.x * glyphW, y + u.y * glyphH});
				}
				emitPairs(segs, pts);
			}
		}
		x += glyphW + gap;
	}
	if (!segs.empty()) {
		r.drawLines(segs, Paint::stroke({0.93f, 0.94f, 0.95f, 1.f}, 2.2f));
	}
}

std::vector<StrokeRun> g_frontRuns;
std::vector<StrokeRun> g_backRuns;
std::vector<StrokeRun> g_starRuns;
std::vector<StrokeRun> g_solidRuns;
std::vector<glm::vec2> g_cardOutline;
GpuMeshId g_inkMesh;
GpuMeshId g_motionMesh;
entt::entity g_cam = entt::null;
float g_wheel = 0.f;

void onScroll(GLFWwindow*, double, double yoff) {
	g_wheel += static_cast<float>(yoff);
}

void drawFaceFill(IRenderer& r, const rigkit::ecs::CCamera& cam, const rigkit::ecs::CTransform& xf,
				  float viewW, float viewH, float z, bool mirrorX, const glm::vec4& stock) {
	std::vector<glm::vec2> poly;
	poly.reserve(g_cardOutline.size());
	for (const auto& p : g_cardOutline) {
		glm::vec2 px;
		if (!projectCard(cam, xf, p, z, viewW, viewH, mirrorX, px)) {
			return;
		}
		poly.push_back(px);
	}
	if (poly.size() >= 3) {
		r.drawPolygon(poly, Paint::fill(stock));
	}
}

void drawFaceInk(const std::vector<StrokeRun>& pattern, const std::vector<StrokeRun>& motion,
				 const rigkit::ecs::CCamera& cam, const rigkit::ecs::CTransform& xf, float viewW,
				 float viewH, float z, bool mirrorX, float pxPerMm, std::vector<glm::vec2>& inkPts,
				 std::vector<glm::vec4>& inkCols, std::vector<glm::vec2>& motPts,
				 std::vector<glm::vec4>& motCols) {
	std::vector<float> unused;
	emitProjected(pattern, cam, xf, viewW, viewH, z, mirrorX, pxPerMm, inkPts, inkCols, unused);
	unused.clear();
	emitProjected(motion, cam, xf, viewW, viewH, z, mirrorX, pxPerMm, motPts, motCols, unused);
}

} // namespace

void PathsApp::setup() {
	m_engine->setClearColor(0.05f, 0.055f, 0.07f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigSystems>();
	packs->registerPack<rigkit::rigPlotComponent>();
	packs->initAll();
	packs->setupAll();

	auto* ecs = m_engine->getECSManager();
	if (!ecs) {
		return;
	}

	rigkit::ecs::CArtboard board;
	board.id = "card";
	board.name = "The Star";
	board.size = {kCardW, kCardH};
	board.originAnchor = rigkit::plot::kAnchorBottomLeft;
	board.color = kStockFront;
	board.visible = true;

	rigkit::ecs::CPlotDoc doc;
	doc.name = "the-star";
	doc.docId = 1;
	doc.workspaceId = board.id;

	auto docEntity = ecs->createEntity("plot-doc");
	ecs->addComponent<rigkit::ecs::CPlotDoc>(docEntity, doc);

	auto boardEntity = ecs->createEntity("artboard");
	ecs->addComponent<rigkit::ecs::CArtboard>(boardEntity, board);

	CPaths front = buildFront();
	CPaths back = buildBack();
	CPaths star;
	CPaths solid;
	const auto& starT = starTopo();
	const auto& icosa = icosaTopo();
	writeBag(star,
			 projectEdges(starT.verts, starT.edges, {kCardW * 0.5f, kCardH * 0.5f + 6.f}, 30.f, 0.f,
						  0.4f, kCopper),
			 0.95f);
	writeBag(solid,
			 projectEdges(icosa.verts, icosa.edges, {kCardW * 0.5f, kCardH * 0.5f}, 18.f, 0.f, 0.5f,
						  kMoon),
			 0.75f);

	addLayer(*ecs, 0, "Front", kGold, front);
	addLayer(*ecs, 1, "Star", kCopper, std::move(star));
	addLayer(*ecs, 2, "Back", kGold, back);
	addLayer(*ecs, 3, "Solid", kMoon, std::move(solid));

	flattenBag(g_frontRuns, front, kGold);
	flattenBag(g_backRuns, back, kGold);
	g_cardOutline = rigkit::plot::flattenPath(roundedRect({0.f, 0.f}, {kCardW, kCardH}, kCorner),
											  kFlatten);

	g_cam = rig::makeOrbitCamera(*ecs, {0.f, 0.f, 0.f}, 320.f, 0.18f, true, "orbit");
	auto& orbit = ecs->getComponent<rigkit::ecs::COrbitDrive>(g_cam);
	orbit.enabled = false;
	orbit.target = {0.f, 0.f, 0.f};
	orbit.yaw = 0.f;
	rig::orbitApply(*ecs, g_cam);
	auto& cam = ecs->getComponent<rigkit::ecs::CCamera>(g_cam);
	cam.nearClip = 2.f;
	cam.farClip = 2500.f;
	cam.fovYDegrees = 38.f;

	if (GLFWwindow* win = m_engine->getWindow()) {
		glfwSetScrollCallback(win, onScroll);
	}

	auto* engine = m_engine;
	ecs->registerSystem("SExamplePresent", rigkit::SystemPhase::Draw, [engine](rigkit::MEcs& e) {
		auto* r = e.getPresentRenderer();
		if (!r || !engine || g_cam == entt::null ||
			!e.hasComponent<rigkit::ecs::CCamera>(g_cam) ||
			!e.hasComponent<rigkit::ecs::CTransform>(g_cam)) {
			return;
		}
		int dw = 0, dh = 0, fw = 0, fh = 0;
		engine->getPresentSize(dw, dh, fw, fh);
		const float viewW = static_cast<float>(dw > 80 ? dw : 1120);
		const float viewH = static_cast<float>(dh > 80 ? dh : 760);
		const auto& cam = e.getComponent<rigkit::ecs::CCamera>(g_cam);
		const auto& xf = e.getComponent<rigkit::ecs::CTransform>(g_cam);
		glm::vec2 top;
		glm::vec2 bot;
		const bool haveScale =
			projectCard(cam, xf, {kCardW * 0.5f, kCardH}, kHalfT, viewW, viewH, false, top) &&
			projectCard(cam, xf, {kCardW * 0.5f, 0.f}, kHalfT, viewW, viewH, false, bot);
		const float pxPerMm = haveScale ? std::max(0.4f, glm::length(top - bot) / kCardH) : 2.f;
		const glm::vec3 frontN = cardRotation() * glm::vec3{0.f, 0.f, 1.f};
		const bool frontFirst = glm::dot(frontN, xf.position) > 0.f;

		auto drawFace = [&](bool front) {
			const float z = front ? kHalfT : -kHalfT;
			const bool mirror = !front;
			drawFaceFill(*r, cam, xf, viewW, viewH, z, mirror, front ? kStockFront : kStockBack);
		};
		if (frontFirst) {
			drawFace(false);
			drawFace(true);
		} else {
			drawFace(true);
			drawFace(false);
		}

		std::vector<glm::vec2> inkPts;
		std::vector<glm::vec4> inkCols;
		std::vector<glm::vec2> motPts;
		std::vector<glm::vec4> motCols;
		auto emitFace = [&](bool front) {
			const float z = front ? kHalfT : -kHalfT;
			const bool mirror = !front;
			drawFaceInk(front ? g_frontRuns : g_backRuns, front ? g_starRuns : g_solidRuns, cam, xf,
						viewW, viewH, z, mirror, pxPerMm, inkPts, inkCols, motPts, motCols);
		};
		if (frontFirst) {
			emitFace(false);
			emitFace(true);
		} else {
			emitFace(true);
			emitFace(false);
		}

		r->resetMatrix();
		uploadColored(*r, g_inkMesh, inkPts, inkCols);
		uploadColored(*r, g_motionMesh, motPts, motCols);
		if (g_inkMesh) {
			r->drawGpuMesh(g_inkMesh, Paint::stroke(kGold, std::max(1.2f, 0.45f * pxPerMm)));
		}
		if (g_motionMesh) {
			r->drawGpuMesh(g_motionMesh, Paint::stroke(kCopper, std::max(1.4f, 0.85f * pxPerMm)));
		}
		drawFps(*r, engine->getCurrentFrameRate(), engine->getDeltaTime());
	});
}

void PathsApp::update(float dt) {
	m_turn += dt;
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs) {
		return;
	}

	if (GLFWwindow* win = m_engine->getWindow()) {
		double mx = 0.0;
		double my = 0.0;
		glfwGetCursorPos(win, &mx, &my);
		const float x = static_cast<float>(mx);
		const float y = static_cast<float>(my);
		int ww = 0;
		int wh = 0;
		glfwGetWindowSize(win, &ww, &wh);
		const bool down = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
		if (down) {
			if (!g_spin.dragging) {
				g_spin.dragging = true;
				g_spin.lastX = x;
				g_spin.lastY = y;
				g_spin.omega = {0.f, 0.f, 0.f};
			} else {
				dragCard(*ecs, g_cam, x, y, static_cast<float>(std::max(ww, 1)),
						 static_cast<float>(std::max(wh, 1)), dt);
			}
		} else {
			if (g_spin.dragging) {
				g_spin.dragging = false;
			}
			coastCard(dt);
		}

		if (std::fabs(g_wheel) > 1e-4f && ecs->hasComponent<rigkit::ecs::COrbitDrive>(g_cam)) {
			auto& orbit = ecs->getComponent<rigkit::ecs::COrbitDrive>(g_cam);
			orbit.target = {0.f, 0.f, 0.f};
			orbit.radius *= g_wheel > 0.f ? 0.9f : 1.1f;
			orbit.radius = std::clamp(orbit.radius, 180.f, 720.f);
			rig::orbitApply(*ecs, g_cam);
		}
		g_wheel = 0.f;
	}

	const auto& star = starTopo();
	const auto& icosa = icosaTopo();
	const glm::vec2 starC{kCardW * 0.5f, kCardH * 0.5f + 6.f};
	const glm::vec2 solidC{kCardW * 0.5f, kCardH * 0.5f};
	auto starSegs =
		projectEdges(star.verts, star.edges, starC, 30.f, m_turn * 0.55f, 0.4f + m_turn * 0.31f,
					 kCopper);
	auto solidSegs = projectEdges(icosa.verts, icosa.edges, solidC, 18.f, m_turn * 0.38f,
								  0.55f + m_turn * 0.22f, kMoon);
	flattenEdges(g_starRuns, starSegs, 0.95f);
	flattenEdges(g_solidRuns, solidSegs, 0.75f);
	for (auto [e, layer, bag] : ecs->view<rigkit::ecs::CPlotLayer, CPaths>().each()) {
		(void)e;
		if (layer.name == "Star") {
			writeBag(bag, starSegs, 0.95f);
		} else if (layer.name == "Solid") {
			writeBag(bag, solidSegs, 0.75f);
		}
	}
}
