#include "common.h"
#include <iomanip>
#include <sstream>

namespace
{
	constexpr wchar_t WindowClass[] = L"Lab5Client3Window";
	constexpr int WidthEditId = 1001;
	constexpr int HeightEditId = 1002;
	constexpr int SendButtonId = 1003;

	HWND g_widthEdit = nullptr;
	HWND g_heightEdit = nullptr;
	HWND g_status = nullptr;

	bool ReadPositiveNumber(HWND control, double& value)
	{
		int length = GetWindowTextLengthW(control);
		if (length == 0)
		{
			return false;
		}

		std::wstring text(static_cast<size_t>(length) + 1, L'\0');
		GetWindowTextW(control, text.data(), length + 1);
		text.resize(static_cast<size_t>(length));
		wchar_t* end = nullptr;
		value = wcstod(text.c_str(), &end);
		return end != text.c_str() && *end == L'\0' && value > 0.0;
	}

	void SendCalculation()
	{
		double width = 0.0;
		double height = 0.0;
		if (!ReadPositiveNumber(g_widthEdit, width) || !ReadPositiveNumber(g_heightEdit, height))
		{
			SetWindowTextW(g_status, L"Enter positive numeric dimensions.");
			return;
		}

		std::ostringstream area;
		area << std::fixed << std::setprecision(2) << width * height;
		std::ostringstream widthText;
		widthText << width;
		std::ostringstream heightText;
		heightText << height;

		std::vector<std::pair<std::string, std::string>> values{
			{"WIDTH", widthText.str()},
			{"HEIGHT", heightText.str()},
			{"AREA", area.str()}
		};
		DWORD error = ERROR_SUCCESS;
		if (!Lab5::SendMessageToServer(Lab5::MakeReport(3, values), &error))
		{
			std::wstring message = L"Could not open the mailslot. Start the server first. Error " +
				std::to_wstring(error) + L": " + Lab5::FormatWin32Error(error);
			SetWindowTextW(g_status, message.c_str());
			return;
		}

		SetWindowTextW(g_status, L"Calculation was sent successfully.");
	}

	LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
		case WM_CREATE:
			CreateWindowW(L"STATIC", L"Width:", WS_CHILD | WS_VISIBLE,
				25, 25, 100, 25, window, nullptr, nullptr, nullptr);
			g_widthEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
				WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
				140, 22, 220, 28, window,
				reinterpret_cast<HMENU>(static_cast<INT_PTR>(WidthEditId)), nullptr, nullptr);
			CreateWindowW(L"STATIC", L"Height:", WS_CHILD | WS_VISIBLE,
				25, 70, 100, 25, window, nullptr, nullptr, nullptr);
			g_heightEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
				WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
				140, 67, 220, 28, window,
				reinterpret_cast<HMENU>(static_cast<INT_PTR>(HeightEditId)), nullptr, nullptr);
			CreateWindowW(L"BUTTON", L"Calculate and Send", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
				115, 115, 180, 34, window,
				reinterpret_cast<HMENU>(static_cast<INT_PTR>(SendButtonId)), nullptr, nullptr);
			g_status = CreateWindowW(L"STATIC", L"Enter rectangle dimensions.", WS_CHILD | WS_VISIBLE,
				25, 170, 335, 45, window, nullptr, nullptr, nullptr);
			return 0;

		case WM_COMMAND:
			if (LOWORD(wParam) == SendButtonId && HIWORD(wParam) == BN_CLICKED)
			{
				SendCalculation();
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

	HWND window = CreateWindowW(WindowClass, L"Lab5 Client 3 - Rectangle Area",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 420, 270,
		nullptr, nullptr, instance, nullptr);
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
