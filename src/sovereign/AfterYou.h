#pragma once

namespace TPC::Sovereign
{
	// Some mods only hook a call that nobody has touched before them. We do not mind who was there first, so with one of those around we go second.
	// When it comes is its own affair, so nothing here relies on a moment: we look whether the calls have changed, and if nobody comes, we go ahead.
	// No game code in here, see tools/test_afteryou.cpp. Times in seconds, on any clock that only goes forward.
	class AfterYou
	{
	public:
		static constexpr float kRest = 0.5f;      // it has taken one of the calls: time to take the others
		static constexpr float kPatience = 1.0f;  // the player is in the world and nobody came

		// a_taken of a_all calls lead somewhere else than before. a_playing: the player is in the world. True: our turn.
		bool Step(float a_now, int a_taken, int a_all, bool a_playing)
		{
			if (a_taken <= 0) _takenAt = -1.0f;
			else if (_takenAt < 0.0f) _takenAt = a_now;
			if (!a_playing) _playingAt = -1.0f;
			else if (_playingAt < 0.0f) _playingAt = a_now;
			if (a_taken >= a_all) return true;
			if (_takenAt >= 0.0f) return a_now - _takenAt >= kRest;
			return _playingAt >= 0.0f && a_now - _playingAt >= kPatience;
		}

	private:
		float _takenAt{ -1.0f }, _playingAt{ -1.0f };
	};
}
