#pragma once

#include <Windows.h>

#include <cstdint>
#include <cstring>

namespace TPC::Sovereign
{
	// A five byte call that is redirected while the game may be running, and other threads may be making this very call. Everything is made ready
	// beforehand, so that it is turned over in one step. No game code in here, see tools/test_afteryou.cpp.
	struct LateCall
	{
		static constexpr std::size_t kRoom = 14;

		std::uintptr_t site{ 0 }, before{ 0 };
		std::uint8_t*  way{ nullptr };  // a jump to our code, within reach of the call

		std::uintptr_t Target() const
		{
			std::int32_t rel = 0;
			std::memcpy(&rel, reinterpret_cast<const void*>(site + 1), 4);
			return site + 5 + static_cast<std::intptr_t>(rel);
		}

		// a_room: kRoom bytes that can be run, not more than 2 GB away from the call
		static LateCall Prepare(std::uintptr_t a_site, std::uintptr_t a_ours, void* a_room)
		{
			LateCall c{ a_site, 0, static_cast<std::uint8_t*>(a_room) };
			c.before = c.Target();
			const std::uint8_t jump[6]{ 0xFF, 0x25, 0, 0, 0, 0 };  // jmp [the eight bytes behind it]
			std::memcpy(c.way, jump, sizeof(jump));
			std::memcpy(c.way + 6, &a_ours, sizeof(a_ours));
			return c;
		}

		// Whoever is behind Target() has to be remembered before this
		bool TurnOver() const
		{
			const auto rel = reinterpret_cast<std::intptr_t>(way) - static_cast<std::intptr_t>(site + 5);
			if (rel != static_cast<std::int32_t>(rel)) return false;
			auto* where = reinterpret_cast<void*>(site + 1);
			DWORD old = 0;
			if (!::VirtualProtect(where, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
			::InterlockedExchange(static_cast<volatile LONG*>(where), static_cast<LONG>(rel));
			::VirtualProtect(where, 4, old, &old);
			::FlushInstructionCache(::GetCurrentProcess(), where, 4);
			return true;
		}
	};
}
