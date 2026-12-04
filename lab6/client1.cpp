#include "common.h"
#include <sstream>

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	HDC deviceContext = GetDC(nullptr);
	int screenWidth = deviceContext == nullptr ? 0 : GetDeviceCaps(deviceContext, HORZRES);
	if (deviceContext != nullptr)
	{
		ReleaseDC(nullptr, deviceContext);
	}

	std::wostringstream report;
	report << L"System clean boot: " << GetSystemMetrics(SM_CLEANBOOT) << L"\r\n"
		<< L"Antivirus state (SM_CXMIN): " << GetSystemMetrics(SM_CXMIN) << L"\r\n"
		<< L"Screen width: " << screenWidth;

	DWORD error = ERROR_SUCCESS;
	if (!Lab6::WriteReport(1, report.str(), &error))
	{
		std::wstring message = L"Could not open the Lab6 file mapping. Start the server first.\r\nError " +
			std::to_wstring(error) + L": " + Lab6::FormatWin32Error(error);
		MessageBoxW(nullptr, message.c_str(), L"Lab6 Client 1", MB_ICONERROR);
		return 1;
	}

	MessageBoxW(nullptr, L"Client 1 data was sent successfully.", L"Lab6 Client 1", MB_OK);
	return 0;
}
