#include "Modern/ModernSettings.h"

#ifdef APPLY_FIXES

	#include "InputManager.h"
	#include "Renderer/Renderer.h"
	#include "Renderer/Sprite.h"
	#include "AudioManager/AudioManager.h"
	#include "Modern/Display.h"
	#include <math.h>
	#include <stddef.h>
	#include <stdio.h>
	#include <string.h>

namespace ModernSettings
{
	struct SettingsFile
	{
		uint32_t magic;
		uint32_t flags;
		int32_t mouseSensitivity;
		float physics[16];
		// Added after MDN3 without a new magic: a shorter file leaves these at their defaults
		int32_t startupVolume; // 0 to 10, the volume sliders' range; the game starts at it until a save sets its own
		int32_t resolutionWidth; // the render size, 0 for automatic (from the monitor)
		int32_t resolutionHeight;
		int32_t fpsLimit; // MIN_FPS_LIMIT to MAX_FPS_LIMIT
	};

	// The size of a file with everything up to and including a field
	#define SETTINGS_SIZE_TO(field) (offsetof(SettingsFile, field) + sizeof(((SettingsFile*)0)->field))

	const uint32_t SETTINGS_MAGIC_V1 = 0x4D444E31; // "MDN1": flags and sensitivity only
	const uint32_t SETTINGS_MAGIC_V2 = 0x4D444E32; // "MDN2": with the physics, jump height defaulting to 45
	const uint32_t SETTINGS_MAGIC = 0x4D444E33;	   // "MDN3": jump height defaulting to Toy 2's
	const char* SETTINGS_FILE = "modern.cfg";

	struct PhysicsDef
	{
		const char* name;
		const char* shortName; // fits the pause menu
		float defaultValue;
		float minValue;
		float maxValue;
		float step;
		float bigStep; // once left/right has been held a while
	};

	const PhysicsDef g_physicsDefs[PHYS_COUNT] = {
		{ "gravity", "gravity", 800, 0, 4000, 10, 100 },
		{ "accelerate", "accel", 10, 0, 100, 1, 10 },
		{ "airaccelerate", "airaccel", 10, 0, 1000, 1, 10 },
		{ "friction", "friction", 4, 0, 20, 0.5f, 2 },
		{ "edgefriction", "edgefric", 2, 0, 10, 0.5f, 1 },
		{ "stopspeed", "stopspeed", 100, 0, 1000, 10, 50 },
		{ "maxspeed", "maxspeed", 320, 0, 2000, 10, 50 },
		// Buzz's collision takes 16 bit moves, which caps this
		{ "maxvelocity", "maxvel", 2000, 100, 4000, 100, 500 },
		{ "forwardspeed", "fwdspeed", 400, 0, 2000, 10, 50 },
		{ "sidespeed", "sidespeed", 400, 0, 2000, 10, 50 },
		// Toy 2's jump (-1536 a 60th of a second, less 64 each): Half-Life's 45 can't get Buzz up the stairs he jumps
		{ "jump height", "jump", 100, 0, 500, 1, 10 },
		{ "double jump height", "dbl jump", 142, 0, 1000, 1, 10 },
		{ "physics fps", "fps", 100, 10, 1000, 1, 10 },
		// Half-Life's floors stop being ground past 45.57 degrees (a normal of 0.7 up). Toy 2's past 60 (a normal of half
		// up: its collision only counts a hit as a floor when the normal is under -8192 of -16384), which is the default.
		// The minimum of 1 also turns the 0 that settings files from before this was added hold into the default.
		{ "slippery slope angle", "slope", 60, 1, 89, 1, 5 },
	};

	SettingsFile g_settings;
	int32_t g_loaded;

	MenuState g_optionsMenu;
	MenuState g_pauseMenu;

	// Options screen blink
	int32_t g_flashState = 20;
	int32_t g_scrollDelay;

	void ResetPhysics()
	{
		for (int32_t i = 0; i < PHYS_COUNT; i++)
			g_settings.physics[i] = g_physicsDefs[i].defaultValue;
	}

