#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

namespace Lab7
{
	constexpr wchar_t PipeName[] = L"\\\\.\\pipe\\Lab7Metrics";
	constexpr DWORD MaximumTextLength = 2048;

	struct PipeMessage
	{
		DWORD clientId;
		wchar_t text[MaximumTextLength];
	};

	inline std::wstring FormatWin32Error(DWORD error)
	{
		LPWSTR buffer = nullptr;
		DWORD length = FormatMessageW(
			FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
				FORMAT_MESSAGE_IGNORE_INSERTS,
			nullptr, error, 0, reinterpret_cast<LPWSTR>(&buffer), 0, nullptr);
		if (length == 0)
		{
			return L"Unknown error";
		}

		std::wstring result(buffer, length);
		LocalFree(buffer);
		while (!result.empty() && (result.back() == L'\r' || result.back() == L'\n'))
		{
			result.pop_back();
		}
		return result;
	}

	inline bool SendReport(DWORD clientId, const std::wstring& report, DWORD* errorCode = nullptr)
	{
		if (errorCode != nullptr)
		{
			*errorCode = ERROR_SUCCESS;
		}

		HANDLE pipe = CreateFileW(
			PipeName, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
		if (pipe == INVALID_HANDLE_VALUE)
		{
			if (errorCode != nullptr)
			{
				*errorCode = GetLastError();
			}
			return false;
		}

		PipeMessage message{};
		message.clientId = clientId;
		wcsncpy_s(message.text, report.c_str(), _TRUNCATE);

		DWORD bytesWritten = 0;
		bool success = WriteFile(
			pipe, &message, sizeof(message), &bytesWritten, nullptr) != FALSE &&
			bytesWritten == sizeof(message);
		if (!success && errorCode != nullptr)
		{
			*errorCode = GetLastError();
		}

		CloseHandle(pipe);
		return success;
	}
}
