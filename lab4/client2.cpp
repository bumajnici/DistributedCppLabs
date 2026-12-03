#include "common.h"

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	WSADATA data{};
	if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
	{
		MessageBoxW(nullptr, L"Winsock initialization failed.", L"Client 2", MB_ICONERROR);
		return 1;
	}

	HDC deviceContext = GetDC(nullptr);
	int horizontalDpi = deviceContext == nullptr ? 0 : GetDeviceCaps(deviceContext, LOGPIXELSX);
	if (deviceContext != nullptr)
	{
		ReleaseDC(nullptr, deviceContext);
	}

	std::vector<std::pair<std::string, int>> metrics{
		{"SM_CXSCREEN (desktop width)", GetSystemMetrics(SM_CXSCREEN)},
		{"SM_CXICON", GetSystemMetrics(SM_CXICON)},
		{"LOGPIXELSX", horizontalDpi}
	};
	std::string report = Lab4::MakeReport(2, metrics);

	SOCKET connection = Lab4::ConnectToServer("127.0.0.1");
	if (connection == INVALID_SOCKET)
	{
		MessageBoxW(nullptr, L"Could not connect to the server at 127.0.0.1:27015.",
			L"Client 2", MB_ICONERROR);
		WSACleanup();
		return 1;
	}

	bool sent = Lab4::SendAll(connection, report);
	closesocket(connection);
	WSACleanup();

	if (!sent)
	{
		MessageBoxW(nullptr, L"Sending the system metrics failed.", L"Client 2", MB_ICONERROR);
		return 1;
	}

	return 0;
}
