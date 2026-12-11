#include "Modern/Display.h"

#ifdef APPLY_FIXES

	#include "Modern/ModernSettings.h"
	#include "DrawingDevice.h"
	#include "Logger.h"
	#include "Nu3D/Sprite.h"
	#include "Renderer/LensFlare.h"
	#include "Renderer/Renderer.h"
	#include "Toy2/Toy2.h"
	#include "Toy2/D3DApp.h"
	#include "SaveManager.h"
	#include <float.h>
	#include <math.h>
	#include <stdio.h>
	#include <wchar.h>
	#include <shellapi.h>
	#include <shobjidl.h>

namespace Nu3D
{
	extern int32_t g_maxTextureSize;
}

namespace Display
{
	float g_aspectScale = 1.0f;
	int32_t g_useGameplayPlanes;
	float g_gameplayPlanes[6][4];

	int32_t g_narrow;
	float g_origin = 0.5f;
	int32_t g_levelSelect;

	// -1: not given on the command line
	int32_t g_commandLineMode = -1;
	int32_t g_commandLineWidth = -1;
	int32_t g_commandLineHeight = -1;

	// The size the display was built at (the automatic one worked out), and how
	int32_t g_width;
	int32_t g_height;
	int32_t g_mode = ModernSettings::DISPLAY_BORDERLESS;
	int32_t g_fullscreen = 1; // borderless: the window covers the monitor, with bars around the picture
	HWND g_hwnd;

	void ReadCommandLine()
	{
		int32_t count;
		LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &count);

		if (! args)
			return;

		for (int32_t i = 1; i < count; i++)
		{
			if (! _wcsicmp(args[i], L"--fullscreen") || ! _wcsicmp(args[i], L"--borderless"))
				g_commandLineMode = ModernSettings::DISPLAY_BORDERLESS;
			else if (! _wcsicmp(args[i], L"--exclusive"))
				g_commandLineMode = ModernSettings::DISPLAY_EXCLUSIVE;
			else if (! _wcsicmp(args[i], L"--windowed"))
				g_commandLineMode = ModernSettings::DISPLAY_WINDOWED;
			else if (! _wcsicmp(args[i], L"-w") && i + 1 < count)
				g_commandLineWidth = _wtoi(args[++i]);
			else if (! _wcsicmp(args[i], L"-h") && i + 1 < count)
				g_commandLineHeight = _wtoi(args[++i]);
		}

