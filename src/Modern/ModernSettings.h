#pragma once

#include "Common.h"

// Not in the original game: the "modernization settings" options screen and the settings it edits.
// Stored in modern.cfg next to toy2.exe. Every option defaults to the modern behaviour.
namespace ModernSettings
{
	enum Flags
	{
		CLASSIC_THIRD_PERSON_CAMERA = 0x1, // the original follow camera instead of the mouse orbit camera
		CLASSIC_FIRST_PERSON_AIM = 0x2,	   // the original eased visor aim, without the mouse
		CURSOR_MOUSE_INPUT = 0x4,		   // read mouse motion from the Windows cursor instead of raw input
		NO_CAMERA_COLLISION = 0x8,		   // let the modern camera pass through walls
	};

	enum Rows
	{
		ROW_THIRD_PERSON,
		ROW_FIRST_PERSON,
		ROW_SENSITIVITY,
		ROW_RAW_INPUT,
		ROW_CAMERA_COLLISION,
		ROW_COUNT
	};

	const int32_t MIN_SENSITIVITY = 1;
	const int32_t MAX_SENSITIVITY = 20;
	const int32_t DEFAULT_SENSITIVITY = 10;

	int32_t IsModernThirdPersonCamera();
	int32_t IsModernFirstPersonAim();
	int32_t IsRawMouseInput();
	int32_t GetMouseSensitivity();
	int32_t IsCameraCollision();

	// Shared by the options screen and the pause menu, so both show and change the same settings.
	// GetRowText may write into buffer (32 bytes); shortText gives the labels that fit the pause menu. ChangeRow steps a row left (-1) or right (+1), saves, and returns
	// whether anything changed.
	const char* GetRowText(int32_t row, char* buffer, int32_t shortText = 0);
	int32_t ChangeRow(int32_t row, int32_t direction);

	// Mouse counts to angle units (4096 per turn) for a base rate in 1/16ths of a unit per count at the default
	// sensitivity, keeping the fraction in *remainder so slow movements aren't lost
	int32_t MouseToAngle(int32_t* remainder, int32_t mouseDelta, int32_t baseRate);

	// Draws and runs the options screen for one frame. Jump and cancel are handled by the options menu around it.
	void ShowMenu();
}
