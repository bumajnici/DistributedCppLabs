#include "common.h"

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	HDC deviceContext = GetDC(nullptr);
	int verticalDpi = deviceContext == nullptr ? 0 : GetDeviceCaps(deviceContext, LOGPIXELSY);
	if (deviceContext != nullptr)
	{
		ReleaseDC(nullptr, deviceContext);
	}

	std::vector<std::pair<std::string, std::string>> values{
		{"SM_CXFRAME", std::to_string(GetSystemMetrics(SM_CXFRAME))},
		{"SM_CXMAXTRACK", std::to_string(GetSystemMetrics(SM_CXMAXTRACK))},
		{"LOGPIXELSY", std::to_string(verticalDpi)}
	};
	std::string report = Lab5::MakeReport(2, values);
	DWORD error = ERROR_SUCCESS;
	if (!Lab5::SendMessageToServer(report, &error))
	{
		std::wstring message = L"Could not open the Lab5 mailslot. Start the server first.\r\nError " +
			std::to_wstring(error) + L": " + Lab5::FormatWin32Error(error);
		MessageBoxW(nullptr,
			message.c_str(),
			L"Lab5 Client 2", MB_ICONERROR);
		return 1;
	}

	MessageBoxW(nullptr, L"Client 2 metrics were sent.", L"Lab5 Client 2", MB_OK);
	return 0;
}
