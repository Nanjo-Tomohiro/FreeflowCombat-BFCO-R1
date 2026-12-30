#pragma once

#include <algorithm>
#include <cmath>

// What the player's moves cost and how stamina comes back. No game code: tools/test_stamina.cpp runs it offline.
namespace TPC::Sovereign::Stamina
{
	enum class Move { kLight, kHeavy, kCounter, kBash, kStep, kRoll, kBlockedLight, kBlockedHeavy };

	// The three sliders, 1 = as intended, 0 = free
	struct Prices
	{
		float attacks{ 1.0f }, dodges{ 1.0f }, blocks{ 1.0f };
		bool  god{ false };  // the game's god mode: nothing costs anything
	};

	inline float Share(Move a_move, const Prices& a_p)
	{
		if (a_p.god) return 0.0f;
		const float s = a_move == Move::kStep || a_move == Move::kRoll ? a_p.dodges : a_move == Move::kBlockedLight || a_move == Move::kBlockedHeavy ? a_p.blocks : a_p.attacks;
		return std::max(0.0f, s);
	}

	// How much more or less than a one-handed axe a weapon costs to swing. a_kind: Skyrim's weapon types, 0 fists, 1 sword, 2 dagger, 3 axe, 4 mace, 5 greatsword,
	// 6 battleaxe and warhammer, 7 bow, 8 staff, 9 crossbow. a_influence: the slider, 0 = all the same.
	// The root of the weight: twice as heavy is not twice as tiring, and the gap between a dagger and a warhammer stays playable. A weight far from what is usual
	// for the kind (bound weapons and some mods weigh nothing, others a ton) counts as half or twice the usual one.
	inline float Heft(float a_weight, int a_kind, float a_influence)
	{
		constexpr float kAxe = 13.0f, kUsual[] = { 2.5f, 12.0f, 3.5f, kAxe, 16.0f, 18.0f, 24.0f, 10.0f, 8.0f, 14.0f };
		const float     usual = a_kind >= 0 && a_kind < 10 ? kUsual[a_kind] : kAxe;
		const float     w = a_weight > 0.0f ? std::clamp(a_weight, 0.5f * usual, 2.0f * usual) : usual;
		return std::pow(std::clamp(std::sqrt(w / kAxe), 0.5f, 1.5f), std::max(0.0f, a_influence));
	}

	// a_heft: only for blows with the weapon
	inline float Cost(Move a_move, const Prices& a_p, float a_heft = 1.0f)
	{
		static constexpr float kBase[] = { 5.0f, 16.0f, 5.0f, 12.0f, 8.0f, 13.0f, 8.0f, 18.0f };
		const bool             swing = a_move == Move::kLight || a_move == Move::kHeavy || a_move == Move::kCounter;
		return kBase[static_cast<int>(a_move)] * Share(a_move, a_p) * (swing ? a_heft : 1.0f);
	}

	// With less than this the move is refused (a heavy becomes a light, a dodge or bash does not happen). Well below the price, so the last
	// bit of stamina still buys something, and nothing at all where the move is free.
	inline float Least(float a_cost) { return std::min(6.0f, 0.5f * a_cost); }
	inline float Least(Move a_move, const Prices& a_p, float a_heft = 1.0f) { return Least(Cost(a_move, a_p, a_heft)); }

	// Skyrim cuts recovery to about a third while a fight is on. Here the slider counts from the full rate, in a fight as well.
	// Returns the stamina to add on top of what the game itself gives back during a_dt.
	class Recovery
	{
	public:
		static constexpr float kAfterSpending = 0.50f;

		void  Spent() { _wait = kAfterSpending; }
		// a_base: points per second outside of fights. a_games: the share of it the game gives now. a_busy: striking, dodging, sprinting.
		float Step(float a_dt, float a_missing, float a_base, float a_games, float a_mult, bool a_busy, bool a_guard)
		{
			if (a_busy) return 0.0f;
			_wait = std::max(0.0f, _wait - a_dt);
			if (_wait > 0.0f || a_missing <= 0.0f || a_base <= 0.0f) return 0.0f;
			const float want = a_base * a_mult * (a_guard ? 0.5f : 1.0f);  // a raised shield is no rest
			return std::clamp((want - a_base * a_games) * a_dt, 0.0f, a_missing);
		}

	private:
		float _wait{ 0.0f };
	};
}
