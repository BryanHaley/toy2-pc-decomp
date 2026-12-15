#pragma once

#include "Common.h"
#include "InputTypes.h"

namespace InputManager
{
	struct InputMapping
	{
		char* name;
		int32_t id;
	};

	extern int16_t g_curButtonsPressed;
	extern int16_t g_prevButtonsPressed;
	extern int16_t g_directionInputState;
	extern int16_t g_prevDirectionInputState;
	extern int16_t g_directionInputState2Frames;
	extern int16_t g_directionInputState3Frames;
	extern uint8_t g_previousInputStates[256];
	extern int32_t g_directionalInputCount;
	extern int32_t g_analogInputX;
	extern int32_t g_analogInputY;
	extern int16_t g_camMasks[24];

	void Init();
	uint8_t IsKeyPressed(int32_t inputCode);
	void UpdateButtonStates();
	int32_t GetPressedInput();
	char* GetGameControlName(ToyInputCodes index);
	void Cleanup();
	int32_t FindKeyReleased();
	int32_t GetCurButtonsPressed();
	void UpdateDirectionInputState();

#ifdef APPLY_FIXES
	// Not in the original game: per-frame mouse motion for the modern camera
	extern int32_t g_mouseDeltaX;
	extern int32_t g_mouseDeltaY;
	extern int32_t g_mouseWheelDelta;
	extern uint8_t g_mouseMiddleClicked;
	extern int32_t g_enterSelects;
	extern int32_t g_enterSelectsInGame;
#ifdef APPLY_FIXES
	// The GetTickCount of the last unpaused gameplay frame: in a window, the mouse is only captured during play
	extern uint32_t g_gameplayTime;
#endif
	extern int32_t g_extButtons;
	extern int32_t g_prevExtButtons;
	extern int32_t g_wheelButtons;
	extern int32_t g_wheelJumpPresses;
	extern int32_t g_wheelDoubleJumpPresses;
	extern int32_t g_wheelZoomSteps;

	// The controller (ToyStory2Fix's EnhancedControllerSupport)
	extern int16_t g_buttonsPressed;		// the raw controls (g_curButtonsPressed is zeroed while input is suppressed)
	extern int32_t g_joystickDirectionFlags; // the left stick's directions
	extern int32_t g_joystickValid;			// g_joystickState was read this update
	extern uint64_t g_joystickInputs;		// buttons 1-32 in bits 0-31, then D-pad up/right/down/left and the triggers
	int32_t PadBindingActions(uint32_t padBits);

	// Raw Input motion and the wheel come through the window procedure
	void HandleWindowMessage(uint32_t msg, uint32_t wParam, int32_t lParam);
#endif

	STATIC_ASSERT(sizeof(InputMapping) == 0x8);
}