	void Load()
	{
		g_loaded = 1;

		memset(&g_settings, 0, sizeof(g_settings));
		g_settings.magic = SETTINGS_MAGIC;
		g_settings.mouseSensitivity = DEFAULT_SENSITIVITY;
		g_settings.startupVolume = DEFAULT_STARTUP_VOLUME;
		g_settings.fpsLimit = MAX_FPS_LIMIT;
		ResetPhysics();

		SettingsFile loaded;
		FILE* file = fopen(SETTINGS_FILE, "rb");

		if (file)
		{
			size_t size = fread(&loaded, 1, sizeof(loaded), file);
			fclose(file);

			if (size >= 12 && (loaded.magic == SETTINGS_MAGIC || loaded.magic == SETTINGS_MAGIC_V2 || loaded.magic == SETTINGS_MAGIC_V1))
			{
				g_settings.flags = loaded.flags;
				g_settings.mouseSensitivity = loaded.mouseSensitivity;
			}

			if (size >= SETTINGS_SIZE_TO(physics) && (loaded.magic == SETTINGS_MAGIC || loaded.magic == SETTINGS_MAGIC_V2))
			{
				// The old default jump height becomes the new one
				if (loaded.magic == SETTINGS_MAGIC_V2 && loaded.physics[PHYS_JUMP_HEIGHT] == 45)
					loaded.physics[PHYS_JUMP_HEIGHT] = g_physicsDefs[PHYS_JUMP_HEIGHT].defaultValue;

				for (int32_t i = 0; i < PHYS_COUNT; i++)
				{
					float value = loaded.physics[i];

					if (value >= g_physicsDefs[i].minValue && value <= g_physicsDefs[i].maxValue)
						g_settings.physics[i] = value;
				}
			}

			if (size >= SETTINGS_SIZE_TO(startupVolume) && loaded.magic == SETTINGS_MAGIC && loaded.startupVolume >= 0 && loaded.startupVolume <= 10)
				g_settings.startupVolume = loaded.startupVolume;

			if (size >= SETTINGS_SIZE_TO(resolutionHeight) && loaded.magic == SETTINGS_MAGIC && loaded.resolutionWidth >= 0 && loaded.resolutionHeight >= 0
				&& loaded.resolutionWidth <= 16384 && loaded.resolutionHeight <= 16384)
			{
				g_settings.resolutionWidth = loaded.resolutionWidth;
				g_settings.resolutionHeight = loaded.resolutionHeight;
			}

			if (size >= SETTINGS_SIZE_TO(fpsLimit) && loaded.magic == SETTINGS_MAGIC && loaded.fpsLimit >= MIN_FPS_LIMIT && loaded.fpsLimit <= MAX_FPS_LIMIT)
				g_settings.fpsLimit = loaded.fpsLimit;
		}

		if (g_settings.mouseSensitivity < MIN_SENSITIVITY || g_settings.mouseSensitivity > MAX_SENSITIVITY)
			g_settings.mouseSensitivity = DEFAULT_SENSITIVITY;
	}

	void Save()
	{
		g_settings.magic = SETTINGS_MAGIC;

		FILE* file = fopen(SETTINGS_FILE, "wb");

		if (file)
		{
			fwrite(&g_settings, sizeof(g_settings), 1, file);
			fclose(file);
		}
	}

	SettingsFile* Get()
	{
		if (! g_loaded)
			Load();

		return &g_settings;
	}

	int32_t IsModernThirdPersonCamera() { return (Get()->flags & CLASSIC_THIRD_PERSON_CAMERA) == 0; }

	int32_t IsModernFirstPersonAim() { return (Get()->flags & CLASSIC_FIRST_PERSON_AIM) == 0; }

	int32_t IsRawMouseInput() { return (Get()->flags & CURSOR_MOUSE_INPUT) == 0; }

	int32_t GetMouseSensitivity() { return Get()->mouseSensitivity; }

	int32_t IsCameraCollision() { return (Get()->flags & NO_CAMERA_COLLISION) == 0; }

	int32_t IsFpsMovement() { return (Get()->flags & NO_FPS_MOVEMENT) == 0; }

	int32_t IsSeparateDoubleJump() { return (Get()->flags & SEPARATE_DOUBLE_JUMP) != 0; }

	int32_t IsAutoJump() { return (Get()->flags & NO_AUTO_JUMP) == 0; }

	int32_t IsStartFirstPerson() { return (Get()->flags & START_FIRST_PERSON) != 0; }

