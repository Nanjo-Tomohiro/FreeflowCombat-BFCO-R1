#pragma once

#include "sovereign/PackImporter.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

// The base set: the moves everybody has when no installed pack says otherwise. Made on the player's own machine from the animations of the player's
// own game (or whatever replaces them there), plus the step dodges and rolls that come with this mod. No game code: the offline test runs the same thing.
namespace TPC::Import
{
	using FileMap = std::map<std::string, std::vector<std::uint8_t>>;  // path below "meshes", as in BaseFiles(), and what is in it

	const std::vector<std::string>& BaseFiles();  // everything the base set can be made from. Not all of it has to be there.
	std::string                     BaseStamp(const FileMap& a_files);  // the same for the same files, skeleton and rules

	// Packs that replace Skyrim's own attacks under their own names, for a halberd or a rapier, as Animated Armoury does. a_group: 1 one hand, 4 two weapons,
	// 5 greatsword, 6 axe or hammer, 7 fists. a_files: a folder's files in lower case. What comes back: L1 to L4, P1 to P3, PA PR PB PL, S1, T1, and the file for each.
	std::vector<std::pair<std::string, std::string>> NamedMoves(int a_group, const std::vector<std::string>& a_files);
	inline int NamedGroup(int a_weapon) { return a_weapon >= 1 && a_weapon <= 3 ? 1 : a_weapon; }

	struct BaseResult
	{
		bool        ok{ false };
		int         clips{ 0 };
		double      seconds{ 0 };
		std::string error, report;  // report: every move, the file it was made from, what was changed, and what is missing
	};
	BaseResult MakeBase(const FileMap& a_files, const std::filesystem::path& a_out, int a_threads);  // never throws
}
