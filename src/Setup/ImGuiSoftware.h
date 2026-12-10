#pragma once

#include <stdint.h>

struct ImDrawData;

// Not in the original game: a Dear ImGui renderer that rasterizes the draw lists on the CPU into a 32 bit buffer, for the
// game data setup screen, which runs before the game's DirectDraw/Direct3D 6 renderer exists (and ImGui has no backend
// for those). Textures are sampled straight from ImGui's own pixel buffers.
namespace ImGuiSoftware
{
	struct Target
	{
		uint32_t* pixels; // 0x00RRGGBB, top row first
		int32_t width;
		int32_t height;
	};

	// Sets the backend flags. Call once after ImGui::CreateContext.
	void Init();

	// Fills the target with background (the same size, 0x00RRGGBB), or clearColor without one, and draws the frame
	void Render(ImDrawData* drawData, const Target& target, const uint32_t* background, uint32_t clearColor);
}
