#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sstream>
#include <string>
#include <vector>

namespace Lab5
{
	constexpr wchar_t MailslotName[] = L"\\\\.\\mailslot\\Lab5Metrics";
	constexpr DWORD PollIntervalMilliseconds = 250;
	constexpr DWORD MaximumMessageSize = 4096;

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

	inline bool SendMessageToServer(const std::string& message, DWORD* errorCode = nullptr)
	{
		if (errorCode != nullptr)
		{
			*errorCode = ERROR_SUCCESS;
		}

		HANDLE mailslotHandle = CreateFileW(
			MailslotName,
			GENERIC_WRITE,
			FILE_SHARE_READ,
			nullptr,
			OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL,
			nullptr);
		if (mailslotHandle == INVALID_HANDLE_VALUE)
		{
			if (errorCode != nullptr)
			{
				*errorCode = GetLastError();
			}
			return false;
		}

		DWORD written = 0;
		bool success = WriteFile(
			mailslotHandle,
			message.data(),
			static_cast<DWORD>(message.size()),
			&written,
			nullptr) != FALSE && written == message.size();
		if (!success && errorCode != nullptr)
		{
			*errorCode = written == message.size() ? GetLastError() : ERROR_WRITE_FAULT;
		}
		CloseHandle(mailslotHandle);
		return success;
	}

	inline std::string MakeReport(int clientId,
		const std::vector<std::pair<std::string, std::string>>& values)
	{
		std::ostringstream report;
		report << "CLIENT=" << clientId << "\n";
		for (const auto& value : values)
		{
			report << value.first << "=" << value.second << "\n";
		}
		report << "END\n";
		return report.str();
	}

	inline std::string ToUtf8(const std::wstring& text)
	{
		if (text.empty())
		{
			return {};
		}

		int size = WideCharToMultiByte(CP_UTF8, 0, text.data(),
			static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
		if (size <= 0)
		{
			return {};
		}

		std::string result(static_cast<size_t>(size), '\0');
		WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
			result.data(), size, nullptr, nullptr);
		return result;
	}

	inline std::wstring FromUtf8(const std::string& text)
	{
		if (text.empty())
		{
			return {};
		}

		int size = MultiByteToWideChar(CP_UTF8, 0, text.data(),
			static_cast<int>(text.size()), nullptr, 0);
		if (size <= 0)
		{
			return std::wstring(text.begin(), text.end());
		}

		std::wstring result(static_cast<size_t>(size), L'\0');
		MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
			result.data(), size);
		return result;
	}
}
