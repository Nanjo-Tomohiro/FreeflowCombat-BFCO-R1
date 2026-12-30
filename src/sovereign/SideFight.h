#pragma once

namespace TPC::Sovereign
{
	// Followers, guards, enemies who fight each other: the game decides when they strike, we only play the packs' moves for it. Somebody no pack is
	// meant for keeps the game's own attacks, and so does somebody whose blows of ours do not come about: nobody may stand there without striking.
	class SideFight
	{
	public:
		enum class Say
		{
			kGame,  // the game's own attack
			kWait,  // not now
			kOurs   // ours follows in a moment
		};
		enum class Want
		{
			kNothing,
			kLight,
			kHeavy
		};

		static constexpr int   kPatience = 3;     // blows in a row that did not come about
		static constexpr float kLeave = 6.0f;     // then the game has it for so long
		static constexpr float kRestMin = 0.7f, kRestMax = 1.6f;  // between two strings, about what the game takes itself

		// The game wants it to strike
		Say Ask(float a_now, bool a_heavy)
		{
			if (!_pack || a_now < _gameUntil) return Say::kGame;
			if (_busy || _want != Want::kNothing || a_now < _next) return Say::kWait;
			_want = a_heavy ? Want::kHeavy : Want::kLight;
			return Say::kOurs;
		}
		Want Take() { return std::exchange(_want, Want::kNothing); }

		void Packs(bool a_has) { _pack = a_has; }

		// a_busy: a move of ours is running (a blow, a stagger, a guard)
		void Step(float a_now, bool a_busy, float a_rest)
		{
			if (_busy && !a_busy) _next = a_now + std::clamp(a_rest, kRestMin, kRestMax);
			_busy = a_busy;
		}
		void Tried(float a_now, bool a_begun)
		{
			if (a_begun) {
				_busy = true;
				_failed = 0;
			} else if (++_failed >= kPatience) {
				_failed = 0;
				_gameUntil = a_now + kLeave;
			}
		}

	private:
		bool  _pack{ false }, _busy{ false };
		Want  _want{ Want::kNothing };
		int   _failed{ 0 };
		float _next{ 0.0f }, _gameUntil{ 0.0f };
	};
}
