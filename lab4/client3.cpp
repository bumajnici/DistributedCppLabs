#include "common.h"
#include <vector>

namespace
{
	constexpr wchar_t WindowClass[] = L"Lab4Client3Window";
	constexpr int EditControlId = 1001;
	constexpr int SendButtonId = 1002;
	constexpr int StatusControlId = 1003;

	HWND g_edit = nullptr;
	HWND g_status = nullptr;

	std::string ToUtf8(const std::wstring& text)
	{
		if (text.empty())
		{
			return {};
		}

		int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
			nullptr, 0, nullptr, nullptr);
		if (size <= 0)
		{
			return {};
		}

		std::string result(static_cast<size_t>(size), '\0');
		WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
			result.data(), size, nullptr, nullptr);
		return result;
	}

	void SetStatus(const wchar_t* text)
	{
		SetWindowTextW(g_status, text);
	}

	void SendText()
	{
		int length = GetWindowTextLengthW(g_edit);
		if (length == 0)
		{
			SetStatus(L"Enter text before sending.");
			return;
		}

		std::wstring text(static_cast<size_t>(length) + 1, L'\0');
		GetWindowTextW(g_edit, text.data(), length + 1);
		text.resize(static_cast<size_t>(length));
		std::string utf8Text = ToUtf8(text);
		if (utf8Text.empty())
		{
			SetStatus(L"The entered text could not be encoded.");
			return;
		}

		std::string report = "CLIENT=3\nTEXT=" + utf8Text + "\nEND\n";
		WSADATA data{};
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
		{
			SetStatus(L"Winsock initialization failed.");
			return;
		}

		SOCKET connection = Lab4::ConnectToServer("127.0.0.1");
		if (connection == INVALID_SOCKET)
		{
			SetStatus(L"Could not connect to the server at 127.0.0.1:27015.");
			WSACleanup();
			return;
		}

		bool sent = Lab4::SendAll(connection, report);
		closesocket(connection);
		WSACleanup();

		SetStatus(sent ? L"Text sent successfully." : L"Sending the text failed.");
	}

	LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
		case WM_CREATE:
			CreateWindowW(L"STATIC", L"Text to send:", WS_CHILD | WS_VISIBLE,
				20, 20, 120, 25, window, nullptr, nullptr, nullptr);
			g_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
				WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
				20, 50, 340, 28, window, reinterpret_cast<HMENU>(EditControlId), nullptr, nullptr);
			CreateWindowW(L"BUTTON", L"Send", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
				140, 95, 100, 32, window, reinterpret_cast<HMENU>(SendButtonId), nullptr, nullptr);
			g_status = CreateWindowW(L"STATIC", L"Waiting for input.", WS_CHILD | WS_VISIBLE,
				20, 145, 340, 40, window, reinterpret_cast<HMENU>(StatusControlId), nullptr, nullptr);
			return 0;

		case WM_COMMAND:
			if (LOWORD(wParam) == SendButtonId && HIWORD(wParam) == BN_CLICKED)
			{
				SendText();
				return 0;
			}
			break;

		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		}

		return DefWindowProcW(window, message, wParam, lParam);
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

	HWND window = CreateWindowW(WindowClass, L"Lab4 Client 3", WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 400, 245, nullptr, nullptr, instance, nullptr);
	if (window == nullptr)
	{
		return 1;
	}

	ShowWindow(window, showCommand);
	UpdateWindow(window);

	MSG message{};
	while (GetMessageW(&message, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
	return static_cast<int>(message.wParam);
}
