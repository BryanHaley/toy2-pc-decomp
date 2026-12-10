#pragma once

#include <windows.h>

// Not in the original game: the setup screen shown when the game data isn't next to toy2.exe. It asks for the Toy Story
// 2 PC disc (setup.exe at its root, on a drive or a folder) or an ISO image of it and copies the data over (see
// GameDataCopy). Drawn with Dear ImGui through a software renderer, in a window of its own, before the game's own.
namespace GameDataSetup
{
	// Returns true once the game data is there (straight away if it already was), false if the player quit
	bool Run(HINSTANCE instance);
}
