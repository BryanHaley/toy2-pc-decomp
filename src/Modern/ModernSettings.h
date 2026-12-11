#pragma once

#include "Common.h"

// Not in the original game: the "modernization settings" and the menus that edit them, on the options screen and
// in the pause menu. Stored in modern.cfg next to toy2.exe. Every option defaults to the modern behaviour.
namespace ModernSettings
{
	enum Flags
	{
		CLASSIC_THIRD_PERSON_CAMERA = 0x1, // the original follow camera instead of the mouse orbit camera
		CLASSIC_FIRST_PERSON_AIM = 0x2,	   // the original eased visor aim, without the mouse
		CURSOR_MOUSE_INPUT = 0x4,		   // read mouse motion from the Windows cursor instead of raw input
		NO_CAMERA_COLLISION = 0x8,		   // let the modern camera pass through walls
		NO_FPS_MOVEMENT = 0x10,			   // Buzz stands still in the visor, as in the original
		// 0x20 and 0x40 were the first separate double jump and auto jump settings, with the opposite defaults
		SPEEDOMETER = 0x80,				   // in FPS movement, the horizontal speed (Bunnymod XT's bxt_hud_speedometer)
		JUMPSPEED = 0x100,				   // in FPS movement, the speed at the last takeoff (bxt_hud_jumpspeed)
		HIDE_VISOR_REFLECTION = 0x200,	   // the helmet glass over the visor view isn't drawn
		SEPARATE_DOUBLE_JUMP = 0x400,	   // in FPS movement, only the double jump control double jumps
		NO_AUTO_JUMP = 0x800,			   // in FPS movement, jump has to be pressed again to jump on landing
		START_FIRST_PERSON = 0x1000,	   // levels (and respawns) start in the visor
		// From ToyStory2Fix
		SHOW_INTRO = 0x2000,	 // the intro videos and the title screen play at startup, as in the original
		SKIP_CUTSCENES = 0x4000, // no cutscene videos (as TOY2.INI's NOMPEG)
		WINDOWED = 0x8000,		 // a resizable window instead of borderless fullscreen
		WIDE_ACTIVATION_RANGE = 0x10000, // at wide aspects, actors activate in the whole view instead of a 4:3 one
		UNCAP_TEXTURE_SIZE = 0x20000,	 // textures past 256x256, up to what the device takes
		NO_TICK_FIXES = 0x40000,		 // the game's own timing for things sized for 30 FPS (discs, Zurg, coins, fans, slopes)
		CONVEYOR_FIX = 0x80000,			 // conveyor belts push per tick too (off by default, as in ToyStory2Fix)
		INVERTED_VISOR_AIM = 0x100000,	 // the original visor aim keys and stick: up looks down
		NO_RIGHT_STICK_CAMERA = 0x200000, // the controller's right stick doesn't turn the camera
		CANCEL_OPENS_SHORT_PAUSE = 0x400000, // in the pause menu, cancel opens the short "continue / exit game" menu
		EXCLUSIVE_FULLSCREEN = 0x800000,	 // fullscreen with a display mode change instead of borderless (not with WINDOWED)
		VSYNC = 0x1000000,					 // frames are shown on the monitor's vertical blank
	};

	const int32_t DEFAULT_STARTUP_VOLUME = 8; // the original's

	// The game runs 60 ticks a second, so the frame rate can't go past 60: a slower one takes 2 ticks on some frames
	const int32_t MIN_FPS_LIMIT = 30;
	const int32_t MAX_FPS_LIMIT = 60;

	enum DisplayModes
	{
		DISPLAY_WINDOWED,
		DISPLAY_BORDERLESS,
		DISPLAY_EXCLUSIVE,
	};

	const int32_t MIN_SENSITIVITY = 1;
	const int32_t MAX_SENSITIVITY = 20;
	const int32_t DEFAULT_SENSITIVITY = 10;

	// The FPS movement physics, in Half-Life units (the names are Half-Life's, without sv_ / cl_)
	enum Physics
	{
		PHYS_GRAVITY,
		PHYS_ACCELERATE,
		PHYS_AIRACCELERATE,
		PHYS_FRICTION,
		PHYS_EDGEFRICTION,
		PHYS_STOPSPEED,
		PHYS_MAXSPEED,
		PHYS_MAXVELOCITY,
		PHYS_FORWARDSPEED,
		PHYS_SIDESPEED,
		PHYS_JUMP_HEIGHT,		 // not a cvar in Half-Life: its jump is a fixed 45 units
		PHYS_DOUBLE_JUMP_HEIGHT, // Toy 2's double jump, the height above where the first jump left the ground
		PHYS_FPS,				 // the rate the movement is simulated at, Half-Life's fps_max
		PHYS_SLOPE_ANGLE,		 // floors steeper than this (degrees) aren't ground: you slide down them. Half-Life's is 45.57
		PHYS_COUNT
	};