	int32_t IsSpeedometer() { return (Get()->flags & SPEEDOMETER) != 0; }

	int32_t IsJumpspeed() { return (Get()->flags & JUMPSPEED) != 0; }

	int32_t IsVisorReflection() { return (Get()->flags & HIDE_VISOR_REFLECTION) == 0; }

	float GetPhysics(int32_t which) { return Get()->physics[which]; }

	int32_t IsSkipIntro() { return (Get()->flags & SHOW_INTRO) == 0; }

	int32_t IsSkipCutscenes() { return (Get()->flags & SKIP_CUTSCENES) != 0; }

	int32_t GetStartupVolume() { return Get()->startupVolume; }

	int32_t IsFullscreen() { return (Get()->flags & WINDOWED) == 0; }

	int32_t GetDisplayMode()
	{
		if (Get()->flags & WINDOWED)
			return DISPLAY_WINDOWED;

		return (Get()->flags & EXCLUSIVE_FULLSCREEN) ? DISPLAY_EXCLUSIVE : DISPLAY_BORDERLESS;
	}

	void SetDisplay(int32_t mode, int32_t width, int32_t height)
	{
		SettingsFile* settings = Get();

		settings->flags &= ~(WINDOWED | EXCLUSIVE_FULLSCREEN);

		if (mode == DISPLAY_WINDOWED)
			settings->flags |= WINDOWED;
		else if (mode == DISPLAY_EXCLUSIVE)
			settings->flags |= EXCLUSIVE_FULLSCREEN;

		settings->resolutionWidth = width;
		settings->resolutionHeight = height;
		Save();
	}

	int32_t IsVsync() { return (Get()->flags & VSYNC) != 0; }

	void SetVsync(int32_t on)
	{
		Get()->flags = on ? Get()->flags | VSYNC : Get()->flags & ~VSYNC;
		Save();
	}

	int32_t GetFpsLimit() { return Get()->fpsLimit; }

	void SetFpsLimit(int32_t limit)
	{
		Get()->fpsLimit = limit < MIN_FPS_LIMIT ? MIN_FPS_LIMIT : limit > MAX_FPS_LIMIT ? MAX_FPS_LIMIT : limit;
		Save();
	}

	int32_t GetResolutionWidth() { return Get()->resolutionWidth; }

	int32_t GetResolutionHeight() { return Get()->resolutionHeight; }

	int32_t IsOriginalActivationRange() { return (Get()->flags & WIDE_ACTIVATION_RANGE) == 0; }

	int32_t IsUncapTextureSize() { return (Get()->flags & UNCAP_TEXTURE_SIZE) != 0; }
	int32_t IsTickFixes() { return (Get()->flags & NO_TICK_FIXES) == 0; }
	int32_t IsConveyorFix() { return IsTickFixes() && (Get()->flags & CONVEYOR_FIX) != 0; }
	int32_t IsUninvertedVisorAim() { return (Get()->flags & INVERTED_VISOR_AIM) == 0; }
	int32_t IsRightStickCamera() { return (Get()->flags & NO_RIGHT_STICK_CAMERA) == 0; }
	int32_t IsCancelOpensShortPause() { return (Get()->flags & CANCEL_OPENS_SHORT_PAUSE) != 0; }

	int32_t MouseToAngle(int32_t* remainder, int32_t mouseDelta, int32_t baseRate)
	{
		// baseRate/16 units per count at sensitivity 10, so the divisor is 16 * DEFAULT_SENSITIVITY
		const int32_t divisor = 16 * DEFAULT_SENSITIVITY;

		*remainder += mouseDelta * baseRate * GetMouseSensitivity();

		int32_t whole = *remainder / divisor;
		*remainder -= whole * divisor;

		return whole;
	}

	// "800", "0.5"
	void FormatValue(char* buffer, float value)
	{
		if (fabsf(value - floorf(value + 0.5f)) < 0.001f)
		{
			sprintf(buffer, "%d", (int32_t)floorf(value + 0.5f));
		}
		else
		{
			sprintf(buffer, "%.2f", value);

			char* end = buffer + strlen(buffer) - 1;

			while (*end == '0')
				*end-- = 0;
		}
	}

