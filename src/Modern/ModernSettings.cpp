#include "Modern/ModernSettings.h"

#ifdef APPLY_FIXES

	#include "InputManager.h"
	#include "Renderer/Renderer.h"
	#include "Renderer/Sprite.h"
	#include "AudioManager/AudioManager.h"
	#include <stdio.h>
	#include <string.h>

namespace ModernSettings
{
	struct SettingsFile
	{
		uint32_t magic;
		uint32_t flags;
		int32_t mouseSensitivity;
	};

	const uint32_t SETTINGS_MAGIC = 0x4D444E31; // "MDN1"
	const char* SETTINGS_FILE = "modern.cfg";

	SettingsFile g_settings;
	int32_t g_loaded;

	// Options screen state
	int32_t g_selectedRow;
	int32_t g_flashState = 20;
	int32_t g_scrollDelay;
	int32_t g_changeDelay;

	void Load()
	{
		g_loaded = 1;

		g_settings.magic = SETTINGS_MAGIC;
		g_settings.flags = 0;
		g_settings.mouseSensitivity = DEFAULT_SENSITIVITY;

		SettingsFile loaded;
		FILE* file = fopen(SETTINGS_FILE, "rb");

		if (file)
		{
			if (fread(&loaded, sizeof(loaded), 1, file) == 1 && loaded.magic == SETTINGS_MAGIC)
				g_settings = loaded;

			fclose(file);
		}

		if (g_settings.mouseSensitivity < MIN_SENSITIVITY || g_settings.mouseSensitivity > MAX_SENSITIVITY)
			g_settings.mouseSensitivity = DEFAULT_SENSITIVITY;
	}

