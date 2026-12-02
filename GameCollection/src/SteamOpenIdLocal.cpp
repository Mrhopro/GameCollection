#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
#include "SteamOpenIdLocal.h"

#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "Shell32.lib")

using namespace std;

namespace
{
    const int callbackPort = 43821;

    bool extractCallbackQuery(const string& requestText, string& callbackQuery)
    {
        size_t queryStart = requestText.find("GET /?");
        if (queryStart == string::npos)
        {
            return false;
        }

        size_t queryEnd = requestText.find(' ', queryStart + 6);
        if (queryEnd == string::npos)
        {
            return false;
        }

        callbackQuery = requestText.substr(
            queryStart + 6,
            queryEnd - (queryStart + 6));
        return true;
    }
}

namespace SteamOpenIdLocal
{
    string getCallbackUrl()
    {
        return "http://127.0.0.1:" + to_string(callbackPort) + "/";
    }

    bool openBrowserAndWait(
        const string& loginUrl,
        string& callbackQuery,
        string& message)
    {
        WSADATA winsock;
        if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0)
        {
            message = "Не вдалося запустити мережеву бібліотеку Windows.";
            return false;
        }

        SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (server == INVALID_SOCKET)
        {
            WSACleanup();
            message = "Не вдалося відкрити локальний callback-порт 43821.";
            return false;
        }

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(callbackPort);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (::bind(
                server,
                reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) == SOCKET_ERROR ||
            listen(server, 1) == SOCKET_ERROR)
        {
            closesocket(server);
            WSACleanup();
            message = "Не вдалося відкрити локальний callback-порт 43821.";
            return false;
        }

        if (reinterpret_cast<INT_PTR>(ShellExecuteA(
                nullptr,
                "open",
                loginUrl.c_str(),
                nullptr,
                nullptr,
                SW_SHOWNORMAL)) <= 32)
        {
            closesocket(server);
            WSACleanup();
            message = "Не вдалося відкрити браузер для входу Steam.";
            return false;
        }

        fd_set serverSockets;
        FD_ZERO(&serverSockets);
        FD_SET(server, &serverSockets);

        timeval waitTime{};
        waitTime.tv_sec = 120;

        int socketReady = select(0, &serverSockets, nullptr, nullptr, &waitTime);
        if (socketReady == 0)
        {
            closesocket(server);
            WSACleanup();
            message = "Час очікування входу Steam минув. Спробуйте ще раз.";
            return false;
        }
        if (socketReady == SOCKET_ERROR)
        {
            closesocket(server);
            WSACleanup();
            message = "Помилка під час очікування відповіді Steam.";
            return false;
        }

        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET)
        {
            closesocket(server);
            WSACleanup();
            message = "Steam не повернув відповідь OpenID.";
            return false;
        }

        fd_set clientSockets;
        FD_ZERO(&clientSockets);
        FD_SET(client, &clientSockets);

        timeval receiveTime{};
        receiveTime.tv_sec = 15;

        if (select(0, &clientSockets, nullptr, nullptr, &receiveTime) <= 0)
        {
            closesocket(client);
            closesocket(server);
            WSACleanup();
            message = "Не вдалося дочекатися даних від браузера.";
            return false;
        }

        char buffer[8192];
        int receivedBytes = recv(client, buffer, sizeof(buffer), 0);
        if (receivedBytes <= 0)
        {
            closesocket(client);
            closesocket(server);
            WSACleanup();
            message = "Не вдалося прочитати відповідь браузера.";
            return false;
        }

        string requestText(buffer, receivedBytes);
        if (!extractCallbackQuery(requestText, callbackQuery))
        {
            closesocket(client);
            closesocket(server);
            WSACleanup();
            message = "Браузер повернув некоректну OpenID-відповідь.";
            return false;
        }

        const char reply[] =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/plain; charset=utf-8\r\n"
            "Connection: close\r\n\r\n"
            "Відповідь отримано. Поверніться до програми.";
        send(client, reply, sizeof(reply) - 1, 0);

        closesocket(client);
        closesocket(server);
        WSACleanup();
        return true;
    }
}
