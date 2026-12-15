#include "InputManager.h"
#include "Toy2/D3DApp.h"
#include "SaveManager.h"
#include "Nu3D/Nu3D.h"

#include <DINPUT.H>
#include <string.h>

#ifdef APPLY_FIXES
#include "Modern/ModernSettings.h"
#include "Modern/Display.h"
#endif

namespace InputManager
{
	// GLOBAL: TOY2 0x00882794
	int16_t g_prevButtonsPressed;

	// GLOBAL: TOY2 0x0088279C
	int16_t g_curButtonsPressed;

	// GLOBAL: TOY2 0x00529B00
	int16_t g_buttonsPressed;

	// GLOBAL: TOY2 0x0052AD88
	int16_t g_directionInputState;

	// GLOBAL: TOY2 0x0052F2FE
	int16_t g_prevDirectionInputState;

	// GLOBAL: TOY2 0x0053C630
	int16_t g_directionInputState2Frames;

	// GLOBAL: TOY2 0x0053C632
	int16_t g_directionInputState3Frames;

	// GLOBAL: TOY2 0x00529C98
	int32_t g_inputManagerInit;

	// GLOBAL: TOY2 0x00529D3C
	int32_t g_directInputSuccess;

	// GLOBAL: TOY2 0x00529CA0
	int32_t g_isInputDeviceValid[4];

	// GLOBAL: TOY2 0x00529D28
	int32_t g_unused1;

	// GLOBAL: TOY2 0x00529D30
	int32_t g_unused2;

	// GLOBAL: TOY2 0x00529C90
	int32_t g_dInputDeviceCount;

	// GLOBAL: TOY2 0x00529C94
	LPDIRECTINPUTA g_directInput;

	// GLOBAL: TOY2 0x00529C9C
	LPDIRECTINPUTDEVICEA g_directInputDevice;

	// GLOBAL: TOY2 0x005298D0
	LPDIRECTINPUTDEVICE2A g_directInputDevices[4];

	// GLOBAL: TOY2 0x005297D0
	GUID g_dInputGuids[16];

	// GLOBAL: TOY2 0x00529A00
	uint8_t g_inputStates[256];

	// GLOBAL: TOY2 0x005298E0
	uint8_t g_previousInputStates[256];

	// GLOBAL: TOY2 0x00529B02
	int16_t g_joystickUnused1;

	// GLOBAL: TOY2 0x00529D34
	int16_t g_joystickUnused2;

	// GLOBAL: TOY2 0x00529D36
	int16_t g_joystickUnused3;

	// GLOBAL: TOY2 0x00529D38
	int16_t g_joystickUnused4;

	// GLOBAL: TOY2 0x00529D3A
	int16_t g_joystickUnused5;

	// GLOBAL: TOY2 0x00529CD0
	int16_t g_joystickUnused6;

	// GLOBAL: TOY2 0x00731CD8
	int32_t g_analogInputX;

	// GLOBAL: TOY2 0x00731CDC
	int32_t g_analogInputY;

	// GLOBAL: TOY2 0x00529CD8
	DIJOYSTATE g_joystickState;

	// GLOBAL: TOY2 0x00529CB4
	LPDIRECTINPUTDEVICE2A g_dInputUnused[4];

	// GLOBAL: TOY2 0x00529CC4
	int32_t g_joystickRawX;

	// GLOBAL: TOY2 0x00529CC8
	int32_t g_joystickRawY;

	// GLOBAL: TOY2 0x005299F8
	int32_t g_joystickDeadzoneThreshold1;

	// GLOBAL: TOY2 0x00529CCC
	int32_t g_joystickDeadzoneThreshold2;

	// GLOBAL: TOY2 0x00529D2C
	int32_t g_joystickDirectionLockState;

	// GLOBAL: TOY2 0x00830C34
	int32_t g_directionalInputCount;

	// GLOBAL: TOY2 0x00529CB0
	int16_t g_joystickConnected;

	// GLOBAL: TOY2 0x00529D40
	int32_t g_joystickDirectionFlags;

#ifdef APPLY_FIXES
	// Not in the original game: the mouse, for the modern bindings, camera and aim. Motion comes from Raw Input
	// (WM_INPUT, no pointer acceleration) or, with raw input off, from the Windows cursor (pointer speed and
	// "enhance pointer precision" apply). Buttons and the wheel come from Windows either way.
	int32_t g_rawAccumX;
	int32_t g_rawAccumY;
	int32_t g_wheelAccum;
	int32_t g_mouseCaptured;
	uint32_t g_gameplayTime;
	int32_t g_rawInputRegistered;
	int32_t g_mouseDeltaX;
	int32_t g_mouseDeltaY;
	int32_t g_mouseWheelDelta;
	uint8_t g_mouseButtonsDown[4];
	uint8_t g_mouseMiddleClicked;

