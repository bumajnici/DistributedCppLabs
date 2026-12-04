#include "common.h"
#include <sstream>

#ifndef SM_KEYBOARDPRESENT
#define SM_KEYBOARDPRESENT 42
#endif

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	HDC deviceContext = GetDC(nullptr);
	int screenHeight = deviceContext == nullptr ? 0 :
		GetDeviceCaps(deviceContext, VERTRES);
	if (deviceContext != nullptr)
	{
		ReleaseDC(nullptr, deviceContext);
	}

	std::wostringstream report;
	report << L"Window title bar height (SM_CYCAPTION): "
		<< GetSystemMetrics(SM_CYCAPTION) << L"\r\n"
		<< L"Keyboard present (SM_KEYBOARDPRESENT): "
		<< GetSystemMetrics(SM_KEYBOARDPRESENT) << L"\r\n"
		<< L"Screen height (GetDeviceCaps VERTRES): " << screenHeight;

	DWORD error = ERROR_SUCCESS;
	if (!Lab7::SendReport(1, report.str(), &error))
	{
		std::wstring message = L"Could not connect to the Lab7 server. Start the server first.\r\nError " +
			std::to_wstring(error) + L": " + Lab7::FormatWin32Error(error);
		MessageBoxW(nullptr, message.c_str(), L"Lab7 Client 1", MB_ICONERROR);
		return 1;
	}

	MessageBoxW(nullptr, L"Client 1 data was sent successfully.",
		L"Lab7 Client 1", MB_OK);
	return 0;
}
