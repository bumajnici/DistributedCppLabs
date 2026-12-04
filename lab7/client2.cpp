#include "common.h"
#include <sstream>

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	HDC deviceContext = GetDC(nullptr);
	int horizontalDpi = deviceContext == nullptr ? 0 :
		GetDeviceCaps(deviceContext, LOGPIXELSX);
	if (deviceContext != nullptr)
	{
		ReleaseDC(nullptr, deviceContext);
	}

	std::wostringstream report;
	report << L"Taskbar width (SM_CXFULLSCREEN): "
		<< GetSystemMetrics(SM_CXFULLSCREEN) << L"\r\n"
		<< L"Connected monitors (SM_CMONITORS): "
		<< GetSystemMetrics(SM_CMONITORS) << L"\r\n"
		<< L"Horizontal DPI (GetDeviceCaps LOGPIXELSX): " << horizontalDpi;

	DWORD error = ERROR_SUCCESS;
	if (!Lab7::SendReport(2, report.str(), &error))
	{
		std::wstring message = L"Could not connect to the Lab7 server. Start the server first.\r\nError " +
			std::to_wstring(error) + L": " + Lab7::FormatWin32Error(error);
		MessageBoxW(nullptr, message.c_str(), L"Lab7 Client 2", MB_ICONERROR);
		return 1;
	}

	MessageBoxW(nullptr, L"Client 2 data was sent successfully.",
		L"Lab7 Client 2", MB_OK);
	return 0;
}
