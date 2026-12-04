#include "common.h"
#include <atomic>
#include <mutex>
#include <thread>

namespace
{
	constexpr wchar_t WindowClass[] = L"Lab7NamedPipeServerWindow";
	constexpr UINT DataReceivedMessage = WM_APP + 1;

	HWND g_window = nullptr;
	std::atomic_bool g_running = false;
	std::mutex g_displayMutex;
	std::wstring g_display = L"Waiting for client messages...\r\n";

	void AddDisplayText(const std::wstring& text)
	{
		std::lock_guard<std::mutex> lock(g_displayMutex);
		g_display += text;
		if (g_display.size() > 12000)
		{
			g_display.erase(0, g_display.size() - 12000);
		}
	}

	void WakePipe()
	{
		HANDLE pipe = CreateFileW(
			Lab7::PipeName, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
		if (pipe != INVALID_HANDLE_VALUE)
		{
			CloseHandle(pipe);
		}
	}

	void ReceiveMessages()
	{
		while (g_running)
		{
			HANDLE pipe = CreateNamedPipeW(
				Lab7::PipeName,
				PIPE_ACCESS_INBOUND,
				PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
				1,
				sizeof(Lab7::PipeMessage),
				sizeof(Lab7::PipeMessage),
				0,
				nullptr);

			if (pipe == INVALID_HANDLE_VALUE)
			{
				AddDisplayText(L"Could not create the named pipe. Error " +
					std::to_wstring(GetLastError()) + L": " +
					Lab7::FormatWin32Error(GetLastError()) + L"\r\n");
				PostMessageW(g_window, DataReceivedMessage, 0, 0);
				return;
			}

			BOOL connected = ConnectNamedPipe(pipe, nullptr) ||
				GetLastError() == ERROR_PIPE_CONNECTED;
			if (!connected)
			{
				CloseHandle(pipe);
				continue;
			}

			Lab7::PipeMessage message{};
			DWORD bytesRead = 0;
			BOOL received = ReadFile(
				pipe, &message, sizeof(message), &bytesRead, nullptr);
			DisconnectNamedPipe(pipe);
			CloseHandle(pipe);

			if (!g_running)
			{
				break;
			}

			if (received && bytesRead == sizeof(message))
			{
				AddDisplayText(
					L"Client " + std::to_wstring(message.clientId) + L":\r\n" +
					std::wstring(message.text) + L"\r\n\r\n");
				PostMessageW(g_window, DataReceivedMessage, 0, 0);
			}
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
			RECT rectangle{};
			GetClientRect(window, &rectangle);
			std::wstring display;
			{
				std::lock_guard<std::mutex> lock(g_displayMutex);
				display = g_display;
			}
			DrawTextW(deviceContext, display.c_str(), -1, &rectangle,
				DT_LEFT | DT_TOP | DT_WORDBREAK);
			EndPaint(window, &paint);
			return 0;
		}
		case DataReceivedMessage:
			InvalidateRect(window, nullptr, TRUE);
			return 0;
		case WM_DESTROY:
			g_running = false;
			WakePipe();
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
	windowClass.style = CS_HREDRAW | CS_VREDRAW;
	windowClass.hInstance = instance;
	windowClass.lpfnWndProc = WindowProcedure;
	windowClass.lpszClassName = WindowClass;
	windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

	if (RegisterClassW(&windowClass) == 0)
	{
		DWORD error = GetLastError();
		MessageBoxW(nullptr, (L"Could not register the server window class. Error " +
			std::to_wstring(error) + L": " + Lab7::FormatWin32Error(error)).c_str(),
			L"Lab7 Server", MB_ICONERROR);
		return 1;
	}

	g_window = CreateWindowExW(0, WindowClass, L"Lab7 Named Pipe Server",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 520,
		nullptr, nullptr, instance, nullptr);
	if (g_window == nullptr)
	{
		DWORD error = GetLastError();
		MessageBoxW(nullptr, (L"Could not create the server window. Error " +
			std::to_wstring(error) + L": " + Lab7::FormatWin32Error(error)).c_str(),
			L"Lab7 Server", MB_ICONERROR);
		return 1;
	}

	ShowWindow(g_window, showCommand);
	UpdateWindow(g_window);
	AddDisplayText(L"Named pipe is ready: \\.\\pipe\\Lab7Metrics\r\n");
	g_running = true;
	std::thread receiver(ReceiveMessages);

	MSG message{};
	while (GetMessageW(&message, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}

	g_running = false;
	WakePipe();
	receiver.join();
	return static_cast<int>(message.wParam);
}
