#include "Setup/GameDataSetup.h"
#include "Setup/GameDataCopy.h"
#include "Setup/ImGuiSoftware.h"

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imfilebrowser.h"

#include <knownfolders.h>
#include <shlobj.h>
#include <wincodec.h>

#include <math.h>

#include <memory>
#include <string>
#include <thread>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace GameDataSetup
{
	namespace
	{
		const wchar_t* WINDOW_CLASS = L"Toy2GameDataSetup";
		const wchar_t* WALLPAPER_FILE = L"setup_wallpaper.jpg"; // shipped next to toy2.exe
		const int32_t WINDOW_WIDTH = 1080;						 // the wallpaper's shape
		const int32_t WINDOW_HEIGHT = 720;
		const float PANEL_WIDTH = 600;

		// Toy Story 2's colours: Andy's wallpaper blue, the logo's yellow and red, Buzz's green and purple
		const ImVec4 NAVY(0.06f, 0.10f, 0.26f, 1.00f);
		const ImVec4 SKY_BLUE(0.18f, 0.45f, 0.86f, 1.00f);
		const ImVec4 YELLOW(0.99f, 0.80f, 0.11f, 1.00f);
		const ImVec4 RED(0.82f, 0.13f, 0.15f, 1.00f);
		const ImVec4 GREEN(0.42f, 0.76f, 0.28f, 1.00f);
		const ImVec4 PURPLE(0.40f, 0.24f, 0.62f, 1.00f);

		bool g_closeRequested;

		ImFont* g_bodyFont;
		ImFont* g_boldFont;
		ImFont* g_titleFont;

		LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
		{
			if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam))
				return 1;

			switch (message)
			{
				case WM_CLOSE:
					g_closeRequested = true;
					return 0;

				case WM_ERASEBKGND:
					return 1;

				case WM_PAINT:
					// The frame is drawn by the loop
					ValidateRect(window, 0);
					return 0;
			}

			return DefWindowProcW(window, message, wParam, lParam);
		}

		std::wstring GetExeDirectory()
		{
			wchar_t path[MAX_PATH];
			DWORD length = GetModuleFileNameW(0, path, MAX_PATH);
			std::wstring directory(path, length);
			size_t slash = directory.find_last_of(L'\\');

			return slash == std::wstring::npos ? L"." : directory.substr(0, slash);
		}

		std::wstring GetDownloadsDirectory()
		{
			wchar_t* path = 0;
			std::wstring result;

			if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, 0, 0, &path)))
				result = path;

			CoTaskMemFree(path);
			return result;
		}

		// Drives with a Toy Story 2 disc in them (a mounted ISO is one too)
		std::vector<std::wstring> FindDiscs()
		{
			std::vector<std::wstring> discs;
			UINT oldMode = SetErrorMode(SEM_FAILCRITICALERRORS); // no "insert a disk" boxes for empty drives
			DWORD drives = GetLogicalDrives();

			for (int32_t i = 0; i < 26; i++)
			{
				if ((drives & (1 << i)) == 0)
					continue;

				wchar_t root[] = {(wchar_t)(L'A' + i), L':', L'\\', 0};

				if (GetDriveTypeW(root) == DRIVE_CDROM && GameDataCopy::IsDiscFolder(root))
					discs.push_back(root);
			}

			SetErrorMode(oldMode);
			return discs;
		}

		// -------------------------------------------------------------------------------------------------------------
		// The wallpaper, decoded by WIC and scaled to cover the window

		class Wallpaper
		{
		public:
			~Wallpaper()
			{
				if (m_source)
					m_source->Release();

				if (m_factory)
					m_factory->Release();
			}

			void Load(const std::wstring& path)
			{
				if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_factory))))
					return;

				IWICBitmapDecoder* decoder = 0;
				IWICBitmapFrameDecode* frame = 0;
				IWICFormatConverter* converter = 0;

				if (SUCCEEDED(m_factory->CreateDecoderFromFilename(path.c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder))
					&& SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(m_factory->CreateFormatConverter(&converter))
					&& SUCCEEDED(converter->Initialize(frame, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom)))
				{
					m_source = converter;
					converter = 0;
					m_source->GetSize(&m_width, &m_height);
				}

				if (converter)
					converter->Release();

				if (frame)
					frame->Release();

				if (decoder)
					decoder->Release();
			}

			// The wallpaper at this size, 0x00RRGGBB, or null without one
			const uint32_t* Get(int32_t width, int32_t height)
			{
				if (! m_source || width <= 0 || height <= 0)
					return 0;

				if (width == m_scaledWidth && height == m_scaledHeight)
					return m_pixels.data();

				// Cover the window, cropping what's left over equally from both sides
				float scale = (float)width / m_width > (float)height / m_height ? (float)width / m_width : (float)height / m_height;
				UINT coverWidth = (UINT)ceilf(m_width * scale);
				UINT coverHeight = (UINT)ceilf(m_height * scale);

				if (coverWidth < (UINT)width)
					coverWidth = width;

				if (coverHeight < (UINT)height)
					coverHeight = height;

				IWICBitmapScaler* scaler = 0;
				m_pixels.assign((size_t)width * height, 0);

				WICRect crop = {(INT)(coverWidth - width) / 2, (INT)(coverHeight - height) / 2, width, height};

				if (FAILED(m_factory->CreateBitmapScaler(&scaler)) || FAILED(scaler->Initialize(m_source, coverWidth, coverHeight, WICBitmapInterpolationModeFant))
					|| FAILED(scaler->CopyPixels(&crop, width * 4, width * height * 4, (BYTE*)m_pixels.data())))
				{
					if (scaler)
						scaler->Release();

					m_source->Release();
					m_source = 0;
					return 0;
				}

				scaler->Release();

				for (uint32_t& pixel : m_pixels)
					pixel &= 0xFFFFFF;

				m_scaledWidth = width;
				m_scaledHeight = height;

				return m_pixels.data();
			}

		private:
			IWICImagingFactory* m_factory = 0;
			IWICBitmapSource* m_source = 0;
			UINT m_width = 0;
			UINT m_height = 0;
			int32_t m_scaledWidth = 0;
			int32_t m_scaledHeight = 0;
			std::vector<uint32_t> m_pixels;
		};

		// -------------------------------------------------------------------------------------------------------------
		// Look

		ImFont* LoadWindowsFont(const wchar_t* fileName, float size)
		{
			wchar_t fontsDirectory[MAX_PATH];
			GetWindowsDirectoryW(fontsDirectory, MAX_PATH);

			std::wstring path = std::wstring(fontsDirectory) + L"\\Fonts\\" + fileName;

			if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
				return 0;

			return ImGui::GetIO().Fonts->AddFontFromFileTTF(GameDataCopy::ToUtf8(path).c_str(), size);
		}

		void LoadFonts()
		{
			g_bodyFont = LoadWindowsFont(L"segoeui.ttf", 19);

			if (! g_bodyFont)
				g_bodyFont = ImGui::GetIO().Fonts->AddFontDefault();

			g_boldFont = LoadWindowsFont(L"segoeuib.ttf", 19);

			if (! g_boldFont)
				g_boldFont = g_bodyFont;

			g_titleFont = LoadWindowsFont(L"seguibl.ttf", 46);

			if (! g_titleFont)
				g_titleFont = g_boldFont;
		}

		ImVec4 WithAlpha(ImVec4 color, float alpha) { return ImVec4(color.x, color.y, color.z, alpha); }

		ImVec4 Lighter(ImVec4 color, float amount)
		{
			return ImVec4(color.x + (1 - color.x) * amount, color.y + (1 - color.y) * amount, color.z + (1 - color.z) * amount, color.w);
		}

		void ApplyTheme()
		{
			ImGuiStyle& style = ImGui::GetStyle();
			ImGui::StyleColorsDark(&style);

			style.WindowRounding = 12;
			style.ChildRounding = 8;
			style.FrameRounding = 8;
			style.PopupRounding = 8;
			style.GrabRounding = 8;
			style.ScrollbarRounding = 8;
			style.TabRounding = 8;
			style.WindowBorderSize = 3;
			style.FrameBorderSize = 0;
			style.PopupBorderSize = 2;
			style.WindowPadding = ImVec2(22, 18);
			style.FramePadding = ImVec2(12, 6);
			style.ItemSpacing = ImVec2(10, 9);
			style.ScrollbarSize = 16;
			style.WindowTitleAlign = ImVec2(0.5f, 0.5f);

			ImVec4* colors = style.Colors;

			colors[ImGuiCol_Text] = ImVec4(1, 1, 1, 1);
			colors[ImGuiCol_TextDisabled] = ImVec4(0.70f, 0.75f, 0.88f, 1);
			colors[ImGuiCol_WindowBg] = WithAlpha(NAVY, 0.93f);
			colors[ImGuiCol_ChildBg] = WithAlpha(Lighter(NAVY, 0.05f), 0.9f);
			colors[ImGuiCol_PopupBg] = WithAlpha(NAVY, 0.97f);
			colors[ImGuiCol_Border] = WithAlpha(YELLOW, 0.85f);
			colors[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);

			colors[ImGuiCol_FrameBg] = Lighter(NAVY, 0.08f);
			colors[ImGuiCol_FrameBgHovered] = Lighter(NAVY, 0.18f);
			colors[ImGuiCol_FrameBgActive] = Lighter(NAVY, 0.26f);

			colors[ImGuiCol_TitleBg] = RED;
			colors[ImGuiCol_TitleBgActive] = RED;
			colors[ImGuiCol_TitleBgCollapsed] = RED;
			colors[ImGuiCol_MenuBarBg] = Lighter(NAVY, 0.05f);

			colors[ImGuiCol_ScrollbarBg] = WithAlpha(NAVY, 0.5f);
			colors[ImGuiCol_ScrollbarGrab] = SKY_BLUE;
			colors[ImGuiCol_ScrollbarGrabHovered] = Lighter(SKY_BLUE, 0.2f);
			colors[ImGuiCol_ScrollbarGrabActive] = YELLOW;

			colors[ImGuiCol_CheckMark] = YELLOW;
			colors[ImGuiCol_SliderGrab] = YELLOW;
			colors[ImGuiCol_SliderGrabActive] = Lighter(YELLOW, 0.3f);

			colors[ImGuiCol_Button] = SKY_BLUE;
			colors[ImGuiCol_ButtonHovered] = Lighter(SKY_BLUE, 0.18f);
			colors[ImGuiCol_ButtonActive] = PURPLE;

			// The file list's selection: Buzz green
			colors[ImGuiCol_Header] = WithAlpha(GREEN, 0.75f);
			colors[ImGuiCol_HeaderHovered] = WithAlpha(GREEN, 0.45f);
			colors[ImGuiCol_HeaderActive] = GREEN;

			colors[ImGuiCol_Separator] = WithAlpha(YELLOW, 0.5f);
			colors[ImGuiCol_SeparatorHovered] = YELLOW;
			colors[ImGuiCol_SeparatorActive] = YELLOW;
			colors[ImGuiCol_ResizeGrip] = WithAlpha(YELLOW, 0.3f);
			colors[ImGuiCol_ResizeGripHovered] = WithAlpha(YELLOW, 0.6f);
			colors[ImGuiCol_ResizeGripActive] = YELLOW;

			colors[ImGuiCol_PlotHistogram] = YELLOW;
			colors[ImGuiCol_PlotHistogramHovered] = Lighter(YELLOW, 0.3f);
			colors[ImGuiCol_TextSelectedBg] = WithAlpha(SKY_BLUE, 0.6f);
			colors[ImGuiCol_NavCursor] = YELLOW;
			colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.35f);
		}

		// Yellow lettering with a red drop, like the logo
		void TitleText(const char* text)
		{
			ImGui::PushFont(g_titleFont, g_titleFont->LegacySize);

			ImVec2 size = ImGui::CalcTextSize(text);
			float x = (ImGui::GetContentRegionAvail().x - size.x) * 0.5f;
			ImVec2 position = ImGui::GetCursorScreenPos();

			position.x += x;

			ImDrawList* drawList = ImGui::GetWindowDrawList();
			drawList->AddText(ImVec2(position.x + 3, position.y + 3), ImGui::GetColorU32(RED), text);
			drawList->AddText(position, ImGui::GetColorU32(YELLOW), text);

			ImGui::Dummy(ImVec2(size.x, size.y + 3));
			ImGui::PopFont();
		}

		void CentredText(const char* text, ImVec4 color)
		{
			float width = ImGui::CalcTextSize(text).x;
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - width) * 0.5f);
			ImGui::TextColored(color, "%s", text);
		}

		bool BigButton(const char* label, ImVec4 color, float width)
		{
			ImGui::PushStyleColor(ImGuiCol_Button, color);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Lighter(color, 0.18f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, PURPLE);
			ImGui::PushFont(g_boldFont, g_boldFont->LegacySize);

			bool pressed = ImGui::Button(label, ImVec2(width, 40));

			ImGui::PopFont();
			ImGui::PopStyleColor(3);

			return pressed;
		}

		// -------------------------------------------------------------------------------------------------------------
		// The screen

		class SetupScreen
		{
		public:
			explicit SetupScreen(const std::wstring& gameDir)
				: m_gameDir(gameDir),
				  m_browser(ImGuiFileBrowserFlags_CloseOnEsc | ImGuiFileBrowserFlags_ConfirmOnEnter | ImGuiFileBrowserFlags_EditPathString)
			{
				m_browser.SetTitle("Choose Toy Story 2's setup.exe or an ISO image");
				m_browser.SetTypeFilters({".exe", ".iso"});

				std::wstring downloads = GetDownloadsDirectory();

				if (! downloads.empty())
					m_browser.SetDirectory(downloads);

				m_discs = FindDiscs();
			}

			~SetupScreen()
			{
				if (m_worker.joinable())
				{
					m_progress->cancel = 1;
					m_worker.join();
				}
			}

			bool IsCopying() const { return m_progress && ! m_progress->finished; }

			// Set once the data has been copied
			bool IsDone() const { return m_done; }

			void Cancel()
			{
				if (m_progress)
					m_progress->cancel = 1;
			}

			void Draw()
			{
				ImGuiViewport* viewport = ImGui::GetMainViewport();
				ImVec2 centre(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f, viewport->WorkPos.y + viewport->WorkSize.y * 0.5f);

				ImGui::SetNextWindowPos(centre, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
				ImGui::SetNextWindowSize(ImVec2(PANEL_WIDTH, 0));
				ImGui::Begin("##setup", 0,
							 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize);

				TitleText("TOY STORY 2");
				CentredText("Buzz Lightyear to the Rescue!", YELLOW);
				ImGui::Separator();
				ImGui::Spacing();

				if (IsCopying())
					DrawCopying();
				else
					DrawChoose();

				ImGui::End();

				m_browser.Display();

				if (m_browser.HasSelected())
				{
					std::filesystem::path selected = m_browser.GetSelected();
					m_browser.ClearSelected();

					// setup.exe is at the root of the disc; anything else is an image
					std::wstring extension = selected.extension().wstring();

					if (_wcsicmp(extension.c_str(), L".exe") == 0)
						StartCopy(selected.parent_path().wstring());
					else
						StartCopy(selected.wstring());
				}

				CheckFinished();
			}

		private:
			void DrawChoose()
			{
				float width = ImGui::GetContentRegionAvail().x;

				ImGui::PushFont(g_boldFont, g_boldFont->LegacySize);
				ImGui::TextWrapped("The game files aren't installed yet.");
				ImGui::PopFont();

				ImGui::TextWrapped("They come from the Toy Story 2 PC CD. Insert or mount the disc and choose the setup.exe at its root, or "
								   "choose an ISO image of it. About 550 MB is copied next to toy2.exe, once.");
				ImGui::Spacing();

				for (const std::wstring& disc : m_discs)
				{
					std::string label = "Copy from the disc in " + GameDataCopy::ToUtf8(disc.substr(0, 2));

					if (BigButton(label.c_str(), GREEN, width))
						StartCopy(disc);
				}

				if (BigButton("Choose setup.exe or an ISO image...", SKY_BLUE, width))
				{
					ImGuiViewport* viewport = ImGui::GetMainViewport();
					m_browser.SetWindowSize((int)(viewport->WorkSize.x * 0.82f), (int)(viewport->WorkSize.y * 0.80f));
					m_browser.Open();
				}

				if (! m_error.empty())
				{
					ImGui::Spacing();
					ImGui::PushStyleColor(ImGuiCol_Text, Lighter(RED, 0.35f));
					ImGui::TextWrapped("%s", m_error.c_str());
					ImGui::PopStyleColor();
				}

				ImGui::Spacing();
				ImGui::Separator();

				if (ImGui::Button("Look for discs again"))
					m_discs = FindDiscs();

				ImGui::SameLine(width - 90 + ImGui::GetStyle().WindowPadding.x);

				if (ImGui::Button("Quit", ImVec2(90, 0)))
					g_closeRequested = true;
			}

			void DrawCopying()
			{
				uint64_t done = m_progress->bytesDone;
				uint64_t total = m_progress->bytesTotal;
				float fraction = total ? (float)((double)done / total) : 0;

				ImGui::PushFont(g_boldFont, g_boldFont->LegacySize);
				ImGui::Text("Copying the game files...");
				ImGui::PopFont();

				ImGui::TextDisabled("From %s", m_sourceText.c_str());
				ImGui::Spacing();

				char overlay[64];

				if (total)
					snprintf(overlay, sizeof(overlay), "%.0f of %.0f MB", done / 1048576.0, total / 1048576.0);
				else
					snprintf(overlay, sizeof(overlay), "Reading the disc...");

				ImGui::PushStyleColor(ImGuiCol_Text, NAVY);
				ImGui::ProgressBar(fraction, ImVec2(-1, 30), overlay);
				ImGui::PopStyleColor();

				ImGui::TextDisabled("%s", m_progress->GetCurrentFile().c_str());
				ImGui::Spacing();

				if (BigButton("Cancel", RED, ImGui::GetContentRegionAvail().x))
					m_progress->cancel = 1;
			}

			void StartCopy(const std::wstring& source)
			{
				if (IsCopying())
					return;

				if (m_worker.joinable())
					m_worker.join();

				m_error.clear();
				m_sourceText = GameDataCopy::ToUtf8(source);
				m_progress.reset(new GameDataCopy::Progress());

				GameDataCopy::Progress* progress = m_progress.get();
				std::wstring gameDir = m_gameDir;

				m_worker = std::thread([source, gameDir, progress]() { GameDataCopy::Copy(source, gameDir, progress); });
			}

			void CheckFinished()
			{
				if (! m_progress || ! m_progress->finished || ! m_worker.joinable())
					return;

				m_worker.join();
				m_error = m_progress->GetError();

				if (m_error.empty() && GameDataCopy::HasGameData(m_gameDir))
					m_done = true;
				else if (m_error.empty())
					m_error = "The copy finished, but the game files still aren't all there.";
			}

			std::wstring m_gameDir;
			ImGui::FileBrowser m_browser;
			std::vector<std::wstring> m_discs;
			std::unique_ptr<GameDataCopy::Progress> m_progress;
			std::thread m_worker;
			std::string m_sourceText;
			std::string m_error;
			bool m_done = false;
		};

		HWND CreateSetupWindow(HINSTANCE instance)
		{
			WNDCLASSEXW windowClass = {};
			windowClass.cbSize = sizeof(windowClass);
			windowClass.style = CS_HREDRAW | CS_VREDRAW;
			windowClass.lpfnWndProc = WindowProc;
			windowClass.hInstance = instance;
			windowClass.hCursor = LoadCursorW(0, MAKEINTRESOURCEW(32512)); // IDC_ARROW
			windowClass.hIcon = LoadIconW(instance, L"APPICON");
			windowClass.lpszClassName = WINDOW_CLASS;
			RegisterClassExW(&windowClass);

			DWORD style = WS_OVERLAPPEDWINDOW;
			RECT rect = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
			AdjustWindowRect(&rect, style, FALSE);

			int32_t width = rect.right - rect.left;
			int32_t height = rect.bottom - rect.top;
			int32_t x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
			int32_t y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;

			return CreateWindowExW(0, WINDOW_CLASS, L"Toy Story 2 - Game Files", style, x, y, width, height, 0, 0, instance, 0);
		}

		void Present(HWND window, const ImGuiSoftware::Target& target)
		{
			BITMAPINFO info = {};
			info.bmiHeader.biSize = sizeof(info.bmiHeader);
			info.bmiHeader.biWidth = target.width;
			info.bmiHeader.biHeight = -target.height; // top row first
			info.bmiHeader.biPlanes = 1;
			info.bmiHeader.biBitCount = 32;
			info.bmiHeader.biCompression = BI_RGB;

			HDC dc = GetDC(window);
			SetDIBitsToDevice(dc, 0, 0, target.width, target.height, 0, 0, 0, target.height, target.pixels, &info, DIB_RGB_COLORS);
			ReleaseDC(window, dc);
		}
	}

	bool Run(HINSTANCE instance)
	{
		std::wstring gameDir = GetExeDirectory();

		if (GameDataCopy::HasGameData(gameDir))
			return true;

		HRESULT comResult = CoInitializeEx(0, COINIT_APARTMENTTHREADED);
		HWND window = CreateSetupWindow(instance);

		if (! window)
		{
			MessageBoxW(0, L"The Toy Story 2 game files aren't installed, and the setup window couldn't be opened.", L"Toy Story 2", MB_ICONERROR);

			if (SUCCEEDED(comResult))
				CoUninitialize();

			return false;
		}

		bool done = false;

		{
			Wallpaper wallpaper;
			wallpaper.Load(gameDir + L"\\" + WALLPAPER_FILE);

			IMGUI_CHECKVERSION();
			ImGui::CreateContext();

			ImGuiIO& io = ImGui::GetIO();
			io.IniFilename = 0; // nothing to remember between runs
			io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

			ImGui_ImplWin32_Init(window);
			ImGuiSoftware::Init();
			LoadFonts();
			ApplyTheme();

			ShowWindow(window, SW_SHOWNORMAL);
			SetForegroundWindow(window);

			std::vector<uint32_t> framebuffer;

			{
				SetupScreen screen(gameDir);
				g_closeRequested = false;

				while (! screen.IsDone())
				{
					MSG message;

					while (PeekMessageW(&message, 0, 0, 0, PM_REMOVE))
					{
						TranslateMessage(&message);
						DispatchMessageW(&message);
					}

					if (g_closeRequested)
					{
						screen.Cancel();
						break;
					}

					RECT client;
					GetClientRect(window, &client);

					ImGuiSoftware::Target target;
					target.width = client.right - client.left;
					target.height = client.bottom - client.top;

					// Minimised
					if (target.width <= 0 || target.height <= 0)
					{
						MsgWaitForMultipleObjects(0, 0, FALSE, 50, QS_ALLINPUT);
						continue;
					}

					framebuffer.resize((size_t)target.width * target.height);
					target.pixels = framebuffer.data();

					ImGui_ImplWin32_NewFrame();
					ImGui::NewFrame();
					screen.Draw();
					ImGui::Render();

					ImGuiSoftware::Render(ImGui::GetDrawData(), target, wallpaper.Get(target.width, target.height), 0x101A40);
					Present(window, target);

					// About 60 frames a second, sooner on input
					MsgWaitForMultipleObjects(0, 0, FALSE, 16, QS_ALLINPUT);
				}

				done = screen.IsDone();
			}

			ImGui_ImplWin32_Shutdown();
			ImGui::DestroyContext();
		}

		DestroyWindow(window);
		UnregisterClassW(WINDOW_CLASS, instance);

		if (SUCCEEDED(comResult))
			CoUninitialize();

		return done;
	}
}