	int32_t GetRowCount(int32_t page)
	{
		if (page == PAGE_PHYSICS)
			return PHYS_COUNT + 1; // and "reset to defaults"

		if (page == PAGE_FIXES)
			return FIX_COUNT;

		return ROW_COUNT;
	}

	const char* OnOff(uint32_t flag, int32_t setMeansOff) { return ((Get()->flags & flag) != 0) == (setMeansOff != 0) ? "off" : "on"; }

	const char* GetRowText(int32_t page, int32_t row, char* buffer, int32_t shortText)
	{
		SettingsFile* settings = Get();

		if (page == PAGE_PHYSICS)
		{
			if (row == PHYS_COUNT)
				return shortText ? "reset" : "reset to defaults";

			char value[16];
			FormatValue(value, settings->physics[row]);
			sprintf(buffer, "%s %s", shortText ? g_physicsDefs[row].shortName : g_physicsDefs[row].name, value);

			return buffer;
		}

		if (page == PAGE_FIXES)
		{
			switch (row)
			{
				case FIX_INTRO:
					sprintf(buffer, shortText ? "intro %s" : "intro videos %s", OnOff(SHOW_INTRO, 0));
					return buffer;

				case FIX_CUTSCENES:
					sprintf(buffer, shortText ? "cutscenes %s" : "cutscene videos %s", OnOff(SKIP_CUTSCENES, 1));
					return buffer;

				case FIX_STARTUP_VOLUME:
					sprintf(buffer, shortText ? "start volume %d" : "startup volume %d", settings->startupVolume);
					return buffer;

				// Restart to apply
				case FIX_TEXTURES:
					sprintf(buffer, shortText ? "big textures %s*" : "uncapped textures %s (restart)", OnOff(UNCAP_TEXTURE_SIZE, 0));
					return buffer;

				case FIX_ACTIVATION:
					sprintf(buffer, shortText ? "wide activate %s" : "wide activation range %s", OnOff(WIDE_ACTIVATION_RANGE, 0));
					return buffer;

				case FIX_TICK:
					sprintf(buffer, shortText ? "60fps fixes %s" : "60 fps gameplay fixes %s", OnOff(NO_TICK_FIXES, 1));
					return buffer;

				case FIX_CONVEYOR:
					sprintf(buffer, shortText ? "conveyor fix %s" : "conveyor belt fix %s", OnOff(CONVEYOR_FIX, 0));
					return buffer;

				case FIX_INVERT_VISOR:
					sprintf(buffer, shortText ? "invert visor %s" : "invert visor aim %s", OnOff(INVERTED_VISOR_AIM, 0));
					return buffer;

				case FIX_RIGHT_STICK:
					sprintf(buffer, shortText ? "right stick %s" : "right stick camera %s", OnOff(NO_RIGHT_STICK_CAMERA, 1));
					return buffer;

				case FIX_SHORT_PAUSE:
					sprintf(buffer, shortText ? "cancel quits %s" : "cancel opens quit menu %s", OnOff(CANCEL_OPENS_SHORT_PAUSE, 0));
					return buffer;

				default:
					return "";
			}
		}

		switch (row)
		{
			case ROW_THIRD_PERSON:
				if (shortText)
					return (settings->flags & CLASSIC_THIRD_PERSON_CAMERA) ? "camera classic" : "camera modern";

				return (settings->flags & CLASSIC_THIRD_PERSON_CAMERA) ? "third person camera classic" : "third person camera modern";

			case ROW_FIRST_PERSON:
				if (shortText)
					return (settings->flags & CLASSIC_FIRST_PERSON_AIM) ? "aim classic" : "aim modern";

				return (settings->flags & CLASSIC_FIRST_PERSON_AIM) ? "first person aim classic" : "first person aim modern";

			case ROW_SENSITIVITY:
				sprintf(buffer, shortText ? "sensitivity %d" : "mouse sensitivity %d", settings->mouseSensitivity);
				return buffer;

			case ROW_RAW_INPUT:
				sprintf(buffer, shortText ? "raw input %s" : "raw mouse input %s", OnOff(CURSOR_MOUSE_INPUT, 1));
				return buffer;

			case ROW_CAMERA_COLLISION:
				sprintf(buffer, shortText ? "collision %s" : "camera collision %s", OnOff(NO_CAMERA_COLLISION, 1));
				return buffer;

			case ROW_FPS_MOVEMENT:
				sprintf(buffer, shortText ? "fps move %s" : "fps movement %s", OnOff(NO_FPS_MOVEMENT, 1));
				return buffer;

			case ROW_START_FIRST_PERSON:
				sprintf(buffer, shortText ? "start in fps %s" : "start in first person %s", OnOff(START_FIRST_PERSON, 0));
				return buffer;

			case ROW_SEPARATE_DOUBLE_JUMP:
				sprintf(buffer, shortText ? "sep dbljump %s" : "separate double jump %s", OnOff(SEPARATE_DOUBLE_JUMP, 0));
				return buffer;

			case ROW_AUTO_JUMP:
				sprintf(buffer, "auto jump %s", OnOff(NO_AUTO_JUMP, 1));
				return buffer;

			case ROW_SPEEDOMETER:
				sprintf(buffer, "speedometer %s", OnOff(SPEEDOMETER, 0));
				return buffer;

			case ROW_JUMPSPEED:
				sprintf(buffer, "jumpspeed %s", OnOff(JUMPSPEED, 0));
				return buffer;

			case ROW_VISOR_REFLECTION:
				sprintf(buffer, shortText ? "reflection %s" : "visor reflection %s", OnOff(HIDE_VISOR_REFLECTION, 1));
				return buffer;

			case ROW_PHYSICS:
				return shortText ? "fps physics" : "fps movement physics";

			case ROW_FIXES:
				return shortText ? "fixes" : "toystory2fix options";

			default:
				return "";
		}
	}

