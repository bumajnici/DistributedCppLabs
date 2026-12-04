#include "common.h"
#include <sstream>

#ifndef SM_CYBUTTON
#define SM_CYBUTTON SM_CYMENU
#endif

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	HDC deviceContext = GetDC(nullptr);
	int screenHeight = deviceContext == nullptr ? 0 : GetDeviceCaps(deviceContext, VERTRES);
	if (deviceContext != nullptr)
	{
		ReleaseDC(nullptr, deviceContext);
	}

	std::wostringstream report;
	report << L"Menu button height: " << GetSystemMetrics(SM_CYBUTTON) << L"\r\n"
		<< L"Start button width (SM_CXMINTRACK): " << GetSystemMetrics(SM_CXMINTRACK) << L"\r\n"
		<< L"Screen height: " << screenHeight;

	DWORD error = ERROR_SUCCESS;
	if (!Lab6::WriteReport(2, report.str(), &error))
	{
		std::wstring message = L"Could not open the Lab6 file mapping. Start the server first.\r\nError " +
			std::to_wstring(error) + L": " + Lab6::FormatWin32Error(error);
		MessageBoxW(nullptr, message.c_str(), L"Lab6 Client 2", MB_ICONERROR);
		return 1;
	}

	MessageBoxW(nullptr, L"Client 2 data was sent successfully.", L"Lab6 Client 2", MB_OK);
	return 0;
}
