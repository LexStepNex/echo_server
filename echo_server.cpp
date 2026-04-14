// echo_server.cpp
// TCP Echo Server с getaddrinfo() (современный подход)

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
#include <cstring>
#include <string>
#include <ctime>
#include <iomanip>
#include <sstream>

int main() {
    // === 1. Инициализация (Windows) ===
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed!\n";
        return 1;
    }
#endif

    // === 🔑 2. Настраиваем hints для getaddrinfo() ===
    addrinfo hints = {}, *res;
    hints.ai_family = AF_INET; // IPv4 (или AF_UNSPEC для IPv4+IPv6)
    hints.ai_socktype = SOCK_STREAM; // TCP
    hints.ai_flags = AI_PASSIVE; // ← Серверный режим (0.0.0.0)
    hints.ai_protocol = IPPROTO_TCP; // TCP протокол

    // === 3. Получаем адрес через getaddrinfo() ===
    // NULL = все интерфейсы, "8080" = порт
    if (getaddrinfo(NULL, "8080", &hints, &res) != 0) {
        std::cerr << "getaddrinfo failed!\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    // === 4. Создаём сокет (используем данные из res) ===
    SOCKET serverSocket = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed!\n";
        freeaddrinfo(res); // ← Не забудь освободить!
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    // === 5. Привязываем сокет (используем готовый адрес из res) ===
    if (bind(serverSocket, res->ai_addr, res->ai_addrlen) == SOCKET_ERROR) {
        std::cerr << "Bind failed!\n";
        closesocket(serverSocket);
        freeaddrinfo(res);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    // === 6. Освобождаем память после bind() ===
    freeaddrinfo(res); // ← Больше не нужно, можно освободить

    // === 7. Начинаем слушать ===
    if (listen(serverSocket, 0) == SOCKET_ERROR) {
        std::cerr << "Listen failed!\n";
        closesocket(serverSocket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "=== Server started ===\n";
    std::cout << "Listening on port 8080...\n";
    std::cout << "Press Ctrl+C to stop\n\n";

    // === ЦИКЛ: Обработка клиентов ===
    while (true) {
        sockaddr_storage clientAddr{}; // ← Универсальная структура (IPv4/IPv6)
        socklen_t clientAddrSize = sizeof(clientAddr);

        std::cout << "Waiting for connection...\n";
        SOCKET clientSocket = accept(serverSocket, (sockaddr *) &clientAddr, &clientAddrSize);

        if (clientSocket == INVALID_SOCKET) {
            std::cerr << "Accept failed!\n";
            continue;
        }

        std::cout << "\n=== Client connected ===\n";

        // === Обработка сообщений ===
        while (true) {
            std::string str(1024, '\0');
            int bytesReceived = recv(clientSocket, str.data(), str.size(), 0);

            if (bytesReceived == 0) {
                std::cout << "Client disconnected.\n";
                break;
            }
            if (bytesReceived == SOCKET_ERROR) {
                std::cerr << "Recv failed!\n";
                break;
            }
            str.resize(bytesReceived);

            while (!str.empty() && (str.back() == '\r' || str.back() == '\n')) {
                str.pop_back();
            }
            if (str == "QUIT") {
                str = "Success quit";
                send(clientSocket, str.c_str(), str.length(), 0);
                closesocket(clientSocket);
                break;
            } else if (str == "TIME") {
                str.clear();
                time_t now = time(nullptr);
                tm* timeinfo = localtime(&now);

                std::ostringstream oss;
                oss << std::put_time(timeinfo, "%H:%M:%S");  // Формат: часы:минуты:секунды
                str = oss.str();
            } else if (str.substr(0,5) == "ECHO ") {
                str.erase(0, 5);
                if (str.empty()) {
                    str = "EMPTY DATA";
                }
            } else {
                str = "ERROR: Unknown command";
            }

            std::cout << "Received: " << str << "\n";

            if (!str.empty()) {
                str+='\n';
                send(clientSocket, str.c_str(), str.length(), 0);
                std::cout << "Echoed back " << str.length() << " bytes\n";
            }
        }

        closesocket(clientSocket);
        std::cout << "=== Client session ended ===\n\n";
    }

    closesocket(serverSocket);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
