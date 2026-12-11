#include "SaveManager.h"
#include "InputManager.h"
#include "AudioManager/AudioManager.h"
#include "Toy2/Toy2.h"

#include <MEMORY.H>
#include <STDIO.H>
#include <STRING.H>

namespace SaveManager
{
	// GLOBAL: TOY2 0x0052EF90
	Save0Data g_save0Data;

	// GLOBAL: TOY2 0x00529B08
	Save99Data g_save99Data;

	// GLOBAL: TOY2 0x00830CA8
	uint32_t g_curLevelTokenData;

	// GLOBAL: TOY2 0x00830E24
	uint32_t g_saveUnlocksCache;

	// FUNCTION: TOY2 0x00415180 [MATCHED]
	void AddInputEntry(ToyInputCodes inputCode, GameControlId controlId)
	{
		int32_t saveStructIndex = 0;

		for (int32_t i = 0; i < 38; i++)
		{
			if (g_save99Data.saveStructs[i].dInputCode != -1)
			{
				if (saveStructIndex != i)
				{
					g_save99Data.saveStructs[saveStructIndex].dInputCode = g_save99Data.saveStructs[i].dInputCode;
					g_save99Data.saveStructs[saveStructIndex].gameControlId = g_save99Data.saveStructs[i].gameControlId;

					g_save99Data.saveStructs[i].dInputCode = -1;
					g_save99Data.saveStructs[i].gameControlId = 0;
				}

				++saveStructIndex;
			}
		}

		if (saveStructIndex < 38)
		{
			g_save99Data.saveStructs[saveStructIndex].dInputCode = inputCode;
			g_save99Data.saveStructs[saveStructIndex].gameControlId = controlId;
		}
	}