	// Set by the menu loops: Enter (and keypad Enter) then also presses jump, which is how the menus select
	int32_t g_enterSelects = 1;

	// The INPUT_EXT_* controls, this update and the one before
	int32_t g_extButtons;
	int32_t g_prevExtButtons;

	// Mouse wheel notches this update, for the controls bound to the wheel. Each notch is a separate press, which
	// a held button state can't show, so jumping and zooming count them.
	int32_t g_wheelRemainder;
	int32_t g_wheelButtons; // the 16 bit buttons the wheel pressed this update (gameplay only)
	int32_t g_wheelJumpPresses;
	int32_t g_wheelDoubleJumpPresses;
	int32_t g_wheelZoomSteps; // + zooms out

	// Set around screens that run through the gameplay loop but are menus (the level selector)
	int32_t g_enterSelectsInGame;
#endif

	// GLOBAL: TOY2 0x00503860
	int16_t g_camMasks[24] = {
		(int16_t)INPUT_FIRE, INPUT_JUMP,		  INPUT_SPIN, INPUT_JUMP,	(int16_t)INPUT_FIRE, INPUT_CANCEL, INPUT_JUMP,	 INPUT_SPIN,
		INPUT_CANCEL,		 (int16_t)INPUT_FIRE, INPUT_JUMP, INPUT_CANCEL, INPUT_SPIN,			 INPUT_JUMP,   INPUT_CANCEL, INPUT_JUMP,
		(int16_t)INPUT_FIRE, INPUT_SPIN,		  INPUT_JUMP, INPUT_SPIN,	(int16_t)INPUT_FIRE, INPUT_SPIN,   INPUT_JUMP,	 (int16_t)INPUT_FIRE
	};

	// clang-format off
	// GLOBAL: TOY2 0x004ED398
	InputMapping g_inputMapping[] =
	{
		{ "esc", 1 },          { "1", 2 },            { "2", 3 },            { "3", 4 },
		{ "4", 5 },            { "5", 6 },            { "6", 7 },            { "7", 8 },
		{ "8", 9 },            { "9", 10 },           { "0", 11 },           { "minus", 12 },
		{ "equals", 13 },      { "back", 14 },        { "tab", 15 },         { "q", 16 },
		{ "w", 17 },           { "e", 18 },           { "r", 19 },           { "t", 20 },
		{ "y", 21 },           { "u", 22 },           { "i", 23 },           { "o", 24 },
		{ "p", 25 },           { "(", 26 },           { ")", 27 },           { "return", 28 },
		{ "lcontrol", 29 },    { "a", 30 },           { "s", 31 },           { "d", 32 },
		{ "f", 33 },           { "g", 34 },           { "h", 35 },           { "j", 36 },
		{ "k", 37 },           { "l", 38 },           { ";", 39 },           { "apostrophe", 40 },
		{ "grave", 41 },       { "lshift", 42 },      { "\\", 43 },          { "z", 44 },
		{ "x", 45 },           { "c", 46 },           { "v", 47 },           { "b", 48 },
		{ "n", 49 },           { "m", 50 },           { ",", 51 },           { ".", 52 },
		{ "/", 53 },           { "rshift", 54 },      { "multiply", 55 },    { "lmenu", 56 },
		{ "space", 57 },       { "capital", 58 },     { "f1", 59 },          { "f2", 60 },
		{ "f3", 61 },          { "f4", 62 },          { "f5", 63 },          { "f6", 64 },
		{ "f7", 65 },          { "f8", 66 },          { "f9", 67 },          { "f10", 68 },
		{ "numlock", 69 },     { "scroll", 70 },      { "pad 7", 71 },       { "pad 8", 72 },
		{ "pad 9", 73 },       { "subtract", 74 },    { "pad 4", 75 },       { "pad 5", 76 },
		{ "pad 6", 77 },       { "add", 78 },         { "pad 1", 79 },       { "pad 2", 80 },
		{ "pad 3", 81 },       { "pad 0", 82 },       { "pad .", 83 },       { "f11", 87 },
		{ "f12", 88 },         { "f13", 100 },        { "f14", 101 },        { "f15", 102 },
		{ "kana", 112 },       { "convert", 121 },    { "noconvert", 123 },  { "yen", 125 },
		{ "numpadequals", 141 }, { "circumflex", 144 }, { "at", 145 },       { "colon", 146 },
		{ "underline", 147 },  { "kanji", 148 },      { "stop", 149 },       { "ax", 150 },
		{ "unlabeled", 151 },  { "numpadenter", 156 }, { "rcontrol", 157 },  { "pad,", 179 },
		{ "divide", 181 },     { "sysrq", 183 },      { "rmenu", 184 },      { "home", 199 },
		{ "A", 200 },          { "prior", 201 },      { "C", 203 },          { "D", 205 },
		{ "end", 207 },        { "B", 208 },          { "next", 209 },       { "ins", 210 },
		{ "del", 211 },        { "lwin", 219 },       { "rwin", 220 },       { "apps", 221 },
		{ "joy 1", 1024 },     { "joy 2", 1025 },     { "joy 3", 1026 },     { "joy 4", 1027 },
		{ "joy 5", 1028 },     { "joy 6", 1029 },     { "joy 7", 1030 },     { "joy 8", 1031 },
		{ "joy 9", 1032 },     { "joy 10", 1033 },    { "joy 11", 1034 },    { "joy 12", 1035 },
		{ "joy 13", 1036 },    { "joy 14", 1037 },    { "joy 15", 1038 },    { "joy 16", 1039 },
		{ "joy 17", 1040 },    { "joy 18", 1041 },    { "joy 19", 1042 },    { "joy 20", 1043 },
		{ "joy 22", 1044 },    { "joy 23", 1045 },    { "joy 24", 1046 },    { "joy 25", 1047 },
		{ "joy 26", 1048 },    { "joy 27", 1049 },    { "joy 28", 1050 },    { "joy 29", 1051 },
		{ "pov up", 1052 },    { "pov right", 1053 }, { "pov down", 1054 },  { "pov left", 1055 },
		{ "direction pad", 2048 },
#ifdef APPLY_FIXES
		{ "mouse left", 0x500 },  { "mouse right", 0x501 }, { "mouse middle", 0x502 }, { "mouse 4", 0x503 },
		{ "wheel up", 0x504 },    { "wheel down", 0x505 },
		{ "dpad up", 0x422 },     { "dpad right", 0x423 },  { "dpad down", 0x424 },    { "dpad left", 0x425 },
		{ "l trigger", 0x426 },   { "r trigger", 0x427 },
#endif
		{ NULL, -1 }
	};
	// clang-format on
}

