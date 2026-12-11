#pragma once

#include "Common.h"
#include <windows.h>

namespace Nu3D
{
	struct Sprite;
}

// Not in the original game: ToyStory2Fix's display fixes (github.com/cheeseandcereal/ToyStory2Fix, Display.cpp). The
// graphics picker is skipped, and the game renders at a set size (by default from the monitor) into a borderless
// fullscreen or resizable window, which dgVoodoo2 presents. At aspects wider than 4:3 the 2D sprites, the sky and the
// lens flares keep a 4:3 screen's proportions, and actors activate as on a 4:3 screen.
namespace Display
{
	// The settings, from modern.cfg and the command line (--fullscreen or --borderless, --exclusive, --windowed, -w N,
	// -h N)
	void ReadCommandLine();
	int32_t IsFullscreen(); // borderless or exclusive
	int32_t GetMode();		  // ModernSettings::DisplayModes, the settings' (or the command line's)
	int32_t GetCurrentMode(); // the one the display was built with
	int32_t GetWidth();
	int32_t GetHeight();
	// The size the display is built at (InitDisplay worked out the automatic one)
	int32_t GetRenderWidth();
	int32_t GetRenderHeight();

	// The 32-bit sizes the device can show on the monitor, by width then height
	int32_t GetResolutions(int32_t* widths, int32_t* heights, int32_t max);

	// Saves a mode and size (0 for automatic) and applies them: between borderless and a window at the same size in
	// place, otherwise by starting the game again (it can't rebuild its textures for a new device)
	void ApplyDisplaySettings(int32_t mode, int32_t width, int32_t height);
	int32_t NeedsRelaunch(int32_t mode, int32_t width, int32_t height);

	// Replaces ModeSelect::Show: the primary driver's first hardware device that renders 32-bit in a window
	void SelectDevice();

	// Replaces RunModeSelect's CD3DFramework::Build call: places the window, builds the display, and on success sets
	// up the widescreen state. Shows the error and exits on failure.
	HRESULT InitDisplay(HWND hwnd, GUID* guid, void* device, void* mode, uint8_t flags);

	// From the main window procedure, before the game's own handling. Returns whether it handled the message.
	int32_t HandleWindowMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT* result);

	// (4/3) / (render width / render height): the width of a 4:3 picture of the same height, as a fraction of the
	// render width. 1 at 4:3, under 1 wider.
	extern float g_aspectScale;
	// Actors and grapple targets are tested against a 4:3 frustum (the "original activation range" setting)
	extern int32_t g_useGameplayPlanes;
	extern float g_gameplayPlanes[6][4];

	// Sets the two above for a render size, and the activation range setting
	void ApplyWidescreen(int32_t renderWidth, int32_t renderHeight);

	// The 2D sprite narrowing state (see NarrowSprite)
	extern int32_t g_narrow;	  // the HUD or the dialog box is queuing sprites
	extern float g_origin;		  // the x that keeps its place: 0 the left edge, 0.5 the centre, 1 the right edge
	extern int32_t g_levelSelect; // 1 while the level select queues its scene, 2 its frame

	// The HUD widget being slid (TickSlide), which sets g_origin to the screen edge it's on
	void SetWidgetOrigin(int32_t widget);

	// Every queued 2D sprite, before UpdateQueued2DRender: keeps a 4:3 picture's proportions at wider aspects, and
	// moves the texture's left and top edges in off the texel edges (ToyStory2Fix's SpriteFix)
	void AdjustSprite(Nu3D::Sprite* sprite);

	// The lens flares' canvas width: 512 across a 4:3 picture of the screen's height
	float GetFlareCanvas(float virtualScreenWidth);

	// The respawn sight test's divisor, half the width of a 4:3 screen of the same height when the activation range is
	// a 4:3 one
	int32_t GetRespawnHalfWidth(int32_t screenCenterX);
}
