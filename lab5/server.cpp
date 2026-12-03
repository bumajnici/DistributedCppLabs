#include "common.h"
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

namespace
{
	constexpr wchar_t WindowClass[] = L"Lab5MailslotServerWindow";
	HWND g_window = nullptr;
	HANDLE g_mailslot = INVALID_HANDLE_VALUE;
	std::atomic_bool g_running = false;
	std::mutex g_mutex;
	std::wstring g_report = L"Waiting for mailslot messages...\r\n";

	void AppendReport(const std::wstring& report)
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		g_report += report;
		if (g_report.empty() || g_report.back() != L'\n')
		{
			g_report += L"\r\n";
		}
		if (g_window != nullptr)
		{
			InvalidateRect(g_window, nullptr, TRUE);
		}
	}

	void ReadMailslot()
	{
		while (g_running)
		{
			DWORD messageSize = 0;
			DWORD messageCount = 0;
			if (!GetMailslotInfo(g_mailslot, nullptr, &messageSize, &messageCount, nullptr))
			{
				break;
			}

			while (g_running && messageCount != MAILSLOT_NO_MESSAGE)
			{
				std::string message(Lab5::MaximumMessageSize, '\0');
				DWORD bytesRead = 0;
				if (!ReadFile(g_mailslot, message.data(),
					static_cast<DWORD>(message.size()), &bytesRead, nullptr))
				{
					break;
				}

				message.resize(bytesRead);
				AppendReport(Lab5::FromUtf8(message));
				if (!GetMailslotInfo(g_mailslot, nullptr, &messageSize, &messageCount, nullptr))
				{
					break;
				}
			}

			std::this_thread::sleep_for(
				std::chrono::milliseconds(Lab5::PollIntervalMilliseconds));
		}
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
			g_running = false;
			PostQuitMessage(0);
			return 0;
		default:
			return DefWindowProcW(window, message, wParam, lParam);
		}
	}
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
	g_mailslot = CreateMailslotW(Lab5::MailslotName, 0, 0, nullptr);
	if (g_mailslot == INVALID_HANDLE_VALUE)
	{
		DWORD error = GetLastError();
		std::wstring message;
		if (error == ERROR_ALREADY_EXISTS)
		{
			message = L"Another Lab5 Server instance is already running.\r\n"
				L"Close the existing server and start only one server instance.";
		}
		else
		{
			message = L"Could not create the mailslot.\r\nError " +
				std::to_wstring(error) + L": " + Lab5::FormatWin32Error(error);
		}
		MessageBoxW(nullptr, message.c_str(), L"Lab5 Server", MB_ICONERROR);
		return 1;
	}

	WNDCLASSW windowClass{};
	windowClass.hInstance = instance;
	windowClass.lpfnWndProc = WindowProcedure;
	windowClass.lpszClassName = WindowClass;
	windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
	RegisterClassW(&windowClass);

	g_window = CreateWindowW(WindowClass, L"Lab5 Mailslot Server", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 760, 520, nullptr, nullptr, instance, nullptr);
	if (g_window == nullptr)
	{
		CloseHandle(g_mailslot);
		return 1;
	}

	ShowWindow(g_window, showCommand);
	UpdateWindow(g_window);
	AppendReport(L"Mailslot created: \\\\.\\mailslot\\Lab5Metrics\r\n");

	g_running = true;
	std::thread reader(ReadMailslot);

	MSG message{};
	while (GetMessageW(&message, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}

	g_running = false;
	reader.join();
	CloseHandle(g_mailslot);
	g_mailslot = INVALID_HANDLE_VALUE;
	return static_cast<int>(message.wParam);
}