namespace InputManager
{
	// FUNCTION: TOY2 0x00414EA0 [MATCHED]
	BOOL WINAPI EnumDevices(LPCDIDEVICEINSTANCEA deviceInstance, LPVOID context)
	{
		GUID* lpContext = (GUID*)context;

		lpContext[g_dInputDeviceCount] = deviceInstance->guidInstance;

		++g_dInputDeviceCount;

		return g_dInputDeviceCount != 4;
	}

	// FUNCTION: TOY2 0x004152E0
	void Init()
	{
		LPDIRECTINPUTDEVICE devices[4];

		g_inputManagerInit = 0;
		g_directInputSuccess = 0;

		g_isInputDeviceValid[3] = 0;
		g_isInputDeviceValid[2] = 0;
		g_isInputDeviceValid[1] = 0;
		g_isInputDeviceValid[0] = 0;

		InputManager::g_unused1 = 0;
		InputManager::g_unused2 = 0;

		g_dInputDeviceCount = 0;

		if (! DirectInputCreateA(D3DApp::g_windowData.hInstance, 0x0500, &g_directInput, 0))
		{
			// clang-format off
			if (! g_directInput->CreateDevice(GUID_SysKeyboard, &g_directInputDevice, 0) 
				&& ! g_directInputDevice->SetDataFormat(&c_dfDIKeyboard)
				&& ! g_directInputDevice->SetCooperativeLevel(D3DApp::g_windowData.mainHwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE) && ! g_directInputDevice->Acquire())
			{
				g_directInputSuccess = 1;
			}

			if (! g_directInput->EnumDevices(4, EnumDevices, g_dInputGuids, 1))
			{
				int32_t deviceIdx = 0;

				if (g_dInputDeviceCount > 0)
				{
					LPGUID curGuid = g_dInputGuids;

					do
					{
						if (! g_directInput->CreateDevice(*curGuid, &devices[deviceIdx], 0))
						{
							LPDIRECTINPUTDEVICE2A* curDevice = &g_directInputDevices[deviceIdx];

							if (! devices[deviceIdx]->QueryInterface(IID_IDirectInputDevice2A, (LPVOID*)curDevice)
								&& ! (*curDevice)->SetDataFormat(&c_dfDIJoystick) 
								&& ! (*curDevice)->SetCooperativeLevel(D3DApp::g_windowData.mainHwnd, DISCL_FOREGROUND | DISCL_EXCLUSIVE)
								&& ! (*curDevice)->Acquire())
							{
								g_isInputDeviceValid[deviceIdx] = 1;
							}
						}

						++deviceIdx;
						++curGuid;

					} while (deviceIdx < g_dInputDeviceCount);
				}

				g_inputManagerInit = 1;
			}
			// clang-format on

#ifdef APPLY_FIXES
			// Mouse motion through Raw Input. Legacy mouse messages stay on, for the buttons and the wheel.
			RAWINPUTDEVICE device;
			device.usUsagePage = 1; // generic desktop
			device.usUsage = 2;		// mouse
			device.dwFlags = 0;
			device.hwndTarget = D3DApp::g_windowData.mainHwnd;
			g_rawInputRegistered = RegisterRawInputDevices(&device, 1, sizeof(device));
#endif
		}
	}

#ifdef APPLY_FIXES
	// Reads the mouse once per input update. Deltas cover the time since the previous update (one frame),
	// so nothing builds up while a menu or loading screen isn't looking at them.
	void ReleaseMouse()
	{
		if (g_mouseCaptured)
		{
			ClipCursor(0);
			ShowCursor(TRUE);
			g_mouseCaptured = 0;
		}
	}