	// FUNCTION: TOY2 0x00414F20 [MATCHED]
	void Init()
	{
		memset(InputManager::g_previousInputStates, 255, sizeof(InputManager::g_previousInputStates));

		// Clear Save99Data entries
		for (int32_t i = 0; i < 38; i++)
		{
			g_save99Data.saveStructs[i].dInputCode = TOY_INPUT_UNKNOWN;
			g_save99Data.saveStructs[i].gameControlId = 0;
		}

#ifdef APPLY_FIXES
		// Modern defaults: WASD, mouse to fire and spin, F for the visor, Escape to pause.
		// The arrows, Escape (cancel/menu), F1 and F2 are added back below as fixed fallbacks.
		g_save99Data.unused1 = CONTROLS_VERSION_MODERN;

		AddInputEntry(TOY_INPUT_W, INPUT_UP);
		AddInputEntry(TOY_INPUT_S, INPUT_DOWN);
		AddInputEntry(TOY_INPUT_A, INPUT_LEFT);
		AddInputEntry(TOY_INPUT_D, INPUT_RIGHT);
		AddInputEntry(TOY_INPUT_X, INPUT_CANCEL);
		AddInputEntry(TOY_INPUT_SPACE, INPUT_JUMP);
		AddInputEntry(TOY_INPUT_MOUSE_LEFT, INPUT_FIRE);
		AddInputEntry(TOY_INPUT_MOUSE_RIGHT, INPUT_SPIN);
		AddInputEntry(TOY_INPUT_NEXT, INPUT_CAMERA_RIGHT);
		AddInputEntry(TOY_INPUT_DEL, INPUT_CAMERA_LEFT);
		AddInputEntry(TOY_INPUT_Q, INPUT_TARGET_LOCK);
		AddInputEntry(TOY_INPUT_F, INPUT_VISOR_TOGGLE);
		AddInputEntry(TOY_INPUT_X, INPUT_SECRET_MENU);
		AddInputEntry(TOY_INPUT_ESC, INPUT_MENU);
		AddExtendedDefaults();
#else
		AddInputEntry(TOY_INPUT_CAPITALA, INPUT_UP);
		AddInputEntry(TOY_INPUT_CAPITALB, INPUT_DOWN);
		AddInputEntry(TOY_INPUT_CAPITALC, INPUT_LEFT);
		AddInputEntry(TOY_INPUT_CAPITALD, INPUT_RIGHT);
		AddInputEntry(TOY_INPUT_X, INPUT_CANCEL);
		AddInputEntry(TOY_INPUT_SPACE, INPUT_JUMP);
		AddInputEntry(TOY_INPUT_LCONTROL, INPUT_FIRE);
		AddInputEntry(TOY_INPUT_LSHIFT, INPUT_SPIN);
		AddInputEntry(TOY_INPUT_NEXT, INPUT_CAMERA_RIGHT);
		AddInputEntry(TOY_INPUT_DEL, INPUT_CAMERA_LEFT);
		AddInputEntry(TOY_INPUT_Q, INPUT_TARGET_LOCK);
		AddInputEntry(TOY_INPUT_TAB, INPUT_VISOR_TOGGLE);
		AddInputEntry(TOY_INPUT_X, INPUT_SECRET_MENU);
		AddInputEntry(TOY_INPUT_RETURNKEY, INPUT_MENU);
#endif
#ifdef APPLY_FIXES
		// An Xbox pad through DirectInput: A is joy 1, B joy 2, X joy 3, Y joy 4, LB joy 5, Start joy 8, the right stick's
		// click joy 10. The right stick turns the camera and the D-pad moves (InputManager), so neither needs a slot here.
		// B cancels as well as firing (ToyStory2Fix's defaults).
		AddInputEntry(TOY_INPUT_JOY2, INPUT_CANCEL);
		AddInputEntry(TOY_INPUT_JOY1, INPUT_JUMP);
		AddInputEntry(TOY_INPUT_JOY2, INPUT_FIRE);
		AddInputEntry(TOY_INPUT_JOY3, INPUT_SPIN);
		AddInputEntry(TOY_INPUT_JOY5, INPUT_TARGET_LOCK);
		AddInputEntry(TOY_INPUT_JOY4, INPUT_VISOR_TOGGLE);
		AddInputEntry(TOY_INPUT_JOY10, INPUT_SECRET_MENU);
		AddInputEntry(TOY_INPUT_JOY8, INPUT_MENU);
#else
		AddInputEntry(TOY_INPUT_JOY10, INPUT_CANCEL);
		AddInputEntry(TOY_INPUT_JOY1, INPUT_JUMP);
		AddInputEntry(TOY_INPUT_JOY2, INPUT_FIRE);
		AddInputEntry(TOY_INPUT_JOY3, INPUT_SPIN);
		AddInputEntry(TOY_INPUT_JOY8, INPUT_CAMERA_RIGHT);
		AddInputEntry(TOY_INPUT_JOY7, INPUT_CAMERA_LEFT);
		AddInputEntry(TOY_INPUT_JOY5, INPUT_TARGET_LOCK);
		AddInputEntry(TOY_INPUT_JOY4, INPUT_VISOR_TOGGLE);
		AddInputEntry(TOY_INPUT_JOY10, INPUT_SECRET_MENU);
		AddInputEntry(TOY_INPUT_JOY9, INPUT_MENU);
#endif
		AddInputEntry(TOY_INPUT_CAPITALA, INPUT_UP);
		AddInputEntry(TOY_INPUT_CAPITALB, INPUT_DOWN);
		AddInputEntry(TOY_INPUT_CAPITALC, INPUT_LEFT);
		AddInputEntry(TOY_INPUT_CAPITALD, INPUT_RIGHT);
		AddInputEntry(TOY_INPUT_ESC, INPUT_CANCEL);
		AddInputEntry(TOY_INPUT_F1, INPUT_JUMP);
		AddInputEntry(TOY_INPUT_F2, INPUT_MENU);
	}

#ifdef APPLY_FIXES
	// Walk on Left Shift, as in Half-Life. Double jump and the second jump binding start unbound.
	void AddWalkDefault()
	{
		if (GetInputCodeByControlId(INPUT_EXT_WALK) == -1 && GetControlSettingId(TOY_INPUT_LSHIFT) == -1)
			AddInputEntry(TOY_INPUT_LSHIFT, INPUT_EXT_WALK);
	}

	// Left Shift used to be the double jump default: it walks now
	void MoveLeftShiftToWalk()
	{
		for (int32_t i = 0; i < 38; i++)
		{
			if (g_save99Data.saveStructs[i].dInputCode == TOY_INPUT_LSHIFT && g_save99Data.saveStructs[i].gameControlId == INPUT_EXT_DOUBLE_JUMP)
			{
				g_save99Data.saveStructs[i].dInputCode = -1;
				g_save99Data.saveStructs[i].gameControlId = 0;
			}
		}

		AddWalkDefault();
	}

