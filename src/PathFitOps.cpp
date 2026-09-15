#include "PathFitOps.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace rigkit {
namespace pathEdit {
namespace {

constexpr int kMaxFitDepth = 8;
constexpr float kCornerCos = 0.8480f; // cos(32 deg) - sharper turns stay corners
constexpr float kMinSeg = 1e-5f;

glm::vec2 safeNorm(const glm::vec2& v) {
	const float len = glm::length(v);
	if (len < kMinSeg) {
		return {0.f, 0.f};
	}
	return v / len;
}

std::vector<glm::vec2> cleanRing(const std::vector<glm::vec2>& ring) {
	std::vector<glm::vec2> out;
	out.reserve(ring.size());
	for (const auto& p : ring) {
		if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
			continue;
		}
		if (!out.empty() && glm::length(p - out.back()) < kMinSeg) {
			continue;
		}
		out.push_back(p);
	}
	if (out.size() >= 2 && glm::length(out.front() - out.back()) < kMinSeg) {
		out.pop_back();
	}
	return out;
}

bool collinearSpan(const std::vector<glm::vec2>& pts, int first, int last, float tol) {
	const glm::vec2 a = pts[static_cast<size_t>(first)];
	const glm::vec2 b = pts[static_cast<size_t>(last)];
	const glm::vec2 ab = b - a;
	const float abLen = glm::length(ab);
	if (abLen < kMinSeg) {
		return true;
	}
	const glm::vec2 dir = ab / abLen;
	for (int i = first + 1; i < last; ++i) {
		const glm::vec2 d = pts[static_cast<size_t>(i)] - a;
		const float lat = std::abs(d.x * dir.y - d.y * dir.x);
		if (lat > tol) {
			return false;
		}
	}
	return true;
}

bool isCorner(const glm::vec2& prev, const glm::vec2& cur, const glm::vec2& next) {
	const glm::vec2 a = safeNorm(cur - prev);
	const glm::vec2 b = safeNorm(next - cur);
	if (glm::length(a) < 0.5f || glm::length(b) < 0.5f) {
		return false;
	}
	return glm::dot(a, b) < kCornerCos;
}

glm::vec2 bezier(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2, const glm::vec2& p3,
				 float t) {
	const float u = 1.f - t;
	return ((p0 * u + p1 * 3.f * t) * u + p2 * 3.f * t * t) * u + p3 * t * t * t;
}

glm::vec2 bezierDeriv(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2,
					  const glm::vec2& p3, float t) {
	const float u = 1.f - t;
	return (p1 - p0) * 3.f * u * u + (p2 - p1) * 6.f * u * t + (p3 - p2) * 3.f * t * t;
}

glm::vec2 bezierDeriv2(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2,
					   const glm::vec2& p3, float t) {
	return (p2 - p1 * 2.f + p0) * 6.f * (1.f - t) + (p3 - p2 * 2.f + p1) * 6.f * t;
}

std::vector<float> chordParams(const std::vector<glm::vec2>& pts, int first, int last) {
	std::vector<float> u;
	const int n = last - first + 1;
	u.resize(static_cast<size_t>(n), 0.f);
	float total = 0.f;
	for (int i = 1; i < n; ++i) {
		total += glm::length(pts[static_cast<size_t>(first + i)] -
							 pts[static_cast<size_t>(first + i - 1)]);
		u[static_cast<size_t>(i)] = total;
	}
	if (total < kMinSeg) {
		for (int i = 0; i < n; ++i) {
			u[static_cast<size_t>(i)] = n == 1 ? 0.f : static_cast<float>(i) / static_cast<float>(n - 1);
		}
		return u;
	}
	for (float& v : u) {
		v /= total;
	}
	return u;
}

void reparameterize(const std::vector<glm::vec2>& pts, int first, int last, std::vector<float>& u,
					const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& p2,
					const glm::vec2& p3) {
	const int n = last - first + 1;
	for (int i = 0; i < n; ++i) {
		float t = u[static_cast<size_t>(i)];
		const glm::vec2 q = bezier(p0, p1, p2, p3, t);
		const glm::vec2 d1 = bezierDeriv(p0, p1, p2, p3, t);
		const glm::vec2 d2 = bezierDeriv2(p0, p1, p2, p3, t);
		const glm::vec2 diff = q - pts[static_cast<size_t>(first + i)];
		const float num = glm::dot(diff, d1);
		const float den = glm::dot(d1, d1) + glm::dot(diff, d2);
		if (std::abs(den) > 1e-8f) {
			t -= num / den;
		}
		u[static_cast<size_t>(i)] = std::clamp(t, 0.f, 1.f);
	}
}

bool generateCubic(const std::vector<glm::vec2>& pts, int first, int last, const std::vector<float>& u,
				   const glm::vec2& tHat1, const glm::vec2& tHat2, glm::vec2& outC1,
				   glm::vec2& outC2) {
	const glm::vec2 p0 = pts[static_cast<size_t>(first)];
	const glm::vec2 p3 = pts[static_cast<size_t>(last)];
	const int n = last - first + 1;
	double c11 = 0.0, c12 = 0.0, c22 = 0.0, x1 = 0.0, x2 = 0.0;
	for (int i = 0; i < n; ++i) {
		const float t = u[static_cast<size_t>(i)];
		const float omt = 1.f - t;
		const float b0 = omt * omt * omt;
		const float b1 = 3.f * t * omt * omt;
		const float b2 = 3.f * t * t * omt;
		const float b3 = t * t * t;
		const glm::vec2 a1 = tHat1 * b1;
		const glm::vec2 a2 = tHat2 * b2;
		c11 += static_cast<double>(glm::dot(a1, a1));
		c12 += static_cast<double>(glm::dot(a1, a2));
		c22 += static_cast<double>(glm::dot(a2, a2));
		const glm::vec2 tmp = pts[static_cast<size_t>(first + i)] - (p0 * (b0 + b1) + p3 * (b2 + b3));
		x1 += static_cast<double>(glm::dot(tmp, a1));
		x2 += static_cast<double>(glm::dot(tmp, a2));
	}
	const double det = c11 * c22 - c12 * c12;
	float alpha1 = 0.f;
	float alpha2 = 0.f;
	if (std::abs(det) > 1e-12) {
		alpha1 = static_cast<float>((c22 * x1 - c12 * x2) / det);
		alpha2 = static_cast<float>((c11 * x2 - c12 * x1) / det);
	}
	const float chord = glm::length(p3 - p0);
	const float minAlpha = chord * 1e-3f;
	if (!(alpha1 > minAlpha) || !(alpha2 > minAlpha) || alpha1 > chord * 4.f ||
		alpha2 > chord * 4.f) {
		const float fall = std::max(chord / 3.f, 0.01f);
		alpha1 = fall;
		alpha2 = fall;
	}
	outC1 = p0 + tHat1 * alpha1;
	outC2 = p3 + tHat2 * alpha2;
	return true;
}

void maxError(const std::vector<glm::vec2>& pts, int first, int last, const std::vector<float>& u,
			  const glm::vec2& p0, const glm::vec2& c1, const glm::vec2& c2, const glm::vec2& p3,
			  float& outErr, int& outSplit) {
	outErr = 0.f;
	outSplit = (first + last) / 2;
	for (int i = first + 1; i < last; ++i) {
		const glm::vec2 q = bezier(p0, c1, c2, p3, u[static_cast<size_t>(i - first)]);
		const float e = glm::length(q - pts[static_cast<size_t>(i)]);
		if (e > outErr) {
			outErr = e;
			outSplit = i;
		}
	}
}

glm::vec2 tangentAt(const std::vector<glm::vec2>& pts, int i, int first, int last) {
	if (i <= first) {
		return safeNorm(pts[static_cast<size_t>(first + 1)] - pts[static_cast<size_t>(first)]);
	}
	if (i >= last) {
		return safeNorm(pts[static_cast<size_t>(last)] - pts[static_cast<size_t>(last - 1)]);
	}
	return safeNorm(pts[static_cast<size_t>(i + 1)] - pts[static_cast<size_t>(i - 1)]);
}

void appendSpan(ecs::CPath& path, const std::vector<glm::vec2>& pts, int first, int last,
				const glm::vec2& tHat1, const glm::vec2& tHat2, float tol, int depth) {
	if (last <= first) {
		return;
	}
	if (last == first + 1 || collinearSpan(pts, first, last, tol)) {
		path.commands.push_back({ecs::CPath::Cmd::LineTo, pts[static_cast<size_t>(last)], {}, {}});
		return;
	}

	std::vector<float> u = chordParams(pts, first, last);
	glm::vec2 c1{};
	glm::vec2 c2{};
	generateCubic(pts, first, last, u, tHat1, tHat2, c1, c2);
	reparameterize(pts, first, last, u, pts[static_cast<size_t>(first)], c1, c2,
				   pts[static_cast<size_t>(last)]);
	generateCubic(pts, first, last, u, tHat1, tHat2, c1, c2);

	float err = 0.f;
	int split = (first + last) / 2;
	maxError(pts, first, last, u, pts[static_cast<size_t>(first)], c1, c2,
			 pts[static_cast<size_t>(last)], err, split);
	if (err <= tol || depth >= kMaxFitDepth || split <= first || split >= last) {
		path.commands.push_back(
			{ecs::CPath::Cmd::CubicTo, pts[static_cast<size_t>(last)], c1, c2});
		return;
	}
	const glm::vec2 tMid = tangentAt(pts, split, first, last);
	const glm::vec2 tUse = glm::length(tMid) > 0.5f ? tMid : tHat1;
	appendSpan(path, pts, first, split, tHat1, tUse, tol, depth + 1);
	appendSpan(path, pts, split, last, tUse, tHat2, tol, depth + 1);
}

void appendRing(ecs::CPath& path, const std::vector<glm::vec2>& raw, float tol) {
	const auto pts = cleanRing(raw);
	if (pts.size() < 3) {
		return;
	}
	const int n = static_cast<int>(pts.size());
	std::vector<int> corners;
	for (int i = 0; i < n; ++i) {
		const glm::vec2 prev = pts[static_cast<size_t>((i + n - 1) % n)];
		const glm::vec2 next = pts[static_cast<size_t>((i + 1) % n)];
		if (isCorner(prev, pts[static_cast<size_t>(i)], next)) {
			corners.push_back(i);
		}
	}

	path.commands.push_back({ecs::CPath::Cmd::MoveTo, pts[0], {}, {}});

	auto emitRange = [&](int a, int b) {
		if (b < a) {
			// Wrap: a..n-1, then 0..b as one linearized span.
			std::vector<glm::vec2> span;
			span.reserve(static_cast<size_t>(n - a + b + 1));
			for (int i = a; i < n; ++i) {
				span.push_back(pts[static_cast<size_t>(i)]);
			}
			for (int i = 0; i <= b; ++i) {
				span.push_back(pts[static_cast<size_t>(i)]);
			}
			if (span.size() < 2) {
				return;
			}
			const glm::vec2 t0 = safeNorm(span[1] - span[0]);
			const glm::vec2 t1 = safeNorm(span[span.size() - 2] - span.back());
			appendSpan(path, span, 0, static_cast<int>(span.size()) - 1, t0, t1, tol, 0);
			return;
		}
		const glm::vec2 t0 = safeNorm(pts[static_cast<size_t>(std::min(a + 1, n - 1))] -
									  pts[static_cast<size_t>(a)]);
		const glm::vec2 t1 = safeNorm(pts[static_cast<size_t>(std::max(b - 1, 0))] -
									  pts[static_cast<size_t>(b)]);
		appendSpan(path, pts, a, b, t0, t1, tol, 0);
	};

	auto farthestFrom = [&](int origin) {
		int far = (origin + 1) % n;
		float best = -1.f;
		for (int i = 0; i < n; ++i) {
			if (i == origin) {
				continue;
			}
			const float d = glm::length(pts[static_cast<size_t>(i)] - pts[static_cast<size_t>(origin)]);
			if (d > best) {
				best = d;
				far = i;
			}
		}
		return far;
	};

	if (corners.empty()) {
		const int far = farthestFrom(0);
		emitRange(0, far);
		emitRange(far, 0);
	} else {
		// MoveTo is pts[0]; keep 0 as a knot so the first span is contiguous.
		if (corners.front() != 0) {
			corners.insert(corners.begin(), 0);
		}
		if (corners.size() == 1) {
			corners.push_back(farthestFrom(0));
		}
		if (corners.back() != 0) {
			corners.push_back(0);
		}
		for (size_t i = 0; i + 1 < corners.size(); ++i) {
			emitRange(corners[i], corners[i + 1]);
		}
	}

	if (path.commands.empty() || path.commands.back().type != ecs::CPath::Cmd::Close) {
		path.commands.push_back({ecs::CPath::Cmd::Close, {}, {}, {}});
	}
}

} // namespace

ecs::CPath fitRingsToPath(const std::vector<std::vector<glm::vec2>>& rings, float tolMm) {
	ecs::CPath path;
	const float tol = std::max(0.01f, tolMm);
	for (const auto& ring : rings) {
		appendRing(path, ring, tol);
	}
	return path;
}

} // namespace pathEdit
} // namespace rigkit
