#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace TPC::Sovereign
{
	// Some attacks strike more than once: a spin, two quick stabs. One of the blows was measured, with its whole path (the main one). The others are
	// where the animator marked them, and each may hit everybody once. No game in here, tested by tools/test_blows.cpp.
	struct BlowWindow
	{
		int   n{ -1 };  // which blow of the attack, -1: none now
		float at{ 0.0f }, from{ 0.0f }, to{ 0.0f };
		bool  extra{ false };  // not the main one
	};

	inline BlowWindow BlowAt(float a_t, float a_from, float a_to, float a_hit, const std::vector<float>& a_marks)
	{
		constexpr float           kApart = 0.12f;  // marks closer together than this mean the same blow
		std::array<BlowWindow, 8> all{};
		std::size_t               n = 0;
		all[n++] = { 0, a_hit, a_from - 0.02f, a_to + 0.03f, false };
		for (const float m : a_marks) {
			if (n == all.size()) break;
			if (std::none_of(all.begin(), all.begin() + n, [&](const BlowWindow& w) { return std::abs(w.at - m) < kApart; })) all[n++] = { 0, m, m - 0.06f, m + 0.12f, true };
		}
		std::sort(all.begin(), all.begin() + n, [](const BlowWindow& a, const BlowWindow& b) { return a.at < b.at; });
		for (std::size_t i = 0; i < n; ++i) {
			all[i].n = static_cast<int>(i);
			if (i + 1 == n || all[i].to <= all[i + 1].from) continue;
			const float cut = std::clamp(all[i + 1].extra ? all[i + 1].from : all[i].to, all[i].at + 0.03f, all[i + 1].at - 0.03f);
			all[i].to = all[i + 1].from = cut;
		}
		for (std::size_t i = 0; i < n; ++i) {
			if (a_t >= all[i].from && a_t <= all[i].to) return all[i];
		}
		return {};
	}
}