	// The controls added with FPS movement
	void AddExtendedDefaults()
	{
		AddWalkDefault();

		if (GetControlSettingId(TOY_INPUT_LCONTROL) == -1)
			AddInputEntry(TOY_INPUT_LCONTROL, INPUT_EXT_DUCK);

		if (GetControlSettingId(TOY_INPUT_MOUSE_WHEEL_UP) == -1)
			AddInputEntry(TOY_INPUT_MOUSE_WHEEL_UP, INPUT_EXT_ZOOM_IN);

		if (GetControlSettingId(TOY_INPUT_MOUSE_WHEEL_DOWN) == -1)
			AddInputEntry(TOY_INPUT_MOUSE_WHEEL_DOWN, INPUT_EXT_ZOOM_OUT);
	}

	void AddFixedBindings()
	{
		// The control screen strips every Escape binding while it is open and only puts back Escape = cancel,
		// so the pause binding has to be restored with it
		AddInputEntry(TOY_INPUT_ESC, INPUT_CANCEL);
		AddInputEntry(TOY_INPUT_ESC, INPUT_MENU);
	}

	// Moves an action's stock controller button to another, or off (-1), if its bindings are still the stock key and
	// button (and reservedKey). Nothing changes if the new button already has a use other than sharedAction.
	// (ToyStory2Fix's ReplaceDefault)
	static void ReplaceStockButton(int32_t action, int32_t key, int32_t button, int32_t replacement, int32_t reservedKey, int32_t sharedAction)
	{
		int32_t hasKey = 0;
		SaveControlMapping* stock = 0;

		for (int32_t i = 0; i < 38; i++)
		{
			SaveControlMapping* mapping = &g_save99Data.saveStructs[i];

			if (mapping->dInputCode == -1)
				continue;

			if (mapping->dInputCode == replacement && mapping->gameControlId != sharedAction)
				return;

			if (! (mapping->gameControlId & action))
				continue;

			if (mapping->gameControlId != action)
				return;

			if (mapping->dInputCode == key)
				hasKey = 1;
			else if (mapping->dInputCode == button && ! stock)
				stock = mapping;
			else if (mapping->dInputCode != reservedKey)
				return;
		}

		if (hasKey && stock)
		{
			stock->dInputCode = replacement;
			stock->gameControlId = replacement == -1 ? 0 : action;
		}
	}

	// The controller defaults of MOD5, where the player hasn't changed them. Camera right first: it frees Start for menu.
	static void ApplyControllerDefaults()
	{
		ReplaceStockButton(INPUT_CAMERA_LEFT, TOY_INPUT_DEL, TOY_INPUT_JOY7, -1, -1, 0);
		ReplaceStockButton(INPUT_CAMERA_RIGHT, TOY_INPUT_NEXT, TOY_INPUT_JOY8, -1, -1, 0);
		ReplaceStockButton(INPUT_MENU, TOY_INPUT_ESC, TOY_INPUT_JOY9, TOY_INPUT_JOY8, TOY_INPUT_F2, 0);
		ReplaceStockButton(INPUT_CANCEL, TOY_INPUT_X, TOY_INPUT_JOY10, TOY_INPUT_JOY2, TOY_INPUT_ESC, INPUT_FIRE);
	}

	void MigrateControls()
	{
		if (g_save99Data.unused1 == CONTROLS_VERSION_MODERN)
			return;

		// Toy2099.sav files written before the modern defaults existed carry the original bindings
		if (g_save99Data.unused1 == CONTROLS_VERSION_MODERN_1)
		{
			// Keep the player's bindings, add the new controls
			AddExtendedDefaults();
		}
		else if (g_save99Data.unused1 == CONTROLS_VERSION_MODERN_2)
		{
			// Space used to double jump as well as jump, which made "separate double jump" do nothing for it
			for (int32_t i = 0; i < 38; i++)
			{
				if (g_save99Data.saveStructs[i].dInputCode == TOY_INPUT_SPACE && g_save99Data.saveStructs[i].gameControlId == INPUT_EXT_DOUBLE_JUMP)
				{
					g_save99Data.saveStructs[i].dInputCode = -1;
					g_save99Data.saveStructs[i].gameControlId = 0;
				}
			}

			MoveLeftShiftToWalk();
		}
		else if (g_save99Data.unused1 == CONTROLS_VERSION_MODERN_3)
			MoveLeftShiftToWalk();
		else if (g_save99Data.unused1 != CONTROLS_VERSION_MODERN_4)
		{
			Init();
			SaveToFile(99, 0);
			return;
		}

		ApplyControllerDefaults();
		g_save99Data.unused1 = CONTROLS_VERSION_MODERN;
		SaveToFile(99, 0);
	}
#endif

