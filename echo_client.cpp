// echo_client.cpp

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netdb.h>      // ← getaddrinfo(), freeaddrinfo()
    #include <netinet/in.h>
    #include <unistd.h>
#endif

#include <iostream>
#include <string>
#include <vector>
#include <thread>

#define SERVER_IP "127.0.0.1"
#define SERVER_PORT "8080"

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed!\n";
        return 1;
    }

    addrinfo hints = {}, *res;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    if (getaddrinfo(SERVER_IP, SERVER_PORT, &hints, &res) != 0) {
        std::cerr << "getaddrinfo failed!\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    SOCKET clientSocket = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed!\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (connect(clientSocket, res->ai_addr, res->ai_addrlen) == SOCKET_ERROR) {
        std::cerr << "Connect failed!\n";
        closesocket(clientSocket);
        freeaddrinfo(res);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    freeaddrinfo(res);

    std::cout << "=== Connected to Server! ===\n";
    std::vector<std::string> messages{"ECHO Hellow, world!", "TIME", "TECH", "ECHO", "ECHO Goodbye", "QUIT"};

    for (auto message : messages) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        message += "\r\n";
        send(clientSocket, message.c_str(), message.size(), 0);
        if (message == "QUIT\r\n") {
            std::cout << "Disconnecting...\n";
            break;  // Выйти из цикла сразу
        }
        std::string answer(1024, '\0');

        int bytesReceived = recv(clientSocket, answer.data(), answer.size(), 0);

        if (bytesReceived == SOCKET_ERROR) {
            std::cerr << "Recv failed!\n";
        } else {
            answer.resize(bytesReceived);
            while (!answer.empty() && (answer.back() == '\r' || answer.back() == '\n')) {
                answer.pop_back();
            }
            std::cout << "Recv = " << answer << std::endl;
        }
    }

    closesocket(clientSocket);
    std::cout << "=== Disconnected from Server! ===\n";

#ifdef _WIN32
    system("pause");
    WSACleanup();
#endif
    return 0;
}