		LocalFree(args);
	}

	int32_t GetMode() { return g_commandLineMode >= 0 ? g_commandLineMode : ModernSettings::GetDisplayMode(); }

	int32_t GetCurrentMode() { return g_mode; }

	int32_t IsFullscreen() { return GetMode() != ModernSettings::DISPLAY_WINDOWED; }

	int32_t GetWidth() { return g_commandLineWidth >= 0 ? g_commandLineWidth : ModernSettings::GetResolutionWidth(); }

	int32_t GetHeight() { return g_commandLineHeight >= 0 ? g_commandLineHeight : ModernSettings::GetResolutionHeight(); }

	int32_t GetRenderWidth() { return g_width; }

	int32_t GetRenderHeight() { return g_height; }

	void SelectDevice()
	{
		using namespace DrawingDevice;

		for (DDAppDevice::App* app = g_ddAppListHead; app; app = app->chainDDApp)
		{
			if (app->ref || ! (app->ddCaps1.dwCaps2 & DDCAPS2_CANRENDERWINDOWED))
				continue;

			for (DDAppDevice* device = app->deviceListHead; device; device = device->nextDevice)
			{
				if (device->isHardwareAccelerated && device->supportsCurrentMode && (device->deviceDesc.dwDeviceRenderBitDepth & DDBD_32))
				{
					device->canRenderWindowedOnPrimary = 1;
					app->primaryDevice = device;
					g_primaryDDApp = app;
					return;
				}
			}
		}

		// None: what EnumerateDrivers chose stays, as in ToyStory2Fix
		Logger::Log("Display::SelectDevice : no hardware device renders 32-bit in a window, keeping the enumerated one\n");
	}

	// The largest common mode the monitor fits (16:9 in fullscreen, 4:3 smaller than the monitor in a window), unless a
	// size is set
	void ResolveSize(int32_t mode, int32_t width, int32_t height, const RECT& monitor, int32_t* outWidth, int32_t* outHeight)
	{
		int32_t monitorWidth = monitor.right - monitor.left;
		int32_t monitorHeight = monitor.bottom - monitor.top;

		if (width > 0 || height > 0)
		{
			*outWidth = width > 0 ? width : monitorWidth;
			*outHeight = height > 0 ? height : monitorHeight;
			return;
		}

		// Exclusive fullscreen: the monitor's own mode
		if (mode == ModernSettings::DISPLAY_EXCLUSIVE)
		{
			*outWidth = monitorWidth;
			*outHeight = monitorHeight;
			return;
		}

		int32_t fullscreen = mode != ModernSettings::DISPLAY_WINDOWED;

		static const SIZE MODES_4X3[] = { { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 960 }, { 1440, 1080 }, { 1600, 1200 }, { 2048, 1536 } };
		static const SIZE MODES_16X9[] = { { 1024, 576 }, { 1280, 720 }, { 1366, 768 }, { 1600, 900 }, { 1920, 1080 } };

		const SIZE* modes = fullscreen ? MODES_16X9 : MODES_4X3;
		int32_t modeCount = fullscreen ? sizeof(MODES_16X9) / sizeof(SIZE) : sizeof(MODES_4X3) / sizeof(SIZE);
		int32_t margin = fullscreen ? 0 : 1; // a window is strictly smaller than the monitor
		SIZE selected = modes[0];

		for (int32_t i = 0; i < modeCount; i++)
		{
			if (modes[i].cx + margin > monitorWidth || modes[i].cy + margin > monitorHeight)
				break;

			selected = modes[i];
		}

		*outWidth = selected.cx;
		*outHeight = selected.cy;
	}

	RECT GetMonitorRect(HWND hwnd, RECT* work)
	{
		MONITORINFO monitor;
		monitor.cbSize = sizeof(monitor);
		GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);

		if (work)
			*work = monitor.rcWork;

		return monitor.rcMonitor;
	}

	// Window style, place and size for a mode, at the render size
	void PlaceWindow(HWND hwnd, int32_t mode)
	{
		RECT work;
		RECT bounds = GetMonitorRect(hwnd, &work);
		HWND insertAfter = HWND_NOTOPMOST;

		if (mode == ModernSettings::DISPLAY_WINDOWED)
		{
			SetClassLongPtrA(hwnd, GCLP_HCURSOR, (LONG_PTR)LoadCursor(0, IDC_ARROW));
			SetWindowLongA(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);

			bounds.left = 0;
			bounds.top = 0;
			bounds.right = g_width;
			bounds.bottom = g_height;

			AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE);
			OffsetRect(&bounds, work.left - bounds.left, work.top - bounds.top);
		}
		else
		{
			SetWindowLongA(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

			if (mode == ModernSettings::DISPLAY_EXCLUSIVE)
				insertAfter = HWND_TOPMOST;
		}

		SetWindowPos(hwnd, insertAfter, bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);

		// The taskbar's fullscreen detection uses the client area, which leaves out the borderless bars
		ITaskbarList2* taskbar;

		CoInitialize(0); // S_FALSE if COM is already initialised on this thread, which is fine

		if (SUCCEEDED(CoCreateInstance(CLSID_TaskbarList, 0, CLSCTX_INPROC_SERVER, IID_ITaskbarList2, (void**)&taskbar)))
		{
			if (SUCCEEDED(taskbar->HrInit()))
				taskbar->MarkFullscreenWindow(hwnd, mode != ModernSettings::DISPLAY_WINDOWED);

			taskbar->Release();
		}
	}

	// A display mode of the device at a size, 32-bit, the highest refresh rate
	DrawingDevice::DDAppDevice::DisplayMode* FindDisplayMode(DrawingDevice::DDAppDevice* device, int32_t width, int32_t height)
	{
		DrawingDevice::DDAppDevice::DisplayMode* found = 0;

		for (DrawingDevice::DDAppDevice::DisplayMode* mode = device->displayModeListHead; mode; mode = mode->nextDisplayMode)
		{
			if ((int32_t)mode->surfaceDesc.dwWidth != width || (int32_t)mode->surfaceDesc.dwHeight != height
				|| mode->surfaceDesc.ddpfPixelFormat.dwRGBBitCount != 32)
				continue;

			if (! found || mode->surfaceDesc.dwRefreshRate > found->surfaceDesc.dwRefreshRate)
				found = mode;
		}

		return found;
	}

	int32_t GetResolutions(int32_t* widths, int32_t* heights, int32_t max)
	{
		DrawingDevice::DDAppDevice* device;
		int32_t count = 0;

		if (DrawingDevice::GetChosenDevice_T(0, &device) || ! device)
			return 0;

		RECT monitor = GetMonitorRect(g_hwnd, 0);

		for (DrawingDevice::DDAppDevice::DisplayMode* mode = device->displayModeListHead; mode; mode = mode->nextDisplayMode)
		{
			int32_t width = mode->surfaceDesc.dwWidth;
			int32_t height = mode->surfaceDesc.dwHeight;

			if (mode->surfaceDesc.ddpfPixelFormat.dwRGBBitCount != 32 || width < 640 || height < 480 || width > monitor.right - monitor.left
				|| height > monitor.bottom - monitor.top)
				continue;

			// Sorted by width, then height, without repeats (the refresh rates)
			int32_t at = 0;

			while (at < count && (widths[at] < width || (widths[at] == width && heights[at] < height)))
				++at;

			if ((at < count && widths[at] == width && heights[at] == height) || count == max)
				continue;

			memmove(&widths[at + 1], &widths[at], (count - at) * sizeof(int32_t));
			memmove(&heights[at + 1], &heights[at], (count - at) * sizeof(int32_t));
			widths[at] = width;
			heights[at] = height;
			++count;
		}

		return count;
	}

	// Starts the game again with the settings saved, without the display arguments, and exits
	void Relaunch()
	{
		// What the options screens have changed
		SaveManager::SaveToFile(0, "default.cfg");
		Toy2::WriteCfg();

		wchar_t path[MAX_PATH];
		GetModuleFileNameW(0, path, MAX_PATH);

		wchar_t commandLine[2048];
		swprintf(commandLine, 2048, L"\"%ls\"", path);

		int32_t count;
		LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &count);

		for (int32_t i = 1; args && i < count; i++)
		{
			if (! _wcsicmp(args[i], L"--fullscreen") || ! _wcsicmp(args[i], L"--borderless") || ! _wcsicmp(args[i], L"--exclusive")
				|| ! _wcsicmp(args[i], L"--windowed"))
				continue;

			if ((! _wcsicmp(args[i], L"-w") || ! _wcsicmp(args[i], L"-h")) && i + 1 < count)
			{
				++i;
				continue;
			}

			if (wcslen(commandLine) + wcslen(args[i]) + 4 < 2048)
			{
				wcscat(commandLine, L" \"");
				wcscat(commandLine, args[i]);
				wcscat(commandLine, L"\"");
			}
		}

		if (args)
			LocalFree(args);

		Logger::Log("Display::Relaunch : restarting for the new display settings\n");

		// Give the display back first, or an exclusive mode would still be held when the new one starts
		ShowWindow(g_hwnd, SW_HIDE);
		DrawingDevice::Quit();

		wchar_t directory[MAX_PATH];
		GetCurrentDirectoryW(MAX_PATH, directory);

		STARTUPINFOW startup;
		PROCESS_INFORMATION process;
		memset(&startup, 0, sizeof(startup));
		startup.cb = sizeof(startup);

		if (CreateProcessW(path, commandLine, 0, 0, FALSE, 0, 0, directory, &startup, &process))
		{
			CloseHandle(process.hThread);
			CloseHandle(process.hProcess);
		}

		ExitProcess(0);
	}

	void ApplyDisplaySettings(int32_t mode, int32_t width, int32_t height)
	{
		ModernSettings::SetDisplay(mode, width, height);

		// The menu's choice replaces the command line's
		g_commandLineMode = -1;
		g_commandLineWidth = -1;
		g_commandLineHeight = -1;

		int32_t newWidth;
		int32_t newHeight;
		ResolveSize(mode, width, height, GetMonitorRect(g_hwnd, 0), &newWidth, &newHeight);

		if (mode == g_mode && newWidth == g_width && newHeight == g_height)
			return;

		// The game's textures and buffers belong to the DirectDraw device, and it can't build them again: a new size
		// or an exclusive mode change needs a new start. Between borderless and a window, only the window changes.
		if (newWidth != g_width || newHeight != g_height || mode == ModernSettings::DISPLAY_EXCLUSIVE || g_mode == ModernSettings::DISPLAY_EXCLUSIVE)
			Relaunch();

		g_mode = mode;
		g_fullscreen = mode == ModernSettings::DISPLAY_BORDERLESS;

		PlaceWindow(g_hwnd, mode);

		// A window keeps the cursor; borderless hides it, as at startup
		if (g_fullscreen)
		{
			while (ShowCursor(FALSE) >= 0) {}
		}
		else
		{
			while (ShowCursor(TRUE) < 0) {}
		}

		Logger::Log("Display : now %s\n", g_fullscreen ? "borderless" : "windowed");
	}

	int32_t NeedsRelaunch(int32_t mode, int32_t width, int32_t height)
	{
		int32_t newWidth;
		int32_t newHeight;
		ResolveSize(mode, width, height, GetMonitorRect(g_hwnd, 0), &newWidth, &newHeight);

		if (mode == g_mode && newWidth == g_width && newHeight == g_height)
			return 0;

		return newWidth != g_width || newHeight != g_height || mode == ModernSettings::DISPLAY_EXCLUSIVE || g_mode == ModernSettings::DISPLAY_EXCLUSIVE;
	}

	// Some DirectDraw wrappers stretch to the whole client area whatever the Blt destination: the client area is the
	// render aspect, centred, and the bars around it are the (black) window frame
	void FitFullscreenClient(RECT* rect)
	{
		int32_t width = rect->right - rect->left;
		int32_t height = rect->bottom - rect->top;

		if (width <= 0 || height <= 0 || g_width <= 0 || g_height <= 0)
			return;

		int64_t fittedWidth = (int64_t)height * g_width / g_height;
		int64_t fittedHeight = (int64_t)width * g_height / g_width;

		if (fittedWidth > width)
			fittedWidth = width;

		if (fittedWidth < 1)
			fittedWidth = 1;

		if (fittedHeight > height)
			fittedHeight = height;

		if (fittedHeight < 1)
			fittedHeight = 1;

		rect->left += (width - (int32_t)fittedWidth) / 2;
		rect->top += (height - (int32_t)fittedHeight) / 2;
		rect->right = rect->left + (int32_t)fittedWidth;
		rect->bottom = rect->top + (int32_t)fittedHeight;
	}

	int32_t HandleWindowMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT* result)
	{
		if (g_width <= 0 || g_mode == ModernSettings::DISPLAY_EXCLUSIVE)
			return 0; // not set up yet, or the display mode is the game's

		if (g_fullscreen && IsIconic(hwnd))
			return 0;

		if (g_fullscreen && message == WM_NCHITTEST)
		{
			*result = HTCLIENT; // clicks on the bars activate the game
			return 1;
		}

		if (g_fullscreen && message == WM_NCCALCSIZE)
		{
			// Both forms start with the proposed rectangle
			FitFullscreenClient((RECT*)lParam);
			*result = 0;
			return 1;
		}

		if (g_fullscreen && message == WM_NCPAINT)
		{
			WINDOWINFO info;
			info.cbSize = sizeof(info);

			if (GetWindowInfo(hwnd, &info) && ! EqualRect(&info.rcWindow, &info.rcClient))
			{
				OffsetRect(&info.rcClient, -info.rcWindow.left, -info.rcWindow.top);
				OffsetRect(&info.rcWindow, -info.rcWindow.left, -info.rcWindow.top);

				HDC dc = GetWindowDC(hwnd);

				if (dc)
				{
					if (ExcludeClipRect(dc, info.rcClient.left, info.rcClient.top, info.rcClient.right, info.rcClient.bottom) > NULLREGION)
						FillRect(dc, &info.rcWindow, (HBRUSH)GetStockObject(BLACK_BRUSH));

					ReleaseDC(hwnd, dc);
				}
			}

			*result = 0;
			return 1;
		}

		if (! g_fullscreen && message == WM_SIZING)
		{
			// Keep the client area at the render aspect
			RECT* drag = (RECT*)lParam;
			RECT frame = { 0, 0, 0, 0 };
			AdjustWindowRect(&frame, WS_OVERLAPPEDWINDOW, FALSE);

			int32_t frameWidth = frame.right - frame.left;
			int32_t frameHeight = frame.bottom - frame.top;

			if (wParam == WMSZ_TOP || wParam == WMSZ_BOTTOM)
			{
				drag->right = drag->left + (drag->bottom - drag->top - frameHeight) * g_width / g_height + frameWidth;
			}
			else
			{
				int32_t dragHeight = (drag->right - drag->left - frameWidth) * g_height / g_width + frameHeight;

				if (wParam == WMSZ_TOPLEFT || wParam == WMSZ_TOPRIGHT)
					drag->top = drag->bottom - dragHeight;
				else
					drag->bottom = drag->top + dragHeight;
			}

			*result = TRUE;
			return 1;
		}

		if (! g_fullscreen && message == WM_GETMINMAXINFO)
		{
			// The game's own handling caps the window at the mode it picked
			*result = DefWindowProcA(hwnd, message, wParam, lParam);
			return 1;
		}

		if (message == WM_WINDOWPOSCHANGED && DrawingDevice::g_drawingDevice)
		{
			// The Blt destination follows the window as it moves and resizes
			RECT* destination = &DrawingDevice::g_drawingDevice->m_rcScreenRect;
			GetClientRect(hwnd, destination);
			MapWindowPoints(hwnd, 0, (POINT*)destination, 2);
		}

		return 0;
	}

	void ApplyWidescreen(int32_t renderWidth, int32_t renderHeight)
	{
		float aspect = (float)renderWidth / (float)renderHeight;
		g_aspectScale = (4.0f / 3.0f) / aspect;
		g_useGameplayPlanes = ModernSettings::IsOriginalActivationRange() && fabsf(g_aspectScale - 1.0f) > 0.001f;
	}

	HRESULT InitDisplay(HWND hwnd, GUID* guid, void* device, void* mode, uint8_t flags)
	{
		DrawingDevice::DDAppDevice* appDevice = (DrawingDevice::DDAppDevice*)device;

		g_hwnd = hwnd;
		g_mode = GetMode();
		ResolveSize(g_mode, GetWidth(), GetHeight(), GetMonitorRect(hwnd, 0), &g_width, &g_height);

		if (g_mode == ModernSettings::DISPLAY_EXCLUSIVE)
		{
			// The device's mode at the size, or borderless when it has none
			DrawingDevice::DDAppDevice::DisplayMode* displayMode = FindDisplayMode(appDevice, g_width, g_height);

			if (displayMode)
			{
				mode = displayMode;
				flags |= 3; // fullscreen, with a flip chain
			}
			else
			{
				Logger::Log("Display::InitDisplay : no 32-bit %dx%d display mode, borderless instead\n", g_width, g_height);
				g_mode = ModernSettings::DISPLAY_BORDERLESS;
			}
		}

		g_fullscreen = g_mode == ModernSettings::DISPLAY_BORDERLESS;
		PlaceWindow(hwnd, g_mode);

		HRESULT result = DrawingDevice::CD3DFramework::Build(hwnd, guid, appDevice, (DrawingDevice::DDAppDevice::DisplayMode*)mode, flags);

		if (result < 0)
		{
			// The window can cover the error dialog
			ShowWindow(hwnd, SW_HIDE);
			Logger::g_showMsgBoxOnThrow = 0;

			Logger::ThrowErrorFunc throwError = Logger::GetErrorHandler((char*)__FILE__, __LINE__);

			if (result == DDERR_OUTOFVIDEOMEMORY)
				throwError(
					(char*)"DirectDraw ran out of video memory at %dx%d (0x%08X).\r\n\r\nIncrease VRAM on dgVoodoo's DirectX tab (dgVoodooCpl.exe), or lower the resolution.",
					g_width,
					g_height,
					(uint32_t)result);
			else
				throwError((char*)"Display initialization failed at %dx%d (0x%08X).", g_width, g_height, (uint32_t)result);

			return result;
		}

		// Direct3D sets the x87 FPU to single precision when the game creates its device; set it here whatever the
		// DirectDraw implementation does
		_controlfp(_PC_24, _MCW_PC);

		if (ModernSettings::IsUncapTextureSize() && appDevice->isHardwareAccelerated)
		{
			// The software rasterizer needs 256 pixel rows. 32768 squared at 4 bytes would wrap the 32 bit buffer size.
			DWORD limit = appDevice->deviceDesc.dwMaxTextureWidth < appDevice->deviceDesc.dwMaxTextureHeight ? appDevice->deviceDesc.dwMaxTextureWidth
																												 : appDevice->deviceDesc.dwMaxTextureHeight;

			if (limit)
			{
				int32_t side = 16384;

				while ((DWORD)side > limit)
					side /= 2;

				Nu3D::g_maxTextureSize = side;
			}
		}

		ApplyWidescreen(DrawingDevice::g_drawingDevice->m_dwRenderWidth, DrawingDevice::g_drawingDevice->m_dwRenderHeight);

		Logger::Log("Display::InitDisplay : %dx%d %s\n",
			g_width,
			g_height,
			g_mode == ModernSettings::DISPLAY_EXCLUSIVE ? "exclusive fullscreen"
			: g_fullscreen								? "borderless fullscreen"
														: "windowed");

		return result;
	}

	void SetWidgetOrigin(int32_t widget)
	{
		// By HUD widget. The HUD handles widget 7 last, which leaves 0.5 for everything queued outside the widgets.
		static const float ORIGINS[10] = { 0, 1, 0, 1, 1, 1, 0.5f, 0.5f, 1, 1 };

		if (widget >= 0 && widget < 10)
			g_origin = ORIGINS[widget];
	}

	// A sprite queued outside a level that narrows: all but the level select's frame, the movie viewer's sprites and
	// a sprite as wide as the screen
	int32_t IsOutsideLevel(const Nu3D::Sprite* sprite)
	{
		if (g_levelSelect == 2 || sprite->width >= 1.0f)
			return 0;

		// The 2D canvas is 512 wide in a level, 320 on the other screens
		if (Toy2::g_levelFileIndex != 16)
			return Renderer::g_virtualScreenWidth == 320.0f;

		// Level file 16: 512 on the level select and the save pages. The movie viewer (320) has no backdrop behind its
		// sprites and stays as it is. A sprite wholly beside the screen stays there: the level select parks two text
		// lines left of it.
		return Renderer::g_virtualScreenWidth == 512.0f && sprite->position.x < 1.0f && sprite->position.x + sprite->width > 0.0f;
	}

	void AdjustSprite(Nu3D::Sprite* sprite)
	{
		if (g_aspectScale < 1.0f && (g_narrow || Renderer::LensFlare::g_flareActive[0] || IsOutsideLevel(sprite)))
		{
			float fixed = g_origin;

			if (Renderer::LensFlare::g_flareActive[0])
				fixed = 0; // the lens flares are laid out on their own canvas, from the left edge
			else if (g_levelSelect == 1 && sprite->position.x < 0.25f)
				fixed = 0.045f; // the level select's token total and left arrow: the inside of the frame's left bar
			else if (g_levelSelect == 1 && sprite->position.x > 0.75f)
				fixed = 0.958f; // its right arrow: the inside of the right bar

			sprite->position.x = fixed + (sprite->position.x - fixed) * g_aspectScale;
			sprite->width *= g_aspectScale;
		}

		// A sprite's texture rectangle starts on texel edges, so a pixel centred on its left or top edge can sample the
		// texel before it: move those two edges in, towards the opposite one
		const float INSET = 1.0f / 65536.0f;
		float u = sprite->uvBottomRight.x < sprite->uvBottomLeft.x ? -INSET : INSET;
		float v = sprite->uvBottomLeft.y < sprite->uvTopLeft.y ? -INSET : INSET;

		sprite->uvBottomLeft.x += u;
		sprite->uvTopLeft.x += u;
		sprite->uvTopLeft.y += v;
		sprite->uvTopRight.y += v;
	}

	float GetFlareCanvas(float virtualScreenWidth)
	{
		if (g_aspectScale >= 1.0f || ! DrawingDevice::g_drawingDevice)
			return virtualScreenWidth;

		return 512.0f * 0.75f * DrawingDevice::g_drawingDevice->m_dwRenderWidth / DrawingDevice::g_drawingDevice->m_dwRenderHeight;
	}

	int32_t GetRespawnHalfWidth(int32_t screenCenterX)
	{
		if (! g_useGameplayPlanes || ! DrawingDevice::g_drawingDevice)
			return screenCenterX;

		int32_t halfWidth = DrawingDevice::g_drawingDevice->m_dwRenderHeight * 2 / 3;

		return halfWidth > 1 ? halfWidth : 1;
	}
}

#endif
