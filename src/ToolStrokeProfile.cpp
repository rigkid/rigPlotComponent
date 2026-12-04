#include "ToolStrokeProfile.h"

#include <algorithm>
#include <cmath>

namespace rigkit {
namespace plot {

float bezierShape01(float x, float x1, float y1, float x2, float y2)
{
	x1 = std::clamp(x1, 0.f, 1.f);
	x2 = std::clamp(x2, 0.f, 1.f);
	x = std::clamp(x, 0.f, 1.f);
	if (x <= 0.f) {
		return 0.f;
	}
	if (x >= 1.f) {
		return 1.f;
	}
	// Bernstein form with the two fixed endpoints folded in (c0 = 0, c3 = 1).
	auto curve = [](float c1, float c2, float t) {
		const float mt = 1.f - t;
		return 3.f * mt * mt * t * c1 + 3.f * mt * t * t * c2 + t * t * t;
	};
	auto slope = [](float c1, float c2, float t) {
		const float mt = 1.f - t;
		return 3.f * mt * mt * c1 + 6.f * mt * t * (c2 - c1) + 3.f * t * t * (1.f - c2);
	};

	float t = x; // x(t) never strays far from t, so this is a good seed.
	for (int i = 0; i < 8; ++i) {
		const float err = curve(x1, x2, t) - x;
		if (std::abs(err) < 1e-6f) {
			break;
		}
		const float d = slope(x1, x2, t);
		if (std::abs(d) < 1e-6f) {
			break; // Flat spot: Newton cannot help, fall through to bisection.
		}
		t = std::clamp(t - err / d, 0.f, 1.f);
	}
	if (std::abs(curve(x1, x2, t) - x) > 1e-5f) {
		float lo = 0.f;
		float hi = 1.f;
		for (int i = 0; i < 32; ++i) {
			t = 0.5f * (lo + hi);
			if (curve(x1, x2, t) < x) {
				lo = t;
			} else {
				hi = t;
			}
		}
	}
	return curve(y1, y2, t);
}

float taperShape01(const ecs::CBrush& brush, float t)
{
	return bezierShape01(t, brush.taperP1.x, brush.taperP1.y, brush.taperP2.x, brush.taperP2.y);
}

float taperShape01(const ecs::CToolSettings& tool, float t)
{
	return taperShape01(tool.brush, t);
}

float plungeDepthMm(const ecs::CToolSettings& tool, float z)
{
	const float dirUp = (tool.toolUpZ >= tool.toolDownZ) ? 1.f : -1.f;
	return std::max(0.f, dirUp * (tool.toolContactZ - z));
}

float taperFraction01(const ecs::CToolSettings& tool, float z)
{
	const float H = std::max(0.f, tool.brush.taperHeightMm);
	if (H <= 1e-6f) {
		return 0.f;
	}
	return std::clamp(plungeDepthMm(tool, z) / H, 0.f, 1.f);
}

float lagShape01(const ecs::CBrush& brush, float t)
{
	return bezierShape01(t, brush.lagP1.x, brush.lagP1.y, brush.lagP2.x, brush.lagP2.y);
}

float lagAtZ(const ecs::CToolSettings& tool, float z)
{
	if (tool.profileKind != static_cast<int>(ecs::ToolProfileKind::Brush)) {
		return 0.f;
	}
	const float tip = std::max(0.f, tool.brush.lagTipMm);
	const float maxL = std::max(0.f, tool.brush.lagMaxMm);
	const float H = std::max(0.f, tool.brush.taperHeightMm);
	if (H <= 1e-6f) {
		return tip;
	}
	const float t = taperFraction01(tool, z);
	return std::max(0.f, tip + (maxL - tip) * lagShape01(tool.brush, t));
}

float gapAtZ(const ecs::CToolSettings& tool, float z)
{
	if (tool.profileKind != static_cast<int>(ecs::ToolProfileKind::Brush)) {
		return 0.f;
	}
	const float gap = std::max(0.f, tool.brush.gapMaxMm);
	if (gap <= 1e-6f) {
		return 0.f;
	}
	return gap * taperFraction01(tool, z);
}

float widthAtZ(const ecs::CToolSettings& tool, float z)
{
	if (tool.profileKind == static_cast<int>(ecs::ToolProfileKind::Stamp)) {
		return std::max(0.f, tool.stamp.widthMm);
	}
	if (tool.profileKind == static_cast<int>(ecs::ToolProfileKind::Knife)) {
		return std::max(0.f, tool.knife.kerfMm);
	}
	const float tip = std::max(0.f, tool.brush.tipWidthMm);
	const float maxW = std::max(tip, tool.brush.maxWidthMm);
	const float H = std::max(0.f, tool.brush.taperHeightMm);
	if (H <= 1e-6f) {
		return tip; // constant-width pen
	}
	if (plungeDepthMm(tool, z) <= 0.f) {
		return tip;
	}
	const float t = taperFraction01(tool, z);
	const float shaped = taperShape01(tool, t);
	return std::max(0.f, tip + (maxW - tip) * shaped);
}

float zAtWidth(const ecs::CToolSettings& tool, float widthMm)
{
	if (tool.profileKind != static_cast<int>(ecs::ToolProfileKind::Brush)) {
		return tool.toolDownZ;
	}
	const float tip = std::max(0.f, tool.brush.tipWidthMm);
	const float maxW = std::max(tip, tool.brush.maxWidthMm);
	const float H = std::max(0.f, tool.brush.taperHeightMm);
	const float dirUp = (tool.toolUpZ >= tool.toolDownZ) ? 1.f : -1.f;
	if (H <= 1e-6f) {
		return tool.toolDownZ;
	}
	widthMm = std::clamp(widthMm, tip, maxW);
	if (widthMm <= tip + 1e-6f) {
		return tool.toolContactZ;
	}
	float lo = 0.f;
	float hi = H;
	for (int i = 0; i < 24; ++i) {
		const float mid = 0.5f * (lo + hi);
		const float z = tool.toolContactZ - dirUp * mid;
		if (widthAtZ(tool, z) < widthMm) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	return tool.toolContactZ - dirUp * (0.5f * (lo + hi));
}

float effectiveToolWidthMm(const ecs::CToolSettings& tool)
{
	return widthAtZ(tool, tool.toolDownZ);
}

std::vector<StrokeSample> sampleStrokeProfile(const std::vector<glm::vec2>& poly,
													 const ecs::CToolSettings& tool,
													 const std::vector<float>* vertexZ)
{
	std::vector<StrokeSample> out;
	if (poly.size() < 2) {
		return out;
	}
	const float strokeLen = polylineLength(poly);
	const float landLate = leadOverlapInEffective(tool, strokeLen);
	const float liftEarly = leadOverlapOutEffective(tool, strokeLen);
	const float downZ = tool.toolDownZ;
	const bool useVertexZ = vertexZ && vertexZ->size() == poly.size();

	out.reserve(poly.size());
	float dist = 0.f;
	for (size_t i = 0; i < poly.size(); ++i) {
		if (i > 0) {
			dist += glm::length(poly[i] - poly[i - 1]);
		}
		const float baseZ = useVertexZ ? (*vertexZ)[i] : downZ;
		const float off = leadOverlapOffsetZAt(tool, baseZ, dist, strokeLen, landLate, liftEarly);
		StrokeSample s;
		s.point = poly[i];
		s.z = baseZ + off;
		s.widthMm = widthAtZ(tool, s.z);
		out.push_back(s);
	}
	return out;
}

std::vector<glm::vec2> expandStrokeStrip(const std::vector<StrokeSample>& samples,
												float miterLimit)
{
	std::vector<glm::vec2> strip;
	const size_t n = samples.size();
	if (n < 2) {
		return strip;
	}

	auto unitDir = [](glm::vec2 d) -> glm::vec2 {
		const float len = glm::length(d);
		if (len < 1e-8f) {
			return {1.f, 0.f};
		}
		return d / len;
	};
	auto perp = [](glm::vec2 d) -> glm::vec2 { return {-d.y, d.x}; };
	auto rotate = [](glm::vec2 v, float a) -> glm::vec2 {
		const float c = std::cos(a);
		const float s = std::sin(a);
		return {v.x * c - v.y * s, v.x * s + v.y * c};
	};

	const bool closed = n >= 3 && glm::length(samples[0].point - samples[n - 1].point) < 1e-4f;
	const size_t count = closed ? n - 1 : n;
	if (count < 2) {
		return strip;
	}

	constexpr int kCapSteps = 8;
	constexpr float kRound = 0.25f; // ~14 deg - below this, one mitered pair
	strip.reserve(count * 2 + static_cast<size_t>(kCapSteps) * 4 + 16);

	auto emitPair = [&](glm::vec2 p, glm::vec2 normal, float half) {
		strip.push_back(p - normal * half);
		strip.push_back(p + normal * half);
	};
	auto dirAt = [&](size_t i, size_t j) { return unitDir(samples[j].point - samples[i].point); };
	auto normalIn = [&](size_t i) -> glm::vec2 {
		if (closed) {
			return perp(dirAt((i + count - 1) % count, i));
		}
		if (i == 0) {
			return perp(dirAt(0, 1));
		}
		return perp(dirAt(i - 1, i));
	};
	auto normalOut = [&](size_t i) -> glm::vec2 {
		if (closed) {
			return perp(dirAt(i, (i + 1) % count));
		}
		if (i + 1 == count) {
			return perp(dirAt(count - 2, count - 1));
		}
		return perp(dirAt(i, i + 1));
	};

	if (!closed) {
		const glm::vec2 n = normalIn(0);
		const float half = 0.5f * std::max(0.f, samples[0].widthMm);
		for (int s = kCapSteps; s >= 1; --s) {
			const float a = 3.14159265f * static_cast<float>(s) / static_cast<float>(kCapSteps);
			emitPair(samples[0].point, rotate(n, a), half);
		}
	}

	for (size_t i = 0; i < count; ++i) {
		const glm::vec2 p = samples[i].point;
		const float half = 0.5f * std::max(0.f, samples[i].widthMm);
		const glm::vec2 n0 = normalIn(i);
		const glm::vec2 n1 = normalOut(i);
		const bool join = closed || (i > 0 && i + 1 < count);
		if (!join) {
			emitPair(p, i == 0 ? n0 : n1, half);
			continue;
		}

		const float cross = n0.x * n1.y - n0.y * n1.x;
		const float angle = std::atan2(cross, glm::dot(n0, n1));
		if (std::abs(angle) <= kRound) {
			glm::vec2 n = unitDir(n0 + n1);
			if (glm::dot(n, n) < 1e-8f) {
				n = n1;
			}
			float scale = 1.f;
			const float denom = glm::dot(n, n0);
			if (std::abs(denom) > 1e-4f) {
				scale = 1.f / denom;
				if (std::abs(scale) > miterLimit) {
					scale = 1.f;
				}
			}
			emitPair(p, n, half * scale);
		} else {
			const int steps =
				std::clamp(static_cast<int>(std::ceil(std::abs(angle) / kRound)), 1, 10);
			for (int s = 0; s <= steps; ++s) {
				const float t = static_cast<float>(s) / static_cast<float>(steps);
				emitPair(p, rotate(n0, angle * t), half);
			}
		}
	}

	if (!closed) {
		const glm::vec2 n = normalOut(count - 1);
		const float half = 0.5f * std::max(0.f, samples[count - 1].widthMm);
		for (int s = 1; s <= kCapSteps; ++s) {
			const float a = 3.14159265f * static_cast<float>(s) / static_cast<float>(kCapSteps);
			emitPair(samples[count - 1].point, rotate(n, a), half);
		}
	} else if (strip.size() >= 2) {
		// Repeat the first pair so the last side of the loop is triangulated.
		// Without this, a closed square drops its last edge (Corel rect: left).
		strip.push_back(strip[0]);
		strip.push_back(strip[1]);
	}

	return strip;
}

} // namespace plot
} // namespace rigkit