	int32_t HasArrows(int32_t page, int32_t row, int32_t* left, int32_t* right)
	{
		SettingsFile* settings = Get();

		*left = 1;
		*right = 1;

		if (page == PAGE_PHYSICS)
		{
			if (row == PHYS_COUNT)
			{
				*left = 0;
				*right = 0;
			}
			else
			{
				*left = settings->physics[row] > g_physicsDefs[row].minValue;
				*right = settings->physics[row] < g_physicsDefs[row].maxValue;
			}
		}
		else if (page == PAGE_FIXES)
		{
			if (row == FIX_STARTUP_VOLUME)
			{
				*left = settings->startupVolume > 0;
				*right = settings->startupVolume < 10;
			}
		}
		else if (row == ROW_SENSITIVITY)
		{
			*left = settings->mouseSensitivity > MIN_SENSITIVITY;
			*right = settings->mouseSensitivity < MAX_SENSITIVITY;
		}
		else if (row == ROW_PHYSICS || row == ROW_FIXES)
		{
			*left = 0;
			*right = 0;
		}

		return *left || *right;
	}

	// Steps a value row (sensitivity, a physics value). Returns whether it changed.
	int32_t StepValue(int32_t page, int32_t row, int32_t direction, int32_t big)
	{
		SettingsFile* settings = Get();

		if (page == PAGE_PHYSICS)
		{
			if (row >= PHYS_COUNT)
				return 0;

			const PhysicsDef* def = &g_physicsDefs[row];
			float value = settings->physics[row] + direction * (big ? def->bigStep : def->step);

			if (value < def->minValue)
				value = def->minValue;

			if (value > def->maxValue)
				value = def->maxValue;

			if (value == settings->physics[row])
				return 0;

			settings->physics[row] = value;
			return 1;
		}

		if (page == PAGE_FIXES)
		{
			int32_t volume = settings->startupVolume + direction;

			if (volume < 0 || volume > 10)
				return 0;

			settings->startupVolume = volume;
			return 1;
		}

		int32_t value = settings->mouseSensitivity + direction;

		if (value < MIN_SENSITIVITY || value > MAX_SENSITIVITY)
			return 0;

		settings->mouseSensitivity = value;
		return 1;
	}

	int32_t IsValueRow(int32_t page, int32_t row)
	{
		if (page == PAGE_PHYSICS)
			return row < PHYS_COUNT;

		if (page == PAGE_FIXES)
			return row == FIX_STARTUP_VOLUME;

		return row == ROW_SENSITIVITY;
	}

