#pragma once

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <string>
#include <sstream>
#include <vector>
#include <thread>

#pragma comment(lib, "Ws2_32.lib")

namespace Lab4
{
	constexpr unsigned short Port = 27015;
	constexpr int MaxMessageSize = 4096;

	inline bool SendAll(SOCKET socket, const std::string& message)
	{
		size_t sent = 0;
		while (sent < message.size())
		{
			int result = send(socket, message.data() + sent,
				static_cast<int>(message.size() - sent), 0);
			if (result == SOCKET_ERROR || result == 0)
			{
				return false;
			}
			sent += static_cast<size_t>(result);
		}
		return true;
	}

	inline bool ReceiveLine(SOCKET socket, std::string& message)
	{
		message.clear();
		char buffer[256];
		while (message.size() < MaxMessageSize)
		{
			int result = recv(socket, buffer, sizeof(buffer), 0);
			if (result == SOCKET_ERROR || result == 0)
			{
				return false;
			}
			message.append(buffer, result);
			if (message.find('\n') != std::string::npos)
			{
				message.resize(message.find('\n') + 1);
				return true;
			}
		}
		return false;
	}

	inline bool ReceiveReport(SOCKET socket, std::string& message)
	{
		message.clear();
		char buffer[256];
		while (message.size() < MaxMessageSize)
		{
			int result = recv(socket, buffer, sizeof(buffer), 0);
			if (result == SOCKET_ERROR || result == 0)
			{
				return false;
			}

			message.append(buffer, result);
			size_t reportEnd = message.find("END\n");
			if (reportEnd != std::string::npos)
			{
				message.resize(reportEnd + 4);
				return true;
			}
		}
		return false;
	}

	inline std::string MakeReport(int clientId, const std::vector<std::pair<std::string, int>>& metrics)
	{
		std::ostringstream report;
		report << "CLIENT=" << clientId << "\n";
		for (const auto& metric : metrics)
		{
			report << metric.first << "=" << metric.second << "\n";
		}
		report << "END\n";
		return report.str();
	}

	inline SOCKET ConnectToServer(const char* address)
	{
		SOCKET socketHandle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (socketHandle == INVALID_SOCKET)
		{
			return INVALID_SOCKET;
		}

		sockaddr_in serverAddress{};
		serverAddress.sin_family = AF_INET;
		serverAddress.sin_port = htons(Port);
		if (InetPtonA(AF_INET, address, &serverAddress.sin_addr) != 1 ||
			connect(socketHandle, reinterpret_cast<sockaddr*>(&serverAddress), sizeof(serverAddress)) == SOCKET_ERROR)
		{
			closesocket(socketHandle);
			return INVALID_SOCKET;
		}
		return socketHandle;
	}

	inline std::wstring ErrorText(const wchar_t* operation, int error)
	{
		std::wostringstream text;
		text << operation << L" failed. Winsock error: " << error;
		return text.str();
	}
}
