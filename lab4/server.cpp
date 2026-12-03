#include "common.h"
#include <atomic>
#include <mutex>

namespace
{
	constexpr wchar_t WindowClass[] = L"Lab4ServerWindow";
	HWND g_window = nullptr;
	std::mutex g_mutex;
	std::wstring g_report = L"Waiting for Client 1, Client 2 and Client 3...";

	void SetReport(const std::string& report)
	{
		int convertedLength = MultiByteToWideChar(CP_UTF8, 0, report.data(),
			static_cast<int>(report.size()), nullptr, 0);
		std::wstring converted;
		if (convertedLength > 0)
		{
			converted.resize(static_cast<size_t>(convertedLength));
			MultiByteToWideChar(CP_UTF8, 0, report.data(), static_cast<int>(report.size()),
				converted.data(), convertedLength);
		}
		else
		{
			converted.assign(report.begin(), report.end());
		}
		std::lock_guard<std::mutex> lock(g_mutex);
		if (g_report == L"Waiting for Client 1, Client 2 and Client 3...")
		{
			g_report.clear();
		}
		g_report += converted;
		g_report += L"\r\n";
		if (g_window != nullptr)
		{
			InvalidateRect(g_window, nullptr, TRUE);
		}
	}

	void NetworkThread()
	{
		WSADATA data{};
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
		{
			SetReport("Winsock initialization failed.\n");
			return;
		}

		SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (listener == INVALID_SOCKET)
		{
			SetReport("Unable to create the listening socket.\n");
			WSACleanup();
			return;
		}

		sockaddr_in address{};
		address.sin_family = AF_INET;
		address.sin_addr.s_addr = htonl(INADDR_ANY);
		address.sin_port = htons(Lab4::Port);
		if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR ||
			listen(listener, 2) == SOCKET_ERROR)
		{
			SetReport("Unable to bind or listen on TCP port 27015.\n");
			closesocket(listener);
			WSACleanup();
			return;
		}

		SetReport("Server listening on TCP port 27015.\n");
		while (true)
		{
			SOCKET client = accept(listener, nullptr, nullptr);
			if (client == INVALID_SOCKET)
			{
				SetReport("Accept failed.\n");
				break;
			}

			std::string report;
			if (Lab4::ReceiveReport(client, report))
			{
				SetReport(report);
			}
			else
			{
				SetReport("Received an invalid or incomplete client report.\n");
			}
			closesocket(client);
		}

		closesocket(listener);
		WSACleanup();
	}

	LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
		case WM_PAINT:
		{
			PAINTSTRUCT paint{};
			HDC deviceContext = BeginPaint(window, &paint);
			RECT clientRectangle{};
			GetClientRect(window, &clientRectangle);
			std::wstring report;
			{
				std::lock_guard<std::mutex> lock(g_mutex);
				report = g_report;
			}
			DrawTextW(deviceContext, report.c_str(), -1, &clientRectangle,
				DT_LEFT | DT_TOP | DT_WORDBREAK);
			EndPaint(window, &paint);
			return 0;
		}
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		default:
			return DefWindowProcW(window, message, wParam, lParam);
		}
	}
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
	WNDCLASSW windowClass{};
	windowClass.hInstance = instance;
	windowClass.lpfnWndProc = WindowProcedure;
	windowClass.lpszClassName = WindowClass;
	windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
	RegisterClassW(&windowClass);

	g_window = CreateWindowW(WindowClass, L"Lab4 TCP Server", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 640, 480, nullptr, nullptr, instance, nullptr);
	if (g_window == nullptr)
	{
		return 1;
	}

	ShowWindow(g_window, showCommand);
	UpdateWindow(g_window);
	std::thread(NetworkThread).detach();

	MSG message{};
	while (GetMessageW(&message, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
	return static_cast<int>(message.wParam);
}