	int32_t HandleLeftRight(MenuState* menu, int32_t cur, int32_t pressed, int32_t frameDelta)
	{
		int32_t direction = (cur & INPUT_RIGHT) != 0 ? 1 : -1;
		int32_t changed = 0;

		if ((cur & (INPUT_LEFT | INPUT_RIGHT)) == 0)
		{
			menu->changeDelay = 0;
			menu->repeats = 0;
		}

		if (menu->changeDelay > 0)
			menu->changeDelay -= frameDelta;

		if (IsValueRow(menu->page, menu->row))
		{
			// Steps once per press, then repeats while held, in bigger steps after a while
			if (menu->changeDelay <= 0 && (cur & (INPUT_LEFT | INPUT_RIGHT)) != 0)
			{
				int32_t firstPress = (pressed & (INPUT_LEFT | INPUT_RIGHT)) != 0;

				if (firstPress)
					menu->repeats = 0;
				else
					++menu->repeats;

				changed = StepValue(menu->page, menu->row, direction, menu->repeats > 12);
				menu->changeDelay = firstPress ? 20 : 6;
			}
		}
		else if (menu->page == PAGE_MAIN && (pressed & (INPUT_LEFT | INPUT_RIGHT)) != 0)
		{
			static const uint32_t toggles[ROW_COUNT] = {
				CLASSIC_THIRD_PERSON_CAMERA, CLASSIC_FIRST_PERSON_AIM, 0, CURSOR_MOUSE_INPUT, NO_CAMERA_COLLISION, NO_FPS_MOVEMENT, START_FIRST_PERSON, SEPARATE_DOUBLE_JUMP, NO_AUTO_JUMP, SPEEDOMETER, JUMPSPEED, HIDE_VISOR_REFLECTION, 0, 0,
			};

			if (toggles[menu->row])
			{
				Get()->flags ^= toggles[menu->row];
				changed = 1;
			}
		}
		else if (menu->page == PAGE_FIXES && (pressed & (INPUT_LEFT | INPUT_RIGHT)) != 0)
		{
			static const uint32_t toggles[FIX_COUNT] = {
				SHOW_INTRO, SKIP_CUTSCENES, 0, UNCAP_TEXTURE_SIZE, WIDE_ACTIVATION_RANGE, NO_TICK_FIXES, CONVEYOR_FIX, INVERTED_VISOR_AIM, NO_RIGHT_STICK_CAMERA, CANCEL_OPENS_SHORT_PAUSE,
			};

			if (toggles[menu->row])
			{
				Get()->flags ^= toggles[menu->row];
				changed = 1;

				if (toggles[menu->row] == WIDE_ACTIVATION_RANGE)
					Display::ApplyWidescreen(Display::GetRenderWidth(), Display::GetRenderHeight());
			}
		}

		if (changed)
			Save();

		return changed;
	}

	int32_t Select(MenuState* menu)
	{
		if (menu->page == PAGE_MAIN && (menu->row == ROW_PHYSICS || menu->row == ROW_FIXES))
		{
			menu->page = menu->row == ROW_PHYSICS ? PAGE_PHYSICS : PAGE_FIXES;
			menu->row = 0;
			menu->top = 0;
			return 1;
		}

		if (menu->page == PAGE_PHYSICS && menu->row == PHYS_COUNT)
		{
			Get();
			ResetPhysics();
			Save();
			return 1;
		}

		return 0;
	}

	int32_t Back(MenuState* menu)
	{
		if (menu->page == PAGE_MAIN)
			return 0;

		menu->row = menu->page == PAGE_PHYSICS ? ROW_PHYSICS : ROW_FIXES;
		menu->page = PAGE_MAIN;
		menu->top = 0;
		return 1;
	}

	int32_t ScrollToSelection(MenuState* menu, int32_t visibleRows)
	{
		int32_t count = GetRowCount(menu->page);

		if (menu->row < menu->top)
			menu->top = menu->row;

		if (menu->row >= menu->top + visibleRows)
			menu->top = menu->row - visibleRows + 1;

		if (menu->top > count - visibleRows)
			menu->top = count - visibleRows;

		if (menu->top < 0)
			menu->top = 0;

		return menu->top;
	}

	void ResetOptionsMenu()
	{
		g_optionsMenu.page = PAGE_MAIN;
		g_optionsMenu.top = 0;
	}

