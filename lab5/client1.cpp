#include "common.h"

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	HDC deviceContext = GetDC(nullptr);
	int horizontalDpi = deviceContext == nullptr ? 0 : GetDeviceCaps(deviceContext, LOGPIXELSX);
	if (deviceContext != nullptr)
	{
		ReleaseDC(nullptr, deviceContext);
	}

	std::vector<std::pair<std::string, std::string>> values{
		{"SM_DIGITIZER", std::to_string(GetSystemMetrics(SM_DIGITIZER))},
		{"SM_MOUSEWHEELPRESENT", std::to_string(GetSystemMetrics(SM_MOUSEWHEELPRESENT))},
		{"LOGPIXELSX", std::to_string(horizontalDpi)}
	};
	std::string report = Lab5::MakeReport(1, values);
	DWORD error = ERROR_SUCCESS;
	if (!Lab5::SendMessageToServer(report, &error))
	{
		std::wstring message = L"Could not open the Lab5 mailslot. Start the server first.\r\nError " +
			std::to_wstring(error) + L": " + Lab5::FormatWin32Error(error);
		MessageBoxW(nullptr,
			message.c_str(),
			L"Lab5 Client 1", MB_ICONERROR);
		return 1;
	}

	MessageBoxW(nullptr, L"Client 1 metrics were sent.", L"Lab5 Client 1", MB_OK);
	return 0;
}
