#pragma once

#include "Common.h"
#include <windows.h>

// Not in the original game: images next to toy2.exe that replace part of a level texture. buzz_visor_face.png replaces
// Buzz's face reflected in the visor, a 64x64 cell of every level's tex16 page. An image has to be the cell's size, and its
// transparent pixels become the colour key.
namespace TextureReplacements
{
	// Called with each texture's bitmap before it's converted, so the game's colour key and resizing still apply
	void Apply(HBITMAP bitmap, const char* texName);
}