	// FUNCTION: TOY2 0x004A2C20 [MATCHED]
	void InitProgressData(Save0Data* save)
	{
		save->lastLevel = 0;
		save->unlocks = 0;
		save->health = 14;
		save->lives = 5;

		for (int32_t i = 1; i < 16; i++)
			save->tokens[i] = 0;

		for (int32_t j = 0; j < 48; j++)
			save->moviesUnlocked[j] = 0;
	}

	// FUNCTION: TOY2 0x004A2CC0 [MATCHED]
	void LoadProgressData(Save0Data* save)
	{
		Toy2::g_buzzActor.lives = save->lives;
		Toy2::g_playerUnlocks = save->unlocks;

		int16_t levelIndex = save->lastLevel;

		Toy2::g_levelIndex = levelIndex;
		Toy2::g_buzzActor.health = save->health;

		if (Toy2::g_levelIndex > 14)
			Toy2::g_levelIndex = 14;
		else if (Toy2::g_levelIndex < 0)
			Toy2::g_levelIndex = 0;

		g_curLevelTokenData = save->tokens[Toy2::g_levelFileConversion[Toy2::g_levelIndex]];

		AudioManager::SetVolumes(2 * Toy2::g_musicSliderToAmplitude[save->musicVolume] / 3, 3 * Toy2::g_soundSliderToAmplitude[save->soundVolume] / 2);
	}

	// FUNCTION: TOY2 0x0049B830 [MATCHED]
	void SaveToFile(int32_t saveNum, const char* saveName)
	{
		const char* emptyStrPtr = saveName;
		char emptyStr = Toy2::g_emptyStr[0];

		if (! saveName)
			emptyStrPtr = &emptyStr;

		char buffer[256];
		sprintf(buffer, TOY2_SAVE_FILE_FORMAT, saveNum);

		FILE* fileHandle = fopen(buffer, "wb");

		if (fileHandle)
		{
			size_t strCount = strlen(emptyStrPtr);
			fwrite(&strCount, 1, sizeof(size_t), fileHandle);

			if (strCount)
				fwrite(emptyStrPtr, 1, strCount, fileHandle);

			if (saveNum == 99)
				fwrite(&g_save99Data, 1, sizeof(Save99Data), fileHandle);
			else
				fwrite(&g_save0Data, 1, sizeof(Save0Data), fileHandle);

			fclose(fileHandle);
		}
	}

	// FUNCTION: TOY2 0x004151E0 [MATCHED]
	void ClearBindByControlId(GameControlId controlId)
	{
		for (int32_t i = 0; i < 38; i++)
		{
			if (g_save99Data.saveStructs[i].gameControlId == controlId)
			{
				g_save99Data.saveStructs[i].dInputCode = -1;
				g_save99Data.saveStructs[i].gameControlId = 0;
			}
		}
	}

	// FUNCTION: TOY2 0x00415210 [MATCHED]
	void ClearBindByInputCode(ToyInputCodes inputCode)
	{
		for (int32_t i = 0; i < 38; i++)
		{
			if (g_save99Data.saveStructs[i].dInputCode == inputCode)
			{
				g_save99Data.saveStructs[i].dInputCode = -1;
				g_save99Data.saveStructs[i].gameControlId = 0;
			}
		}
	}

	// FUNCTION: TOY2 0x00415240 [MATCHED]
	int32_t GetInputCodeByControlId(GameControlId controlId)
	{
		for (int32_t i = 0; i < 38; i++)
		{
			if (g_save99Data.saveStructs[i].gameControlId == controlId)
				return g_save99Data.saveStructs[i].dInputCode;
		}

		return -1;
	}

	// FUNCTION: TOY2 0x00415270 [MATCHED]
	int32_t GetControlSettingId(ToyInputCodes inputCode)
	{
		for (int32_t i = 0; i < 38; i++)
		{
			if (g_save99Data.saveStructs[i].dInputCode == inputCode)
				return g_save99Data.saveStructs[i].gameControlId;
		}

		return -1;
	}

	// FUNCTION: TOY2 0x00498470 [MATCHED]
	void SetLightShadowEffects(uint32_t on) { g_save0Data.lightShadowEffects = on; }

	// FUNCTION: TOY2 0x004A2C80 [MATCHED]
	void TransferProgressData(Save0Data* saveData)
	{
		saveData->lives = Toy2::g_buzzActor.lives;
		saveData->lastLevel = Toy2::g_levelIndex;
		saveData->unlocks = Toy2::g_playerUnlocks;
		saveData->health = Toy2::g_buzzActor.health;
	}
}