	void HandleWindowMessage(uint32_t msg, uint32_t wParam, int32_t lParam)
	{
		if (msg == WM_INPUT)
		{
			RAWINPUT input;
			UINT size = sizeof(input);

			if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, &input, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1
				&& input.header.dwType == RIM_TYPEMOUSE && (input.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0)
			{
				g_rawAccumX += input.data.mouse.lLastX;
				g_rawAccumY += input.data.mouse.lLastY;
			}
		}
		else if (msg == WM_MOUSEWHEEL)
		{
			g_wheelAccum += (int16_t)HIWORD(wParam);
		}
		else if (msg == WM_ACTIVATEAPP && ! wParam)
		{
			ReleaseMouse();
		}
	}

	void UpdateMouseState()
	{
		g_wheelButtons = 0;
		g_wheelJumpPresses = 0;
		g_wheelDoubleJumpPresses = 0;
		g_wheelZoomSteps = 0;
		g_mouseDeltaX = 0;
		g_mouseDeltaY = 0;
		g_mouseWheelDelta = 0;
		g_mouseMiddleClicked = 0;

		HWND hwnd = D3DApp::g_windowData.mainHwnd;
		uint8_t wasMiddleDown = g_mouseButtonsDown[2];

		// In a window, the menus and the pause menu leave the cursor free; play (a recent gameplay frame) takes it back
		int32_t menuInWindow = Display::GetCurrentMode() == ModernSettings::DISPLAY_WINDOWED && GetTickCount() - g_gameplayTime > 250;

		if (! hwnd || GetForegroundWindow() != hwnd || IsIconic(hwnd) || menuInWindow)
		{
			// No focus, or a menu in a window: let the cursor go, and drop anything that came in meanwhile
			ReleaseMouse();
			memset(g_mouseButtonsDown, 0, sizeof(g_mouseButtonsDown));
			g_rawAccumX = 0;
			g_rawAccumY = 0;
			g_wheelAccum = 0;
			return;
		}

		RECT client;
		POINT centre;
		GetClientRect(hwnd, &client);
		MapWindowPoints(hwnd, 0, (POINT*)&client, 2);
		centre.x = (client.left + client.right) / 2;
		centre.y = (client.top + client.bottom) / 2;

		int32_t justCaptured = ! g_mouseCaptured;

		if (! g_mouseCaptured)
		{
			ShowCursor(FALSE);
			g_mouseCaptured = 1;
		}

		// Kept in the window, so clicks can't land on anything else
		ClipCursor(&client);

		if (ModernSettings::IsRawMouseInput() && g_rawInputRegistered)
		{
			g_mouseDeltaX = g_rawAccumX;
			g_mouseDeltaY = g_rawAccumY;
		}
		else
		{
			POINT cursor;

			if (GetCursorPos(&cursor))
			{
				g_mouseDeltaX = cursor.x - centre.x;
				g_mouseDeltaY = cursor.y - centre.y;
			}
		}

		g_rawAccumX = 0;
		g_rawAccumY = 0;

		// The first frame with focus would measure from wherever the cursor was
		if (justCaptured)
		{
			g_mouseDeltaX = 0;
			g_mouseDeltaY = 0;
		}

		SetCursorPos(centre.x, centre.y);

		g_mouseWheelDelta = g_wheelAccum;
		g_wheelAccum = 0;

		// GetAsyncKeyState gives the logical buttons, so a left-handed button swap is respected
		g_mouseButtonsDown[0] = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
		g_mouseButtonsDown[1] = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
		g_mouseButtonsDown[2] = (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;
		g_mouseButtonsDown[3] = (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) != 0;

		g_mouseMiddleClicked = g_mouseButtonsDown[2] && ! wasMiddleDown;

		// Whole notches (120 each); high resolution wheels send less at a time
		g_wheelRemainder += g_mouseWheelDelta;
		int32_t notches = g_wheelRemainder / 120;
		g_wheelRemainder -= notches * 120;

		int16_t buttons = g_buttonsPressed;

		for (SaveManager::SaveControlMapping* mapping = SaveManager::g_save99Data.saveStructs; mapping < SaveManager::g_save99Data.unusedStructs; ++mapping)
		{
			int32_t id = mapping->gameControlId;

			if (mapping->dInputCode >= TOY_INPUT_MOUSE_LEFT && mapping->dInputCode <= TOY_INPUT_MOUSE_4
				&& g_mouseButtonsDown[mapping->dInputCode - TOY_INPUT_MOUSE_LEFT])
			{
				buttons |= (uint16_t)id;
				g_extButtons |= id & ~0xFFFF;
			}

			int32_t presses = 0;

			if (mapping->dInputCode == TOY_INPUT_MOUSE_WHEEL_UP && notches > 0)
				presses = notches;

			if (mapping->dInputCode == TOY_INPUT_MOUSE_WHEEL_DOWN && notches < 0)
				presses = -notches;

			if (presses)
			{
				if (id == INPUT_JUMP || id == INPUT_EXT_JUMP2)
					g_wheelJumpPresses += presses;
				else if (id == INPUT_EXT_DOUBLE_JUMP)
					g_wheelDoubleJumpPresses += presses;
				else if (id == INPUT_EXT_ZOOM_IN)
					g_wheelZoomSteps -= presses;
				else if (id == INPUT_EXT_ZOOM_OUT)
					g_wheelZoomSteps += presses;

				// In play the wheel also holds its control for this update (not in menus, where jump selects)
				if (! g_enterSelects)
				{
					int32_t held = id == INPUT_EXT_JUMP2 ? INPUT_JUMP : id;

					// Only what nothing else holds, so a held key still reads as held
					g_wheelButtons |= held & 0xFFFF & ~(uint16_t)buttons;
					buttons |= (uint16_t)held;
					g_extButtons |= held & ~0xFFFF;
				}
			}
		}

		g_buttonsPressed = buttons;
	}
#endif

	// FUNCTION: TOY2 0x004157E0 [MATCHED]
	uint8_t IsKeyPressed(int32_t inputCode)
	{
		uint8_t currentState = g_inputStates[inputCode];
		uint8_t previousState = g_previousInputStates[inputCode];
		uint8_t result = currentState & previousState;

		g_previousInputStates[inputCode] = ~g_inputStates[inputCode];

		return result;
	}

#ifdef APPLY_FIXES
	// Not in the original game: the controller's right stick, D-pad and triggers (ToyStory2Fix's
	// EnhancedControllerSupport and BindRightAnalogStickToCamera)
	int32_t g_joystickValid;
	uint64_t g_joystickInputs;
	static int32_t s_rightStickCamera; // INPUT_CAMERA_LEFT/RIGHT, kept between updates for the hysteresis
	static int32_t s_triggerBits;	   // 16 left, 32 right

	// The controls bound to the pressed D-pad directions and triggers (bits as in g_joystickInputs >> 32). A D-pad
	// direction that isn't bound to a direction moves that way, without a slot in the binding table.
	int32_t PadBindingActions(uint32_t padBits)
	{
		uint32_t defaults = padBits & 15;
		int32_t bound = 0;

		for (SaveManager::SaveControlMapping* mapping = SaveManager::g_save99Data.saveStructs; mapping < SaveManager::g_save99Data.unusedStructs;
			 ++mapping)
		{
			if (mapping->dInputCode < TOY_INPUT_DPAD_UP || mapping->dInputCode > TOY_INPUT_RIGHT_TRIGGER)
				continue;

			uint32_t bit = 1u << (mapping->dInputCode - TOY_INPUT_DPAD_UP);

			if (! (padBits & bit))
				continue;

			bound |= mapping->gameControlId;

			if (mapping->gameControlId & (INPUT_UP | INPUT_RIGHT | INPUT_DOWN | INPUT_LEFT))
				defaults &= ~bit;
		}

		return bound | (defaults << 4); // up, right, down, left: INPUT_UP 0x10 to INPUT_LEFT 0x80
	}

	static void ReadControllerExtras(int32_t valid)
	{
		g_joystickValid = valid;

		if (! valid)
			return;

		// Xbox pads: the right stick on Rx/Ry and both triggers on Z. Pads with an Rz axis (PlayStation): the right stick
		// on Z/Rz. The device stays the same while the game runs, so look once.
		static int32_t probed, stickOnZ, hasStick, hasTriggers;

		if (! probed)
		{
			DIDEVICEOBJECTINSTANCEA object;
			LPDIRECTINPUTDEVICE2A device = g_directInputDevices[0];

			memset(&object, 0, sizeof(object));
			object.dwSize = sizeof(object);

			stickOnZ = SUCCEEDED(device->GetObjectInfo(&object, DIJOFS_RZ, DIPH_BYOFFSET));
			hasStick = SUCCEEDED(device->GetObjectInfo(&object, stickOnZ ? DIJOFS_Z : DIJOFS_RX, DIPH_BYOFFSET));
			hasTriggers = ! stickOnZ && SUCCEEDED(device->GetObjectInfo(&object, DIJOFS_Z, DIPH_BYOFFSET));
			probed = 1;
		}

		// 35% of the way out engages, under 25% releases (axes are 0-65535, as the game assumes)
		const int32_t engage = 0x8000 * 35 / 100;
		const int32_t release = 0x8000 * 25 / 100;
		int32_t stickX = (stickOnZ ? g_joystickState.lZ : g_joystickState.lRx) - 0x8000;

		if (! ModernSettings::IsRightStickCamera() || ! hasStick)
			s_rightStickCamera = 0;
		else if (stickX <= -engage)
			s_rightStickCamera = INPUT_CAMERA_LEFT;
		else if (stickX >= engage)
			s_rightStickCamera = INPUT_CAMERA_RIGHT;
		else if ((s_rightStickCamera == INPUT_CAMERA_LEFT && stickX > -release) || (s_rightStickCamera == INPUT_CAMERA_RIGHT && stickX < release))
			s_rightStickCamera = 0;

		int32_t z = g_joystickState.lZ - 0x8000;

		if (! hasTriggers)
			s_triggerBits = 0;
		else if (z >= engage)
			s_triggerBits = 16;
		else if (z <= -engage)
			s_triggerBits = 32;
		else if ((s_triggerBits == 16 && z < release) || (s_triggerBits == 32 && z > -release))
			s_triggerBits = 0;

		static const uint32_t povMasks[] = { 1, 3, 2, 6, 4, 12, 8, 9 };
		DWORD pov = g_joystickState.rgdwPOV[0];
		uint32_t pad = (LOWORD(pov) != 0xFFFF && pov < 36000 ? povMasks[((pov + 2250) / 4500) & 7] : 0) | s_triggerBits;

		g_joystickInputs = (uint64_t)pad << 32;

		for (int32_t i = 0; i < 32; i++)
		{
			if (g_joystickState.rgbButtons[i])
				g_joystickInputs |= 1ull << i;
		}

		int32_t controls = s_rightStickCamera | PadBindingActions(pad);

		g_buttonsPressed |= (uint16_t)controls;
		g_extButtons |= controls & ~0xFFFF;

		// Full speed, as the keys; a pushed left stick overrides this
		if (controls & (INPUT_UP | INPUT_RIGHT | INPUT_DOWN | INPUT_LEFT))
		{
			g_analogInputX = ((controls & INPUT_RIGHT) ? 0x8000 : 0) - ((controls & INPUT_LEFT) ? 0x8000 : 0);
			g_analogInputY = ((controls & INPUT_UP) ? 0x8000 : 0) - ((controls & INPUT_DOWN) ? 0x8000 : 0);
		}
	}
#endif

	// FUNCTION: TOY2 0x00414AF0
	void UpdateInputState()
	{
		int32_t hasDirectionalInput = 0;

		g_buttonsPressed = 0;

#ifdef APPLY_FIXES
		g_prevExtButtons = g_extButtons;
		g_extButtons = 0;
		g_joystickValid = 0;
#endif

		g_joystickUnused1 = 0;
		g_joystickUnused2 = 0;
		g_joystickUnused3 = 0;
		g_joystickUnused4 = 0;
		g_joystickUnused5 = 0;
		g_joystickUnused6 = 0;

		if (g_directInputSuccess)
		{
			Nu3D::MemSet32Util(g_inputStates, 64, 0);

			g_directInputDevice->Acquire();
			g_directInputDevice->GetDeviceState(256, g_inputStates);

			int32_t analogX = 0;
			int32_t analogY = 0;

			if (g_inputStates[DIK_RSHIFT])
				g_inputStates[DIK_LSHIFT] = 1;

			if (g_inputStates[DIK_RCONTROL])
				g_inputStates[DIK_LCONTROL] = 1;

			if (g_inputStates[DIK_RMENU])
				g_inputStates[DIK_LMENU] = 1;

			int16_t curButtonsPressed = g_buttonsPressed;
			SaveManager::SaveControlMapping* saveStructs = SaveManager::g_save99Data.saveStructs;

			do
			{
				int32_t key = saveStructs->dInputCode;

				if (saveStructs->dInputCode >= 0 && key < 1024)
				{
					int32_t keyPressed = g_inputStates[key];

					if (keyPressed)
					{
						curButtonsPressed |= (uint16_t)(saveStructs->gameControlId);
#ifdef APPLY_FIXES
						g_extButtons |= saveStructs->gameControlId & ~0xFFFF;
#endif
						hasDirectionalInput = 1;
						int32_t tempKeyPressed = keyPressed;
						keyPressed = 0;

						switch (saveStructs->gameControlId)
						{
							case INPUT_UP:
								analogY = 32768;
								break;

							case INPUT_RIGHT:
								analogX = 32768;
								break;

							case INPUT_DOWN:
								analogY = -32768;
								break;

							case INPUT_LEFT:
								analogX = -32768;
								break;

							default:
								keyPressed = tempKeyPressed;
								break;
						}
					}
				}

				++saveStructs;

			} while (saveStructs < SaveManager::g_save99Data.unusedStructs);

			g_buttonsPressed = curButtonsPressed;

			if (hasDirectionalInput)
			{
				g_analogInputX = analogX;
				g_analogInputY = analogY;
			}
		}

#ifdef APPLY_FIXES
		if (g_directInputSuccess && g_enterSelects && (g_inputStates[DIK_RETURN] || g_inputStates[DIK_NUMPADENTER]))
			g_buttonsPressed |= INPUT_JUMP;

		UpdateMouseState();
#endif

		if (g_isInputDeviceValid[0])
		{
			if (g_directInputDevices[0]->Poll())
				g_directInputDevices[0]->Acquire();

#ifdef APPLY_FIXES
			HRESULT joystickRead = g_directInputDevices[0]->GetDeviceState(80, &g_joystickState);

			if (joystickRead)
				g_directInputDevices[0]->Acquire();

			// The right stick, D-pad and triggers, into g_buttonsPressed with the keyboard's controls
			ReadControllerExtras(SUCCEEDED(joystickRead));
#else
			if (g_directInputDevices[0]->GetDeviceState(80, &g_joystickState))
				g_directInputDevices[0]->Acquire();
#endif

			int16_t joystickButtons = g_buttonsPressed;

			g_joystickRawX = g_joystickState.lX;
			g_joystickRawY = g_joystickState.lY;

			g_joystickDeadzoneThreshold1 = 11200;
			g_joystickDeadzoneThreshold2 = 11200;

			SaveManager::SaveControlMapping* joystickMapping = SaveManager::g_save99Data.saveStructs;

			do
			{
				int32_t dInputCode = joystickMapping->dInputCode;

#ifdef APPLY_FIXES
				// The original reads past g_previousInputStates into g_joystickState.rgbButtons, which only works with
				// VC6's layout of these globals
				if (joystickMapping->dInputCode >= 0x400 && dInputCode < 0x41F && g_joystickState.rgbButtons[dInputCode - 0x400])
#else
				if (joystickMapping->dInputCode >= 0x400 && dInputCode < 0x41F && g_previousInputStates[dInputCode + 40])
#endif
				{
					joystickButtons |= (uint16_t)(joystickMapping->gameControlId);
#ifdef APPLY_FIXES
					g_extButtons |= joystickMapping->gameControlId & ~0xFFFF;
#endif
				}

				++joystickMapping;

			} while (joystickMapping < SaveManager::g_save99Data.unusedStructs);

			uint8_t directionLockState = g_joystickDirectionLockState;

			g_buttonsPressed = joystickButtons;
			g_directionalInputCount = 1;
			g_joystickConnected = 1;

			int32_t joystickYAxis;
			int32_t joystickXAxis;

			if ((g_joystickDirectionLockState & 3) == 2)
			{
				joystickYAxis = (((g_joystickState.lX >> 8) & 0xFF) - 128) << 8;
				if (joystickYAxis <= -11200 || joystickYAxis >= 11200)
				{
					directionLockState = g_joystickDirectionLockState & 12;
					g_joystickDirectionLockState &= 12u;
				}
			}
			else
			{
				joystickYAxis = (((g_joystickState.lX >> 8) & 0xFF) - 128) << 8;
			}

			if ((directionLockState & 0xC) == 8)
			{
				joystickXAxis = (128 - ((g_joystickState.lY >> 8) & 0xFF)) << 8;

				if (joystickXAxis <= -11200 || joystickXAxis >= 11200)
					g_joystickDirectionLockState = directionLockState & 3;
			}
			else
			{
				joystickXAxis = (128 - ((g_joystickState.lY >> 8) & 0xFF)) << 8;
			}

			int32_t dirFlags = 0;
			int32_t anyDirectionActive = 0;
			g_joystickDirectionFlags = 0;

			if (joystickYAxis < -11200)
			{
				dirFlags = 128;
				anyDirectionActive = 1;
				g_joystickDirectionFlags = 128;
			}

			if (joystickYAxis > 11200)
			{
				dirFlags |= 32;
				anyDirectionActive = 1;
				g_joystickDirectionFlags = dirFlags;
			}

			if (joystickXAxis < -11200)
			{
				dirFlags |= 64;
				anyDirectionActive = 1;
				g_joystickDirectionFlags = dirFlags;
			}

			if (joystickXAxis <= 11200)
			{
				if (! anyDirectionActive)
					return;
			}
			else
			{
				dirFlags |= 16;
				g_joystickDirectionFlags = dirFlags;
			}

			g_analogInputX = joystickYAxis;
			g_analogInputY = joystickXAxis;

			g_buttonsPressed = dirFlags | joystickButtons;
		}
	}

	// FUNCTION: TOY2 0x00452180
	void UpdateButtonStates()
	{
		g_prevButtonsPressed = g_curButtonsPressed;
		UpdateInputState();

#ifdef APPLY_FIXES
		// The second jump binding presses jump
		if (g_extButtons & INPUT_EXT_JUMP2)
			g_buttonsPressed |= INPUT_JUMP;
#endif

		g_curButtonsPressed = g_buttonsPressed;
	}

	// FUNCTION: TOY2 0x00415120 [MATCHED]
	int32_t GetPressedInput()
	{
		for (int32_t i = 0; i < 256; i++)
		{
			if (g_inputStates[i])
				return i;
		}

#ifdef APPLY_FIXES
		for (int32_t m = 0; m < 4; m++)
		{
			if (g_mouseButtonsDown[m])
				return TOY_INPUT_MOUSE_LEFT + m;
		}

		if (g_mouseWheelDelta > 0)
			return TOY_INPUT_MOUSE_WHEEL_UP;

		if (g_mouseWheelDelta < 0)
			return TOY_INPUT_MOUSE_WHEEL_DOWN;
#endif

		for (int32_t j = 0; j < 32; j++)
		{
			if (g_joystickState.rgbButtons[j])
				return j + 1024;
		}

		return g_joystickDirectionFlags != 0 ? 2048 : -1;
	}

	// FUNCTION: TOY2 0x004152A0 [MATCHED]
	char* GetGameControlName(ToyInputCodes index)
	{
		for (int32_t i = 0; g_inputMapping[i].name; i++)
		{
			if (g_inputMapping[i].id == index)
				return g_inputMapping[i].name;
		}

		return 0;
	}

	// FUNCTION: TOY2 0x00415460
	void Cleanup()
	{
		if (g_directInput)
		{
			if (g_directInputDevice)
			{
				g_directInputDevice->Unacquire();
				g_directInputDevice->Release();
			}

#ifdef APPLY_FIXES
			ReleaseMouse();
#endif

			for (int32_t i = 0; i < 4; i++)
			{
				if (g_dInputUnused[i])
				{
					g_dInputUnused[i]->Unacquire();
					g_dInputUnused[i]->Release();
				}
			}

			g_directInput->Release();
		}
	}

	// FUNCTION: TOY2 0x00415800 [MATCHED]
	int32_t FindKeyPressed()
	{
		for (int32_t i = 1; i < 256; i++)
		{
			uint8_t currentState = g_inputStates[i];
			uint8_t previousState = g_previousInputStates[i];
			uint8_t result = currentState & previousState;

			g_previousInputStates[i] = ~g_inputStates[i];

			if (result)
				return i;
		}

		return 0;
	}

	// FUNCTION: TOY2 0x00415860 [MATCHED]
	int32_t FindKeyReleased()
	{
		for (int32_t i = 1; i < 256; i++)
		{
			uint8_t currentState = g_inputStates[i];
			uint8_t result = g_previousInputStates[i] & currentState;

			g_previousInputStates[i] = ~currentState;

			if (result)
				return i;
		}

		return 0;
	}

	// FUNCTION: TOY2 0x00498620 [MATCHED]
	int32_t GetCurButtonsPressed() { return g_curButtonsPressed; }
}
