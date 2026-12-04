#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

namespace Lab6
{
	constexpr wchar_t MappingName[] = L"Local\\Lab6FileMapping";
	constexpr wchar_t EventName[] = L"Local\\Lab6DataReady";
	constexpr wchar_t MutexName[] = L"Local\\Lab6DataMutex";
	constexpr DWORD SharedTextCapacity = 2048;

	struct SharedData
	{
		LONG clientId;
		DWORD sequence;
		wchar_t text[SharedTextCapacity];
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

	inline bool WriteReport(int clientId, const std::wstring& report, DWORD* errorCode = nullptr)
	{
		if (errorCode != nullptr)
		{
			*errorCode = ERROR_SUCCESS;
		}

		HANDLE mapping = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, MappingName);
		HANDLE event = OpenEventW(EVENT_MODIFY_STATE, FALSE, EventName);
		HANDLE mutex = OpenMutexW(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, MutexName);
		if (mapping == nullptr || event == nullptr || mutex == nullptr)
		{
			DWORD error = GetLastError();
			if (errorCode != nullptr)
			{
				*errorCode = error;
			}
			if (mapping != nullptr) CloseHandle(mapping);
			if (event != nullptr) CloseHandle(event);
			if (mutex != nullptr) CloseHandle(mutex);
			return false;
		}

		void* view = MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedData));
		if (view == nullptr)
		{
			if (errorCode != nullptr) *errorCode = GetLastError();
			CloseHandle(mutex);
			CloseHandle(event);
			CloseHandle(mapping);
			return false;
		}

		DWORD waitResult = WaitForSingleObject(mutex, INFINITE);
		bool success = waitResult == WAIT_OBJECT_0 || waitResult == WAIT_ABANDONED;
		if (success)
		{
			SharedData* data = static_cast<SharedData*>(view);
			data->clientId = clientId;
			data->sequence++;
			wcsncpy_s(data->text, report.c_str(), _TRUNCATE);
			if (!SetEvent(event))
			{
				success = false;
				if (errorCode != nullptr) *errorCode = GetLastError();
			}
			ReleaseMutex(mutex);
		}
		else if (errorCode != nullptr)
		{
			*errorCode = GetLastError();
		}

		UnmapViewOfFile(view);
		CloseHandle(mutex);
		CloseHandle(event);
		CloseHandle(mapping);
		return success;
	}
}
