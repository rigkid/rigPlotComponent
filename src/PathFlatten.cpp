#include "PathFlatten.h"
#include <cmath>

namespace rigkit {
namespace plot {
namespace {

void subdivideCubic(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2,
					const glm::vec2& p3, float tol, std::vector<glm::vec2>& out, int depth) {
	const glm::vec2 mid = (p0 + p3) * 0.5f;
	const glm::vec2 ctrl = (p1 + p2) * 0.5f;
	if (depth > 12 || glm::length(ctrl - mid) <= tol) {
		out.push_back(p3);
		return;
	}
	const glm::vec2 p01 = (p0 + p1) * 0.5f;
	const glm::vec2 p12 = (p1 + p2) * 0.5f;
	const glm::vec2 p23 = (p2 + p3) * 0.5f;
	const glm::vec2 p012 = (p01 + p12) * 0.5f;
	const glm::vec2 p123 = (p12 + p23) * 0.5f;
	const glm::vec2 p0123 = (p012 + p123) * 0.5f;
	subdivideCubic(p0, p01, p012, p0123, tol, out, depth + 1);
	subdivideCubic(p0123, p123, p23, p3, tol, out, depth + 1);
}

void subdivideQuad(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2, float tol,
				   std::vector<glm::vec2>& out, int depth) {
	const glm::vec2 mid = (p0 + p2) * 0.5f;
	if (depth > 12 || glm::length(p1 - mid) <= tol) {
		out.push_back(p2);
		return;
	}
	const glm::vec2 p01 = (p0 + p1) * 0.5f;
	const glm::vec2 p12 = (p1 + p2) * 0.5f;
	const glm::vec2 p012 = (p01 + p12) * 0.5f;
	subdivideQuad(p0, p01, p012, tol, out, depth + 1);
	subdivideQuad(p012, p12, p2, tol, out, depth + 1);
}

/** @brief Subdivide cubic while tagging each emitted point with blend t in [0,1]. */
void subdivideCubicZ(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2,
					 const glm::vec2& p3, float tol, float t0, float t1,
					 std::vector<glm::vec2>& outPts, std::vector<float>& outT, int depth) {
	const glm::vec2 mid = (p0 + p3) * 0.5f;
	const glm::vec2 ctrl = (p1 + p2) * 0.5f;
	if (depth > 12 || glm::length(ctrl - mid) <= tol) {
		outPts.push_back(p3);
		outT.push_back(t1);
		return;
	}
	const glm::vec2 p01 = (p0 + p1) * 0.5f;
	const glm::vec2 p12 = (p1 + p2) * 0.5f;
	const glm::vec2 p23 = (p2 + p3) * 0.5f;
	const glm::vec2 p012 = (p01 + p12) * 0.5f;
	const glm::vec2 p123 = (p12 + p23) * 0.5f;
	const glm::vec2 p0123 = (p012 + p123) * 0.5f;
	const float tm = 0.5f * (t0 + t1);
	subdivideCubicZ(p0, p01, p012, p0123, tol, t0, tm, outPts, outT, depth + 1);
	subdivideCubicZ(p0123, p123, p23, p3, tol, tm, t1, outPts, outT, depth + 1);
}

void subdivideQuadZ(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2, float tol,
					float t0, float t1, std::vector<glm::vec2>& outPts, std::vector<float>& outT,
					int depth) {
	const glm::vec2 mid = (p0 + p2) * 0.5f;
	if (depth > 12 || glm::length(p1 - mid) <= tol) {
		outPts.push_back(p2);
		outT.push_back(t1);
		return;
	}
	const glm::vec2 p01 = (p0 + p1) * 0.5f;
	const glm::vec2 p12 = (p1 + p2) * 0.5f;
	const glm::vec2 p012 = (p01 + p12) * 0.5f;
	const float tm = 0.5f * (t0 + t1);
	subdivideQuadZ(p0, p01, p012, tol, t0, tm, outPts, outT, depth + 1);
	subdivideQuadZ(p012, p12, p2, tol, tm, t1, outPts, outT, depth + 1);
}

} // namespace

std::vector<glm::vec2> flattenPath(const ecs::CPath& path, float tolMm) {
	std::vector<glm::vec2> out;
	for (const auto& contour : flattenPathContours(path, tolMm)) {
		out.insert(out.end(), contour.begin(), contour.end());
	}
	return out;
}

std::vector<float> flattenPathWithDepth(const ecs::CPath& path, const std::vector<float>& zOffsets,
										float tolMm) {
	if (zOffsets.empty()) {
		return {};
	}

	// Collect anchor Z (one per non-Close command), padding with last/0 if short.
	std::vector<float> anchorZ;
	anchorZ.reserve(path.commands.size());
	size_t zi = 0;
	for (const auto& cmd : path.commands) {
		if (cmd.type == ecs::CPath::Cmd::Close) {
			continue;
		}
		anchorZ.push_back(zi < zOffsets.size() ? zOffsets[zi] : (anchorZ.empty() ? 0.f : anchorZ.back()));
		++zi;
	}
	if (anchorZ.empty()) {
		return {};
	}

	std::vector<float> out;
	glm::vec2 cur{0.f, 0.f};
	glm::vec2 start{0.f, 0.f};
	float curZ = anchorZ.front();
	float startZ = curZ;
	bool hasStart = false;
	size_t anchor = 0;
	const float tol = tolMm > 0.f ? tolMm : 0.25f;

	auto emit = [&](float z) { out.push_back(z); };

	for (const auto& cmd : path.commands) {
		using Cmd = ecs::CPath::Cmd;
		switch (cmd.type) {
		case Cmd::MoveTo:
			cur = cmd.p;
			start = cur;
			curZ = anchor < anchorZ.size() ? anchorZ[anchor] : curZ;
			startZ = curZ;
			hasStart = true;
			++anchor;
			emit(curZ);
			break;
		case Cmd::LineTo: {
			const float z1 = anchor < anchorZ.size() ? anchorZ[anchor] : curZ;
			++anchor;
			cur = cmd.p;
			curZ = z1;
			emit(z1);
			break;
		}
		case Cmd::CubicTo: {
			const float z1 = anchor < anchorZ.size() ? anchorZ[anchor] : curZ;
			++anchor;
			std::vector<glm::vec2> pts;
			std::vector<float> ts;
			subdivideCubicZ(cur, cmd.c1, cmd.c2, cmd.p, tol, 0.f, 1.f, pts, ts, 0);
			for (size_t i = 0; i < pts.size(); ++i) {
				emit(curZ + (z1 - curZ) * ts[i]);
			}
			cur = cmd.p;
			curZ = z1;
			break;
		}
		case Cmd::QuadTo: {
			const float z1 = anchor < anchorZ.size() ? anchorZ[anchor] : curZ;
			++anchor;
			std::vector<glm::vec2> pts;
			std::vector<float> ts;
			subdivideQuadZ(cur, cmd.c1, cmd.p, tol, 0.f, 1.f, pts, ts, 0);
			for (size_t i = 0; i < pts.size(); ++i) {
				emit(curZ + (z1 - curZ) * ts[i]);
			}
			cur = cmd.p;
			curZ = z1;
			break;
		}
		case Cmd::Close:
			if (hasStart && glm::length(cur - start) > 1e-5f) {
				emit(startZ);
				cur = start;
				curZ = startZ;
			}
			hasStart = false;
			break;
		}
	}

	// Contours are concatenated the same way as flattenPath — Close flushes a
	// contour but we keep emitting into one array (matches flattenPath concat).
	return out;
}

std::vector<std::vector<glm::vec2>> flattenPathContours(const ecs::CPath& path, float tolMm) {
	std::vector<std::vector<glm::vec2>> contours;
	std::vector<glm::vec2> curPoly;
	glm::vec2 cur{0.f, 0.f};
	glm::vec2 start{0.f, 0.f};
	bool hasStart = false;
	const float tol = tolMm > 0.f ? tolMm : 0.25f;

	auto flush = [&] {
		if (curPoly.size() >= 2) {
			contours.push_back(std::move(curPoly));
		}
		curPoly.clear();
		hasStart = false;
	};

	for (const auto& cmd : path.commands) {
		using Cmd = ecs::CPath::Cmd;
		switch (cmd.type) {
		case Cmd::MoveTo:
			flush();
			cur = cmd.p;
			start = cur;
			hasStart = true;
			curPoly.push_back(cur);
			break;
		case Cmd::LineTo:
			cur = cmd.p;
			curPoly.push_back(cur);
			break;
		case Cmd::CubicTo:
			subdivideCubic(cur, cmd.c1, cmd.c2, cmd.p, tol, curPoly, 0);
			cur = cmd.p;
			break;
		case Cmd::QuadTo:
			subdivideQuad(cur, cmd.c1, cmd.p, tol, curPoly, 0);
			cur = cmd.p;
			break;
		case Cmd::Close:
			if (hasStart && glm::length(cur - start) > 1e-5f) {
				curPoly.push_back(start);
				cur = start;
			}
			flush();
			break;
		}
	}
	flush();
	return contours;
}

std::vector<std::vector<glm::vec2>> flattenPaths(const ecs::CPaths& paths, float tolMm) {
	std::vector<std::vector<glm::vec2>> out;
	out.reserve(paths.paths.size());
	for (const auto& p : paths.paths) {
		out.push_back(flattenPath(p, tolMm));
	}
	return out;
}

namespace {

float polylineLength(const std::vector<glm::vec2>& pts) {
	float sum = 0.f;
	for (size_t i = 1; i < pts.size(); ++i) {
		sum += glm::length(pts[i] - pts[i - 1]);
	}
	return sum;
}

} // namespace

PathTravelStats measurePaths(const ecs::CPaths& paths, float flattenTolMm) {
	PathTravelStats s;
	s.pathCount = static_cast<int>(paths.paths.size());
	glm::vec2 prevTip{0.f, 0.f};
	bool haveTip = false;
	for (size_t i = 0; i < paths.paths.size(); ++i) {
		const auto poly = flattenPath(paths.paths[i], flattenTolMm);
		if (poly.empty()) {
			continue;
		}
		if (haveTip) {
			s.travelMm += glm::length(poly.front() - prevTip);
		}
		const float len = polylineLength(poly);
		if (paths.isTravel(i)) {
			s.travelMm += len;
		} else {
			s.drawMm += len;
			++s.drawPathCount;
		}
		prevTip = poly.back();
		haveTip = true;
	}
	return s;
}

} // namespace plot
} // namespace rigkit