	void Save()
	{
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

	const char* GetRowText(int32_t row, char* buffer, int32_t shortText)
	{
		SettingsFile* settings = Get();

		if (shortText)
		{
			switch (row)
			{
				case ROW_THIRD_PERSON:
					return (settings->flags & CLASSIC_THIRD_PERSON_CAMERA) ? "camera classic" : "camera modern";
				case ROW_FIRST_PERSON:
					return (settings->flags & CLASSIC_FIRST_PERSON_AIM) ? "aim classic" : "aim modern";
				case ROW_SENSITIVITY:
					sprintf(buffer, "sensitivity %d", settings->mouseSensitivity);
					return buffer;
				case ROW_RAW_INPUT:
					return (settings->flags & CURSOR_MOUSE_INPUT) ? "raw input off" : "raw input on";
				case ROW_CAMERA_COLLISION:
					return (settings->flags & NO_CAMERA_COLLISION) ? "collision off" : "collision on";
				default:
					return "";
			}
		}

		switch (row)
		{
			case ROW_THIRD_PERSON:
				return (settings->flags & CLASSIC_THIRD_PERSON_CAMERA) ? "third person camera classic" : "third person camera modern";
			case ROW_FIRST_PERSON:
				return (settings->flags & CLASSIC_FIRST_PERSON_AIM) ? "first person aim classic" : "first person aim modern";
			case ROW_SENSITIVITY:
				sprintf(buffer, "mouse sensitivity %d", settings->mouseSensitivity);
				return buffer;
			case ROW_RAW_INPUT:
				return (settings->flags & CURSOR_MOUSE_INPUT) ? "raw mouse input off" : "raw mouse input on";
			case ROW_CAMERA_COLLISION:
				return (settings->flags & NO_CAMERA_COLLISION) ? "camera collision off" : "camera collision on";
			default:
				return "";
		}
	}

	int32_t ChangeRow(int32_t row, int32_t direction)
	{
		SettingsFile* settings = Get();
		uint32_t toggle = 0;

		switch (row)
		{
			case ROW_THIRD_PERSON:
				toggle = CLASSIC_THIRD_PERSON_CAMERA;
				break;
			case ROW_FIRST_PERSON:
				toggle = CLASSIC_FIRST_PERSON_AIM;
				break;
			case ROW_RAW_INPUT:
				toggle = CURSOR_MOUSE_INPUT;
				break;
			case ROW_CAMERA_COLLISION:
				toggle = NO_CAMERA_COLLISION;
				break;
			case ROW_SENSITIVITY:
			{
				int32_t value = settings->mouseSensitivity + direction;

				if (value < MIN_SENSITIVITY || value > MAX_SENSITIVITY)
					return 0;

				settings->mouseSensitivity = value;
				Save();
				return 1;
			}
			default:
				return 0;
		}

		settings->flags ^= toggle;
		Save();
		return 1;
	}

	int32_t MouseToAngle(int32_t* remainder, int32_t mouseDelta, int32_t baseRate)
	{
		// baseRate/16 units per count at sensitivity 10, so the divisor is 16 * DEFAULT_SENSITIVITY
		const int32_t divisor = 16 * DEFAULT_SENSITIVITY;

		*remainder += mouseDelta * baseRate * GetMouseSensitivity();

		int32_t whole = *remainder / divisor;
		*remainder -= whole * divisor;

		return whole;
	}

	void ShowMenu()
	{
		SettingsFile* settings = Get();
		char buffer[32];

		Renderer::DrawMenuText(46, (char*)"modernization settings", 0);

		// The selected row blinks, like the graphics options
		for (int32_t row = 0; row < ROW_COUNT; row++)
		{
			if (row != g_selectedRow || g_flashState < 10)
				Renderer::DrawMenuText(70 + 22 * row, (char*)GetRowText(row, buffer), 0);
		}

		Renderer::DrawMenuTextScaled(160, 184, "AB to select, CD to change", 0, 1, 1536);
		Renderer::DrawMenuTextScaled(160, 192, "jump:accept  cancel:go back", 0, 1, 1536);

		int32_t arrowY = 67 + 22 * g_selectedRow;
		int32_t showLeft = g_selectedRow != ROW_SENSITIVITY || settings->mouseSensitivity > MIN_SENSITIVITY;
		int32_t showRight = g_selectedRow != ROW_SENSITIVITY || settings->mouseSensitivity < MAX_SENSITIVITY;

		if (showLeft)
			Renderer::Sprite::DrawScaledFixed(40, arrowY, 56, 3, 255, 255, 255, 255, 2048, 2048);

		if (showRight)
			Renderer::Sprite::DrawScaledFixed(265, arrowY, 56, 2, 255, 255, 255, 255, 2048, 2048);

		int32_t frameDelta = Renderer::g_frameDelta;
		g_flashState -= frameDelta;

		if (g_flashState < 0)
			g_flashState += 20;

		int16_t cur = InputManager::g_curButtonsPressed;
		int16_t pressed = cur & ~InputManager::g_prevButtonsPressed;

		// Up and down repeat while held
		if (g_scrollDelay > 0)
			g_scrollDelay -= frameDelta;

		if (g_scrollDelay <= 0)
		{
			if ((cur & INPUT_UP) != 0 && g_selectedRow > 0)
			{
				--g_selectedRow;
				g_scrollDelay = 15;
				AudioManager::PlayOneShotSoundGlobal(0, 4608, 80, 80);
			}
			else if ((cur & INPUT_DOWN) != 0 && g_selectedRow < ROW_COUNT - 1)
			{
				++g_selectedRow;
				g_scrollDelay = 15;
				AudioManager::PlayOneShotSoundGlobal(0, 4608, 80, 80);
			}
		}

		if ((cur & (INPUT_LEFT | INPUT_RIGHT)) == 0)
			g_changeDelay = 0;

		if (g_changeDelay > 0)
			g_changeDelay -= frameDelta;

		int32_t direction = (cur & INPUT_RIGHT) != 0 ? 1 : -1;
		int32_t changed = 0;

		if (g_selectedRow == ROW_SENSITIVITY)
		{
			// Steps once per press, then repeats while held
			if (g_changeDelay <= 0 && (cur & (INPUT_LEFT | INPUT_RIGHT)) != 0)
			{
				changed = ChangeRow(g_selectedRow, direction);
				g_changeDelay = (pressed & (INPUT_LEFT | INPUT_RIGHT)) != 0 ? 20 : 6;
			}
		}
		else if ((pressed & (INPUT_LEFT | INPUT_RIGHT)) != 0)
		{
			changed = ChangeRow(g_selectedRow, direction);
		}

		if (changed)
			AudioManager::PlayOneShotSoundGlobal(1, 4608, 80, 80);
	}
}

#endif
