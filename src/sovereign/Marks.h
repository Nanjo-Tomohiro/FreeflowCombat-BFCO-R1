#pragma once

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string_view>

// Who may hear a mark that is written into an animation. No game in here, tested by tools/test_marks.cpp.
namespace TPC::Sovereign::Marks
{
	enum class For
	{
		kNobody,  // it steers a swing (when it hits, when the next one may begin): that is decided here, and attack frameworks would act on it as well
		kOthers,  // scripts and plugins may wait for it, the game itself would act on it
		kAll
	};

	// Skyrim's behaviour files tell of every power attack, and scripts wait for it: the beam of the Bloodskal Blade, for one. Ours do not run through those
	// files, so it is said here. a_way: where the stick points, 0 nowhere, 1 ahead, 2 right, 3 back, 4 left
	inline const char* PowerEvent(int a_way)
	{
		constexpr const char* kNames[] = { "AttackPowerStanding_FXstart", "AttackPowerForward_FXstart", "attackPowerRight_FXstart", "AttackPowerBackward_FXstart", "AttackPowerLeft_FXstart" };
		return kNames[a_way >= 0 && a_way <= 4 ? a_way : 0];
	}
	// Some animations say it themselves
	inline bool IsPowerEvent(std::string_view a_low) { return a_low.starts_with("attackpower") && a_low.ends_with("_fxstart"); }

	// Other mods learn of our blows by the names Skyrim gives its own: "preHitFrame" and "weaponSwing" as the blade starts to cut, "HitFrame" as it lands. They come
	// from the blow itself, once for each. The same words written into an animation stay unheard (below), or everything would be counted twice.
	// With something in both hands the animation knows which one it is: the mark next to the blow says so.
	class Hand
	{
	public:
		explicit Hand(float a_blow) : _blow(a_blow) {}
		void Hear(float a_time, std::string_view a_low)
		{
			if (a_low == "weaponswing") _right = std::min(_right, std::abs(a_time - _blow));
			else if (a_low == "weaponleftswing") _left = std::min(_left, std::abs(a_time - _blow));
		}
		bool Left() const { return _left < _right && _left < 0.40f; }

	private:
		float _blow, _right{ 1e9f }, _left{ 1e9f };
	};

	// a_low: the name in front of the dot, in lower case
	inline For Hears(std::string_view a_low)
	{
		// Names that borrow an attack's, as a signal of the pack's own: Kingsglaive's scripts bring out a blade each on "AttackWinEndLeft",
		// "AttackPowerStart_SprintLeftHand" ... What really asks for an attack, or opens the time for the next one, stays here.
		if (a_low.starts_with("attack")) {
			constexpr std::string_view kAsks[] = { "attackpowerstart", "attackpowerstartinplace", "attackpowerstartforward", "attackpowerstartbackward", "attackpowerstartleft", "attackpowerstartright" };
			const bool ours = a_low.starts_with("attackstart") || a_low.starts_with("attackstop") || a_low.starts_with("attackwinstart") || a_low == "attackwinend" ||
			                  std::ranges::find(kAsks, a_low) != std::end(kAsks);
			return ours ? For::kNobody : For::kOthers;
		}
		// The start went through and the stop did not: the game blocked for ever, and every attack after it was a bash
		if (a_low == "blockstart" || a_low == "blockstop") return For::kNobody;
		if (a_low.starts_with("castokst")) return For::kOthers;  // scripts tidy up on it
		constexpr std::string_view kEnds[] = { "2_pairedstop", "bowzoomstop", "skillstop", "meleetrace_right_stop", "meleetrace_left_stop" };
		if (std::ranges::find(kEnds, a_low) != std::end(kEnds)) return For::kOthers;
		constexpr std::string_view kAbout[] = { "hitframe", "prehitframe", "fakehit", "weaponswing", "weaponleftswing", "mco_", "bfco_", "scar_", "nextattack", "powerattack", "collision_", "skysa_", "tpc_",
			"specialframes", "animmotion", "animrotation", "bash", "tkdr", "dmco", "tdm_" };
		const bool about = std::ranges::any_of(kAbout, [&](std::string_view p) { return a_low.starts_with(p); }) || a_low.ends_with("stop") || a_low.find("iframe") != a_low.npos ||
		                   a_low.find("invulner") != a_low.npos;
		return about ? For::kNobody : For::kAll;
	}
}
