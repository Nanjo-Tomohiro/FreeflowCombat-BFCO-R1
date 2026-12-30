#pragma once

#include <algorithm>

namespace TPC::Sovereign
{
	// Mages wait for the volley like archers do. A bow is held when it is drawn; a spell cannot be held once its cast has begun, so what waits is the
	// decision to cast: the game's own fighting mind asks again and again whether a mage may begin, and until his turn comes it hears no. Nothing has
	// begun by then, so nothing can get stuck.
	// One mage. No game code in here, see tools/test_spellwait.cpp. Times in seconds, on any clock that only goes forward.
	class SpellWait
	{
	public:
		static constexpr float kOtherHand = 0.30f;  // the second hand joins the first
		static constexpr float kLost = 0.50f;       // not led by the director any more: his fight is his own business
		static constexpr float kFresh = 1.50f;      // whoever has not asked for this long does not want to cast any more
		static constexpr float kVolley = 1.20f;     // how long a volley is open to him
		static constexpr float kAlone = 8.0f;       // how long he may begin on his own

		// The game would let him begin now. True: go ahead.
		bool Ask(float a_now)
		{
			if (Lost(a_now) || (_beganAt >= 0.0f && a_now - _beganAt < kOtherHand)) return true;
			if (_askedAt >= 0.0f) {
				const float gap = std::max(0.0f, a_now - _askedAt);
				_waited += std::min(gap, kFresh);  // however seldom the game asks, his time comes
				_gap = std::max(_gap, gap);
			}
			_askedAt = a_now;
			++_asks;
			return a_now <= _openTo;
		}
		// He really has begun to charge. False: that was only the other hand, or it was known already
		bool Began(float a_now)
		{
			const bool first = _beganAt < 0.0f || a_now - _beganAt >= kOtherHand;
			if (first) _beganAt = a_now;
			_openTo = _askedAt = -1.0f;
			_waited = _gap = 0.0f;
			_asks = 0;
			return first;
		}
		void  Open(float a_now, float a_for) { _openTo = std::max(_openTo, a_now + a_for); }
		void  Seen(float a_now) { _seenAt = a_now; }
		bool  Lost(float a_now) const { return _seenAt >= 0.0f && a_now - _seenAt > kLost; }
		bool  Wants(float a_now) const { return _askedAt >= 0.0f && a_now - _askedAt <= kFresh; }
		float Waited() const { return _waited; }
		float Gap() const { return _gap; }  // the longest time between two questions
		int   Asks() const { return _asks; }

	private:
		float _askedAt{ -1.0f }, _beganAt{ -1.0f }, _seenAt{ -1.0f }, _openTo{ -1.0f }, _waited{ 0.0f }, _gap{ 0.0f };
		int   _asks{ 0 };
	};
}