	enum Pages
	{
		PAGE_MAIN,
		PAGE_PHYSICS,
		PAGE_FIXES,
	};

	enum MainRows
	{
		ROW_THIRD_PERSON,
		ROW_FIRST_PERSON,
		ROW_SENSITIVITY,
		ROW_RAW_INPUT,
		ROW_CAMERA_COLLISION,
		ROW_FPS_MOVEMENT,
		ROW_START_FIRST_PERSON,
		ROW_SEPARATE_DOUBLE_JUMP,
		ROW_AUTO_JUMP,
		ROW_SPEEDOMETER,
		ROW_JUMPSPEED,
		ROW_VISOR_REFLECTION,
		ROW_PHYSICS, // opens PAGE_PHYSICS
		ROW_FIXES,	 // opens PAGE_FIXES
		ROW_COUNT
	};

	// The options from ToyStory2Fix
	enum FixRows
	{
		FIX_INTRO,
		FIX_CUTSCENES,
		FIX_STARTUP_VOLUME,
		FIX_TEXTURES,
		FIX_ACTIVATION,
		FIX_TICK,
		FIX_CONVEYOR,
		FIX_INVERT_VISOR,
		FIX_RIGHT_STICK,
		FIX_SHORT_PAUSE,
		FIX_COUNT
	};

	int32_t IsModernThirdPersonCamera();
	int32_t IsModernFirstPersonAim();
	int32_t IsRawMouseInput();
	int32_t GetMouseSensitivity();
	int32_t IsCameraCollision();
	int32_t IsFpsMovement();
	int32_t IsSeparateDoubleJump();
	int32_t IsAutoJump();
	int32_t IsStartFirstPerson();
	int32_t IsSpeedometer();
	int32_t IsJumpspeed();
	int32_t IsVisorReflection();
	float GetPhysics(int32_t which);
	int32_t IsSkipIntro();
	int32_t IsSkipCutscenes();
	int32_t GetStartupVolume();
	int32_t IsFullscreen();
	int32_t GetDisplayMode(); // DisplayModes
	void SetDisplay(int32_t mode, int32_t width, int32_t height); // and saves
	int32_t IsVsync();
	void SetVsync(int32_t on);
	int32_t GetFpsLimit();
	void SetFpsLimit(int32_t limit);
	int32_t GetResolutionWidth(); // 0: automatic
	int32_t GetResolutionHeight();
	int32_t IsOriginalActivationRange();
	int32_t IsUncapTextureSize();
	int32_t IsTickFixes();
	int32_t IsConveyorFix();
	int32_t IsUninvertedVisorAim();
	int32_t IsRightStickCamera();
	int32_t IsCancelOpensShortPause();

	// Mouse counts to angle units (4096 per turn) for a base rate in 1/16ths of a unit per count at the default
	// sensitivity, keeping the fraction in *remainder so slow movements aren't lost
	int32_t MouseToAngle(int32_t* remainder, int32_t mouseDelta, int32_t baseRate);

	// Where a menu is, so the options screen and the pause menu can each have their own
	struct MenuState
	{
		int32_t page;
		int32_t row;
		int32_t top; // first row shown, for pages taller than the menu
		int32_t changeDelay;
		int32_t repeats;
	};

	int32_t GetRowCount(int32_t page);
	// May write into buffer (32 bytes). shortText gives the labels that fit the pause menu.
	const char* GetRowText(int32_t page, int32_t row, char* buffer, int32_t shortText);
	int32_t HasArrows(int32_t page, int32_t row, int32_t* left, int32_t* right);
	// Left/right on the selected row, with repeat while held; saves and returns whether anything changed
	int32_t HandleLeftRight(MenuState* menu, int32_t cur, int32_t pressed, int32_t frameDelta);
	// Jump on the selected row: opens a page or runs an action. Returns whether it was used.
	int32_t Select(MenuState* menu);
	// Cancel: back to the main page from a sub page. Returns whether it was used.
	int32_t Back(MenuState* menu);
	// Keeps the selected row inside a window of visibleRows, returns the first row to draw
	int32_t ScrollToSelection(MenuState* menu, int32_t visibleRows);

	extern MenuState g_pauseMenu;

	// The options screen. ShowMenu draws and runs it for one frame; HandleOptionsSelectBack runs before the options
	// menu's own jump/cancel handling and returns 1 when it used them (so the screen stays open).
	void ShowMenu();
	int32_t HandleOptionsSelectBack();
	void ResetOptionsMenu();
}
