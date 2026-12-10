// Not in the original game.
// The Windows SDK only ships dinput8.lib, which has no DirectInputCreateA export.
// dinput.dll still exists on Windows 11, so bind to it at runtime instead.
#include <windows.h>
#include <dinput.h>

typedef HRESULT(WINAPI* DirectInputCreateAProc)(HINSTANCE, DWORD, LPDIRECTINPUTA*, LPUNKNOWN);

extern "C" HRESULT WINAPI DirectInputCreateA(HINSTANCE hinst, DWORD dwVersion, LPDIRECTINPUTA* ppDI, LPUNKNOWN punkOuter)
{
	static DirectInputCreateAProc createProc = 0;

	if (! createProc)
	{
		HMODULE dinput = LoadLibraryA("dinput.dll");

		if (dinput)
			createProc = (DirectInputCreateAProc)GetProcAddress(dinput, "DirectInputCreateA");
	}

	if (! createProc)
		return DIERR_NOTINITIALIZED;

	return createProc(hinst, dwVersion, ppDI, punkOuter);
}
