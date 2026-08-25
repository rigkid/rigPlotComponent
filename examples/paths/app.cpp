#include "app.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "ecs/SystemRegistry.h"
#include "rendering/IRenderer.h"
#include "packs/rigComponent/src/PathEllipticArc.h"
#include "packs/rigComponent/src/rig.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigPlotComponent/src/CArtboard.h"
#include "packs/rigPlotComponent/src/CBed.h"
#include "packs/rigPlotComponent/src/CBedView.h"
#include "packs/rigPlotComponent/src/CBorderSettings.h"
#include "packs/rigPlotComponent/src/CCropmarkSettings.h"
#include "packs/rigPlotComponent/src/CPaths.h"
#include "packs/rigPlotComponent/src/CPlotDoc.h"
#include "packs/rigPlotComponent/src/CPlotLayer.h"
#include "packs/rigPlotComponent/src/PathFlatten.h"
#include "packs/rigPlotComponent/src/rigPlotComponent.h"
#include "packs/rigSystems/src/rigSystems.h"
#include "Vase.h"
#include "rigVaseRenderer.h"

namespace {

using Cmd = rigkit::ecs::CPath::Cmd;
using rigkit::ecs::CPath;
using rigkit::ecs::CPaths;

constexpr float kPi = 3.14159265f;
constexpr float kSheetW = 210.f;
constexpr float kSheetH = 148.f;
constexpr float kMarginPx = 48.f;
constexpr glm::vec4 kInkFrame{0.16f, 0.24f, 0.36f, 1.f};
constexpr glm::vec4 kInkStar{0.78f, 0.28f, 0.16f, 1.f};
constexpr glm::vec4 kInkSolid{0.10f, 0.42f, 0.40f, 1.f};
constexpr glm::vec2 kStarC{58.f, 72.f};
constexpr glm::vec2 kSolidC{148.f, 72.f};
constexpr float kStarR = 36.f;
constexpr float kSolidR = 40.f;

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

void resetBag(CPaths& bag) {
	bag.clear();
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

void pushCropL(CPaths& bag, glm::vec2 corner, glm::vec2 inward, float length, float widthMm) {
	const glm::vec2 a = corner + glm::vec2{inward.x * length, 0.f};
	const glm::vec2 b = corner + glm::vec2{0.f, inward.y * length};
	pushPath(bag, line(a, corner), widthMm);
	pushPath(bag, line(corner, b), widthMm);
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
	const float k = 0.38f + 0.62f * t;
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

void writeProjected(CPaths& bag, const std::vector<glm::vec3>& local,
					const std::vector<std::pair<int, int>>& edges, glm::vec2 center, float radius,
					float yaw, float pitch, const glm::vec4& ink, float widthMm) {
	resetBag(bag);
	pushEdges(bag, projectEdges(local, edges, center, radius, yaw, pitch, ink), widthMm);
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

void writeStar(CPaths& bag, glm::vec2 center, float radius, float t, const glm::vec4& ink) {
	const auto& topo = starTopo();
	writeProjected(bag, topo.verts, topo.edges, center, radius, t * 0.55f, 0.4f + t * 0.31f, ink,
				   0.95f);
}

void writeIcosahedron(CPaths& bag, glm::vec2 center, float radius, float t, const glm::vec4& ink) {
	const auto& topo = icosaTopo();
	writeProjected(bag, topo.verts, topo.edges, center, radius, t * 0.38f, 0.55f + t * 0.22f, ink,
				   0.85f);
}

int g_fpsShown = 0;
int g_fpsFrames = 0;
float g_fpsAge = 0.f;

using Stroke = std::vector<glm::vec2>;
using Glyph = std::vector<Stroke>;

const Glyph* fpsGlyph(char c) {
	// Unit box, y-down. Stroke digits so 2 and 0 stay readable — the old 3x5
	// pixel cells were 6x10 px and lost those two shapes.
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

float framebufferScale(int designW, int fbW) {
	if (designW < 1 || fbW < 1) {
		return 1.f;
	}
	return std::max(1.f, static_cast<float>(fbW) / static_cast<float>(designW));
}

float flattenTolMm(float scalePxPerMm, float dpi) {
	const float pxPerMm = scalePxPerMm * std::max(dpi, 1.f);
	if (pxPerMm < 1.f) {
		return 0.04f;
	}
	// ~0.2 framebuffer pixels of chord error so 4K corners stay smooth.
	return std::clamp(0.2f / pxPerMm, 0.012f, 0.06f);
}

std::vector<rigkit::vase::Run> g_frameRuns;
std::vector<rigkit::vase::Run> g_motionRuns;
GpuMeshId g_frameMesh;
GpuMeshId g_motionMesh;
bool g_frameMeshDirty = true;
int g_cacheDw = 0;
int g_cacheDh = 0;
int g_cacheFw = 0;
int g_cacheFh = 0;

void flattenBag(std::vector<rigkit::vase::Run>& out, const CPaths& bag, const glm::vec4& layerColor,
				const rigkit::ecs::CBedView& view, float tolMm) {
	out.clear();
	for (size_t i = 0; i < bag.paths.size(); ++i) {
		glm::vec4 color = layerColor;
		if (i < bag.pathColors.size() && bag.pathColors[i].a > 0.f) {
			color = bag.pathColors[i];
		}
		const float widthPx = std::max(1.f, bag.strokeWidth(i, 1.f) * view.scalePxPerMm);
		const auto contours = rigkit::plot::flattenPathContours(bag.paths[i], tolMm);
		auto pushPoly = [&](const std::vector<glm::vec2>& mm) {
			rigkit::vase::Run run;
			run.color = color;
			run.width = widthPx;
			run.points.reserve(mm.size());
			for (const auto& p : mm) {
				run.points.push_back(view.mmToPx(p));
			}
			if (run.points.size() >= 2) {
				out.push_back(std::move(run));
			}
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

void appendEdgeRuns(std::vector<rigkit::vase::Run>& out, const std::vector<EdgeSeg>& segs,
					const rigkit::ecs::CBedView& view, float widthMm) {
	const float widthPx = std::max(1.f, widthMm * view.scalePxPerMm);
	out.reserve(out.size() + segs.size());
	for (const auto& s : segs) {
		rigkit::vase::Run run;
		run.color = s.color;
		run.width = widthPx;
		run.points = {view.mmToPx(s.a), view.mmToPx(s.b)};
		out.push_back(std::move(run));
	}
}

void runsToLines(const std::vector<rigkit::vase::Run>& runs, std::vector<glm::vec2>& pts,
				 std::vector<glm::vec4>& cols) {
	pts.clear();
	cols.clear();
	size_t segs = 0;
	for (const auto& run : runs) {
		if (run.points.size() >= 2) {
			segs += run.points.size() - 1;
		}
	}
	pts.reserve(segs * 2);
	cols.reserve(segs * 2);
	for (const auto& run : runs) {
		for (size_t i = 1; i < run.points.size(); ++i) {
			if (glm::length(run.points[i] - run.points[i - 1]) < 1e-4f) {
				continue;
			}
			pts.push_back(run.points[i - 1]);
			pts.push_back(run.points[i]);
			cols.push_back(run.color);
			cols.push_back(run.color);
		}
	}
}

void uploadRuns(IRenderer& r, GpuMeshId& id, const std::vector<rigkit::vase::Run>& runs,
				bool dynamic) {
	if (!id) {
		id = r.createGpuMesh(dynamic);
	}
	if (!id) {
		return;
	}
	std::vector<glm::vec2> pts;
	std::vector<glm::vec4> cols;
	runsToLines(runs, pts, cols);
	if (pts.size() < 2) {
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

void drawMesh(IRenderer& r, GpuMeshId id) {
	if (!id) {
		return;
	}
	r.drawGpuMesh(id, Paint::stroke({1.f, 1.f, 1.f, 1.f}, 1.6f));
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

int presentWidth(rigkit::RigKitEngine& engine, int fallback) {
	int dw = 0, dh = 0, fw = 0, fh = 0;
	engine.getPresentSize(dw, dh, fw, fh);
	(void)dh;
	(void)fw;
	(void)fh;
	return dw > 80 ? dw : fallback;
}

int presentHeight(rigkit::RigKitEngine& engine, int fallback) {
	int dw = 0, dh = 0, fw = 0, fh = 0;
	engine.getPresentSize(dw, dh, fw, fh);
	(void)dw;
	(void)fw;
	(void)fh;
	return dh > 80 ? dh : fallback;
}

void layoutSheet(rigkit::MEcs& ecs, float winW, float winH, float dpi) {
	const float scale = std::min((winW - kMarginPx * 2.f) / kSheetW, (winH - kMarginPx * 2.f) / kSheetH);
	const float paperW = kSheetW * scale;
	const float paperH = kSheetH * scale;
	const float paperX = (winW - paperW) * 0.5f;
	const float paperY = (winH - paperH) * 0.5f;

	rigkit::ecs::CBedView view;
	view.scalePxPerMm = scale;
	view.originPx = {paperX, paperY + paperH};
	view.yUp = true;
	for (auto [e, bedView] : ecs.view<rigkit::ecs::CBedView>().each()) {
		(void)e;
		bedView = view;
	}
	for (auto [e, rect] : ecs.view<rigkit::ecs::CRectangle>().each()) {
		const std::string name = ecs.entityName(e);
		if (name == "paper") {
			rect.x = paperX;
			rect.y = paperY;
			rect.width = paperW;
			rect.height = paperH;
		} else if (name == "paper-shadow") {
			rect.x = paperX + 10.f;
			rect.y = paperY + 12.f;
			rect.width = paperW;
			rect.height = paperH;
		}
	}
	const float tol = flattenTolMm(scale, dpi);
	for (auto [e, layer, bag] : ecs.view<rigkit::ecs::CPlotLayer, CPaths>().each()) {
		(void)e;
		if (layer.name == "Frame") {
			flattenBag(g_frameRuns, bag, layer.color, view, tol);
			g_frameMeshDirty = true;
		}
	}
}

void syncSheet(rigkit::MEcs& ecs, rigkit::RigKitEngine& engine, int fallbackW, int fallbackH) {
	int dw = 0, dh = 0, fw = 0, fh = 0;
	engine.getPresentSize(dw, dh, fw, fh);
	if (dw == g_cacheDw && dh == g_cacheDh && fw == g_cacheFw && fh == g_cacheFh &&
		!g_frameRuns.empty()) {
		return;
	}
	g_cacheDw = dw;
	g_cacheDh = dh;
	g_cacheFw = fw;
	g_cacheFh = fh;
	const float winW = static_cast<float>(dw > 80 ? dw : fallbackW);
	const float winH = static_cast<float>(dh > 80 ? dh : fallbackH);
	layoutSheet(ecs, winW, winH, framebufferScale(dw, fw));
}

} // namespace

void PathsApp::setup() {
	m_engine->setClearColor(0.11f, 0.12f, 0.14f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigSystems>();
	packs->registerPack<rigkit::rigPlotComponent>();
	packs->registerPack<rigkit::rigVaseRenderer>();
	packs->initAll();
	packs->setupAll();

	auto* ecs = m_engine->getECSManager();
	if (!ecs) {
		return;
	}

	const float winW = static_cast<float>(presentWidth(*m_engine, window().width));
	const float winH = static_cast<float>(presentHeight(*m_engine, window().height));

	rigkit::ecs::CArtboard board;
	board.id = "sheet";
	board.name = "Sheet";
	board.size = {210.f, 148.f};
	board.originAnchor = rigkit::plot::kAnchorBottomLeft;
	board.color = {0.96f, 0.93f, 0.86f, 1.f};
	board.visible = true;

	rigkit::ecs::CCropmarkSettings crops;
	crops.enabled = true;
	crops.lengthMm = 8.f;
	crops.insetMm = 5.f;
	crops.outward = false;

	rigkit::ecs::CBorderSettings border;
	border.enabled = true;
	border.insetMm = 10.f;
	border.loopCount = 2;
	border.loopSpacingMm = 3.f;

	const float marginPx = 48.f;
	const float scale = std::min((winW - marginPx * 2.f) / board.size.x,
								 (winH - marginPx * 2.f) / board.size.y);
	const float paperW = board.size.x * scale;
	const float paperH = board.size.y * scale;
	const float paperX = (winW - paperW) * 0.5f;
	const float paperY = (winH - paperH) * 0.5f;

	rigkit::ecs::CBedView view;
	view.scalePxPerMm = scale;
	view.originPx = {paperX, paperY + paperH};
	view.yUp = true;

	rigkit::ecs::CPlotDoc doc;
	doc.name = "paths";
	doc.docId = 1;
	doc.workspaceId = board.id;

	auto docEntity = ecs->createEntity("plot-doc");
	ecs->addComponent<rigkit::ecs::CPlotDoc>(docEntity, doc);
	ecs->addComponent<rigkit::ecs::CCropmarkSettings>(docEntity, crops);
	ecs->addComponent<rigkit::ecs::CBorderSettings>(docEntity, border);

	auto bedEntity = ecs->createEntity("bed");
	ecs->addComponent<rigkit::ecs::CBed>(bedEntity, rigkit::ecs::CBed{});
	ecs->addComponent<rigkit::ecs::CBedView>(bedEntity, view);

	auto boardEntity = ecs->createEntity("artboard");
	ecs->addComponent<rigkit::ecs::CArtboard>(boardEntity, board);

	const glm::vec4 inkFrame = kInkFrame;
	const glm::vec4 inkStar = kInkStar;
	const glm::vec4 inkSolid = kInkSolid;

	const glm::vec2 starC = kStarC;
	const glm::vec2 solidC = kSolidC;
	const float starR = kStarR;
	const float solidR = kSolidR;

	CPaths frame;
	if (border.enabled) {
		for (int i = 0; i < border.loopCount; ++i) {
			const float inset = border.insetMm + static_cast<float>(i) * border.loopSpacingMm;
			const float radius = std::max(2.f, 6.f - static_cast<float>(i) * 1.5f);
			pushPath(frame,
					 roundedRect({inset, inset},
								 {board.size.x - inset * 2.f, board.size.y - inset * 2.f}, radius),
					 i == 0 ? 1.15f : 0.7f);
		}
	}
	if (crops.enabled) {
		const float inset = crops.insetMm;
		const float len = crops.lengthMm;
		const float sign = crops.outward ? -1.f : 1.f;
		pushCropL(frame, {inset, inset}, {sign, sign}, len, 0.85f);
		pushCropL(frame, {board.size.x - inset, inset}, {-sign, sign}, len, 0.85f);
		pushCropL(frame, {inset, board.size.y - inset}, {sign, -sign}, len, 0.85f);
		pushCropL(frame, {board.size.x - inset, board.size.y - inset}, {-sign, -sign}, len, 0.85f);
	}
	pushPath(frame, roundedRect({16.f, 16.f}, {board.size.x - 32.f, board.size.y - 32.f}, 2.f),
			 0.45f, {3.f, 2.f});
	pushPath(frame, circle(starC, starR + 4.f), 0.4f, {2.f, 1.6f});
	pushPath(frame, circle(solidC, solidR + 4.f), 0.4f, {2.f, 1.6f});

	CPaths star;
	writeStar(star, starC, starR, 0.f, inkStar);
	CPaths solid;
	writeIcosahedron(solid, solidC, solidR, 0.f, inkSolid);

	addLayer(*ecs, 0, "Frame", inkFrame, frame);
	addLayer(*ecs, 1, "Star", inkStar, std::move(star));
	addLayer(*ecs, 2, "Solid", inkSolid, std::move(solid));
	int dw = 0, dh = 0, fw = 0, fh = 0;
	m_engine->getPresentSize(dw, dh, fw, fh);
	g_cacheDw = dw;
	g_cacheDh = dh;
	g_cacheFw = fw;
	g_cacheFh = fh;
	flattenBag(g_frameRuns, frame, inkFrame, view,
			   flattenTolMm(view.scalePxPerMm, framebufferScale(dw, fw)));

	rig::makeRect(*ecs, paperX, paperY, paperW, paperH,
				  rig::fill(board.color.r, board.color.g, board.color.b, board.color.a), "paper");
	rig::makeRect(*ecs, paperX + 10.f, paperY + 12.f, paperW, paperH,
				  rig::fill(0.05f, 0.05f, 0.06f, 1.f), "paper-shadow");

	auto* engine = m_engine;
	ecs->registerSystem("SExamplePresent", rigkit::SystemPhase::Draw, [engine](rigkit::MEcs& e) {
		auto* r = e.getPresentRenderer();
		if (!r || !engine) {
			return;
		}
		syncSheet(e, *engine, 1120, 760);
		if (g_frameMeshDirty) {
			uploadRuns(*r, g_frameMesh, g_frameRuns, false);
			g_frameMeshDirty = false;
		}
		drawMesh(*r, g_frameMesh);
		uploadRuns(*r, g_motionMesh, g_motionRuns, true);
		drawMesh(*r, g_motionMesh);
		drawFps(*r, engine->getCurrentFrameRate(), engine->getDeltaTime());
	});
}

void PathsApp::update(float dt) {
	m_turn += dt;
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs) {
		return;
	}
	const rigkit::ecs::CBedView* view = nullptr;
	for (auto [e, bedView] : ecs->view<rigkit::ecs::CBedView>().each()) {
		(void)e;
		view = &bedView;
		break;
	}
	const auto& star = starTopo();
	const auto& icosa = icosaTopo();
	auto starSegs =
		projectEdges(star.verts, star.edges, kStarC, kStarR, m_turn * 0.55f, 0.4f + m_turn * 0.31f,
					 kInkStar);
	auto solidSegs = projectEdges(icosa.verts, icosa.edges, kSolidC, kSolidR, m_turn * 0.38f,
								  0.55f + m_turn * 0.22f, kInkSolid);
	g_motionRuns.clear();
	if (view) {
		appendEdgeRuns(g_motionRuns, starSegs, *view, 0.95f);
		appendEdgeRuns(g_motionRuns, solidSegs, *view, 0.85f);
	}
	auto writeBag = [](CPaths& bag, const std::vector<EdgeSeg>& segs, float widthMm) {
		if (bag.paths.size() != segs.size()) {
			resetBag(bag);
			pushEdges(bag, segs, widthMm);
			return;
		}
		bag.pathColors.resize(segs.size());
		bag.pathStrokeWidths.assign(segs.size(), widthMm);
		for (size_t i = 0; i < segs.size(); ++i) {
			auto& cmds = bag.paths[i].commands;
			if (cmds.size() < 2) {
				resetBag(bag);
				pushEdges(bag, segs, widthMm);
				return;
			}
			cmds[0].p = segs[i].a;
			cmds[1].p = segs[i].b;
			bag.pathColors[i] = segs[i].color;
		}
	};
	for (auto [e, layer, bag] : ecs->view<rigkit::ecs::CPlotLayer, CPaths>().each()) {
		(void)e;
		if (layer.name == "Star") {
			writeBag(bag, starSegs, 0.95f);
		} else if (layer.name == "Solid") {
			writeBag(bag, solidSegs, 0.85f);
		}
	}
}
