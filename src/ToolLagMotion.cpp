#include "ToolLagMotion.h"

#include <algorithm>
#include <cmath>

namespace rigkit {
namespace plot {

glm::vec2 lagTangentAt(const std::vector<glm::vec2>& p, size_t i, bool closed)
{
	const size_t n = p.size();
	if (n < 2) {
		return {1.f, 0.f};
	}
	if (closed) {
		const size_t count = n - 1;
		const size_t prev = (i + count - 1) % count;
		const size_t next = (i + 1) % count;
		return unitOrFallback(p[next] - p[prev]);
	}
	if (i == 0) {
		return unitOrFallback(p[1] - p[0]);
	}
	if (i + 1 == n) {
		return unitOrFallback(p[n - 1] - p[n - 2]);
	}
	return unitOrFallback(p[i + 1] - p[i - 1]);
}

float lagLeadMm(const ecs::CToolSettings& tool, float z, bool addGap)
{
	const float r = lagAtZ(tool, z);
	return addGap ? r + gapAtZ(tool, z) : r;
}

void densifyForLag(std::vector<glm::vec2>& xy, std::vector<float>& z,
						  const ecs::CToolSettings& tool)
{
	const size_t n = xy.size();
	if (n < 2 || z.size() != n) {
		return;
	}
	std::vector<glm::vec2> outXy;
	std::vector<float> outZ;
	outXy.reserve(n * 2);
	outZ.reserve(n * 2);
	outXy.push_back(xy[0]);
	outZ.push_back(z[0]);
	for (size_t i = 1; i < n; ++i) {
		const glm::vec2 d = xy[i] - xy[i - 1];
		const float seg = glm::length(d);
		const float L = std::max(lagAtZ(tool, 0.5f * (z[i - 1] + z[i])), 1e-3f);
		const int steps = std::clamp(static_cast<int>(std::ceil(seg / (0.25f * L))), 1, 32);
		for (int s = 1; s <= steps; ++s) {
			const float t = static_cast<float>(s) / static_cast<float>(steps);
			outXy.push_back(xy[i - 1] + d * t);
			outZ.push_back(z[i - 1] + (z[i] - z[i - 1]) * t);
		}
	}
	xy.swap(outXy);
	z.swap(outZ);
}

LagWarp compensateLag(const std::vector<glm::vec2>& contact, const std::vector<float>& absZ,
							 const ecs::CToolSettings& tool)
{
	LagWarp out;
	const size_t n0 = contact.size();
	if (n0 < 2 || absZ.size() != n0) {
		out.xy = contact;
		out.z = absZ;
		return out;
	}

	bool any = false;
	for (size_t i = 0; i < n0; ++i) {
		if (lagLeadMm(tool, absZ[i], true) > 1e-5f) {
			any = true;
			break;
		}
	}
	if (!any) {
		out.xy = contact;
		out.z = absZ;
		return out;
	}

	out.xy = contact;
	out.z = absZ;
	densifyForLag(out.xy, out.z, tool);

	const size_t n = out.xy.size();
	const bool closed = n >= 3 && glm::length(out.xy[0] - out.xy[n - 1]) < 1e-4f;
	const std::vector<glm::vec2> D = out.xy;
	const std::vector<float> Z = out.z;
	out.xy.clear();
	out.z.clear();
	out.xy.reserve(n + 16);
	out.z.reserve(n + 16);

	constexpr float kLoose = 1.57079633f; // 90 deg - bristles lose tension
	constexpr float kStep = 0.25f;
	glm::vec2 prevT{1.f, 0.f};
	for (size_t i = 0; i < n; ++i) {
		if (closed && i + 1 == n) {
			if (!out.xy.empty()) {
				out.xy.push_back(out.xy.front());
				out.z.push_back(out.z.front());
			}
			break;
		}
		const bool endGap = !closed && (i == 0 || i + 1 == n);
		const glm::vec2 T = lagTangentAt(D, i, closed);
		const float L = lagLeadMm(tool, Z[i], endGap);
		if (i > 0 && L > 1e-4f) {
			const float cross = prevT.x * T.y - prevT.y * T.x;
			const float ang = std::atan2(cross, glm::dot(prevT, T));
			if (std::abs(ang) > kLoose) {
				const int steps =
					std::clamp(static_cast<int>(std::ceil(std::abs(ang) / kStep)), 1, 16);
				for (int s = 1; s < steps; ++s) {
					const float t = static_cast<float>(s) / static_cast<float>(steps);
					const float a = ang * t;
					const float c = std::cos(a);
					const float sn = std::sin(a);
					const glm::vec2 rot{prevT.x * c - prevT.y * sn, prevT.x * sn + prevT.y * c};
					out.xy.push_back(D[i] + rot * L);
					out.z.push_back(Z[i]);
				}
			}
		}
		out.xy.push_back(D[i] + T * L);
		out.z.push_back(Z[i]);
		prevT = T;
	}
	return out;
}

} // namespace plot
} // namespace rigkit
