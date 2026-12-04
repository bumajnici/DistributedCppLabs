#include "common.h"
#include <atomic>
#include <mutex>
#include <thread>

namespace
{
	constexpr wchar_t WindowClass[] = L"Lab6FileMappingServerWindow";
	constexpr UINT DataReceivedMessage = WM_APP + 1;

	HWND g_window = nullptr;
	HANDLE g_mapping = nullptr;
	HANDLE g_event = nullptr;
	HANDLE g_mutex = nullptr;
	std::atomic_bool g_running = false;
	std::mutex g_displayMutex;
	std::wstring g_display = L"Waiting for client data...\r\n";

	void AddDisplayText(const std::wstring& text)
	{
		std::lock_guard<std::mutex> lock(g_displayMutex);
		g_display += text;
		if (g_display.size() > 12000)
		{
			g_display.erase(0, g_display.size() - 12000);
		}
	}

	void ReadMapping()
	{
		void* view = MapViewOfFile(g_mapping, FILE_MAP_READ, 0, 0, sizeof(Lab6::SharedData));
		if (view == nullptr)
		{
			AddDisplayText(L"Could not map the shared view.\r\n");
			return;
		}

		while (g_running)
		{
			DWORD waitResult = WaitForSingleObject(g_event, INFINITE);
			if (!g_running || (waitResult != WAIT_OBJECT_0 && waitResult != WAIT_ABANDONED))
			{
				break;
			}

			if (WaitForSingleObject(g_mutex, INFINITE) == WAIT_OBJECT_0)
			{
				const auto* data = static_cast<const Lab6::SharedData*>(view);
				std::wstring report = L"Client " + std::to_wstring(data->clientId) +
					L" (message " + std::to_wstring(data->sequence) + L"):\r\n" +
					data->text + L"\r\n";
				AddDisplayText(report);
				ReleaseMutex(g_mutex);
			}
			PostMessageW(g_window, DataReceivedMessage, 0, 0);
		}

		UnmapViewOfFile(view);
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
			if (g_event != nullptr) SetEvent(g_event);
			PostQuitMessage(0);
			return 0;
		default:
			return DefWindowProcW(window, message, wParam, lParam);
		}
	}

	void CloseServerObjects()
	{
		if (g_mutex != nullptr) CloseHandle(g_mutex);
		if (g_event != nullptr) CloseHandle(g_event);
		if (g_mapping != nullptr) CloseHandle(g_mapping);
		g_mutex = nullptr;
		g_event = nullptr;
		g_mapping = nullptr;
	}
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
	g_mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
		static_cast<DWORD>(sizeof(Lab6::SharedData)), Lab6::MappingName);
	if (g_mapping == nullptr || GetLastError() == ERROR_ALREADY_EXISTS)
	{
		DWORD error = g_mapping == nullptr ? GetLastError() : ERROR_ALREADY_EXISTS;
		if (g_mapping != nullptr) CloseHandle(g_mapping);
		MessageBoxW(nullptr, (L"Could not create the file mapping. Error " +
			std::to_wstring(error) + L": " + Lab6::FormatWin32Error(error)).c_str(),
			L"Lab6 Server", MB_ICONERROR);
		return 1;
	}

	g_event = CreateEventW(nullptr, FALSE, FALSE, Lab6::EventName);
	g_mutex = CreateMutexW(nullptr, FALSE, Lab6::MutexName);
	if (g_event == nullptr || g_mutex == nullptr)
	{
		DWORD error = GetLastError();
		CloseServerObjects();
		MessageBoxW(nullptr, (L"Could not create synchronization objects. Error " +
			std::to_wstring(error) + L": " + Lab6::FormatWin32Error(error)).c_str(),
			L"Lab6 Server", MB_ICONERROR);
		return 1;
	}

	void* initialView = MapViewOfFile(g_mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Lab6::SharedData));
	if (initialView == nullptr)
	{
		DWORD error = GetLastError();
		CloseServerObjects();
		MessageBoxW(nullptr, L"Could not initialize the shared view.", L"Lab6 Server", MB_ICONERROR);
		return static_cast<int>(error);
	}
	ZeroMemory(initialView, sizeof(Lab6::SharedData));
	UnmapViewOfFile(initialView);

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
		CloseServerObjects();
		MessageBoxW(nullptr, (L"Could not register the server window class. Error " +
			std::to_wstring(error) + L": " + Lab6::FormatWin32Error(error)).c_str(),
			L"Lab6 Server", MB_ICONERROR);
		return 1;
	}

	SetLastError(ERROR_SUCCESS);
	g_window = CreateWindowExW(0, WindowClass, L"Lab6 File Mapping Server", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 760, 520, nullptr, nullptr, instance, nullptr);
	if (g_window == nullptr)
	{
		DWORD error = GetLastError();
		CloseServerObjects();
		MessageBoxW(nullptr, (L"Could not create the server window. Error " +
			std::to_wstring(error) + L": " + Lab6::FormatWin32Error(error)).c_str(),
			L"Lab6 Server", MB_ICONERROR);
		return 1;
	}

	ShowWindow(g_window, showCommand);
	UpdateWindow(g_window);
	AddDisplayText(L"File mapping and event are ready.\r\n");
	g_running = true;
	std::thread reader(ReadMapping);

	MSG message{};
	while (GetMessageW(&message, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}

	g_running = false;
	SetEvent(g_event);
	reader.join();
	CloseServerObjects();
	return static_cast<int>(message.wParam);
}