	int32_t HandleOptionsSelectBack()
	{
		int32_t cur = InputManager::g_curButtonsPressed;
		int32_t pressed = cur & ~InputManager::g_prevButtonsPressed;
		int32_t used = 0;

		if ((pressed & INPUT_CANCEL) != 0)
			used = Back(&g_optionsMenu);
		else if ((pressed & INPUT_JUMP) != 0)
			used = Select(&g_optionsMenu);

		if (used)
		{
			AudioManager::PlayOneShotSoundGlobal(0, 4608, 80, 80);

			// The options menu around this screen mustn't see these presses
			InputManager::g_prevButtonsPressed |= INPUT_JUMP | INPUT_CANCEL;
		}

		return used;
	}

	void ShowMenu()
	{
		const int32_t VISIBLE_ROWS = 6;
		const int32_t ROW_SPACING = 19;
		const int32_t FIRST_ROW_Y = 68;

		MenuState* menu = &g_optionsMenu;
		char buffer[32];
		int32_t count = GetRowCount(menu->page);
		int32_t top = ScrollToSelection(menu, VISIBLE_ROWS);

		Renderer::DrawMenuText(46,
			(char*)(menu->page == PAGE_PHYSICS ? "fps movement physics"
					: menu->page == PAGE_FIXES ? "toystory2fix options"
											   : "modernization settings"),
			0);

		// The selected row blinks, like the graphics options
		for (int32_t i = 0; i < VISIBLE_ROWS && top + i < count; i++)
		{
			int32_t row = top + i;

			// DrawMenuTextScaled rather than DrawMenuText, which draws 1-4 as controller buttons and has no 0 or '.'.
			// Centred at scale 2048, it places the letters exactly where DrawMenuText would.
			if (row != menu->row || g_flashState < 10)
				Renderer::DrawMenuTextScaled(160, FIRST_ROW_Y + ROW_SPACING * i, GetRowText(menu->page, row, buffer, 0), 0, 1, 2048);
		}

		// More above / below, like the controller screen
		if (g_flashState >= 10)
		{
			if (top > 0)
				Renderer::Sprite::DrawScaledFixed(152, FIRST_ROW_Y - 12, 67, 45, 255, 255, 255, 255, 4096, 4096);

			if (top + VISIBLE_ROWS < count)
				Renderer::Sprite::DrawScaledFixed(152, FIRST_ROW_Y + ROW_SPACING * VISIBLE_ROWS - 4, 67, 46, 255, 255, 255, 255, 4096, 4096);
		}

		Renderer::DrawMenuTextScaled(160, 186, "AB to select, CD to change", 0, 1, 1536);
		Renderer::DrawMenuTextScaled(160, 194, "jump:accept  cancel:go back", 0, 1, 1536);

		int32_t showLeft;
		int32_t showRight;
		int32_t arrowY = FIRST_ROW_Y - 3 + ROW_SPACING * (menu->row - top);

		HasArrows(menu->page, menu->row, &showLeft, &showRight);

		if (showLeft)
			Renderer::Sprite::DrawScaledFixed(30, arrowY, 56, 3, 255, 255, 255, 255, 2048, 2048);

		if (showRight)
			Renderer::Sprite::DrawScaledFixed(275, arrowY, 56, 2, 255, 255, 255, 255, 2048, 2048);

		int32_t frameDelta = Renderer::g_frameDelta;
		g_flashState -= frameDelta;

		if (g_flashState < 0)
			g_flashState += 20;

		int32_t cur = InputManager::g_curButtonsPressed;
		int32_t pressed = cur & ~InputManager::g_prevButtonsPressed;

		// Up and down repeat while held
		if (g_scrollDelay > 0)
			g_scrollDelay -= frameDelta;

		if (g_scrollDelay <= 0)
		{
			if ((cur & INPUT_UP) != 0 && menu->row > 0)
			{
				--menu->row;
				g_scrollDelay = 15;
				AudioManager::PlayOneShotSoundGlobal(0, 4608, 80, 80);
			}
			else if ((cur & INPUT_DOWN) != 0 && menu->row < count - 1)
			{
				++menu->row;
				g_scrollDelay = 15;
				AudioManager::PlayOneShotSoundGlobal(0, 4608, 80, 80);
			}
		}

		if (HandleLeftRight(menu, cur, pressed, frameDelta))
			AudioManager::PlayOneShotSoundGlobal(1, 4608, 80, 80);
	}
}

#endif
