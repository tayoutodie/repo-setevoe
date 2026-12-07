#include "TcpSocket.hpp"
#include <iostream>
#include <string>

int main() {
    try {
        net::Runtime runtime;
        TcpServer server;
        server.listen(54009);
        std::cout << "ООП echo-сервер запущен на порту 54009.\n";

        for (;;) {
            TcpClient client = server.accept_client();
            std::string message;
            while (client.receive_line(message)) {
                std::cout << "Получено: " << message << '\n';
                client.send_line("Сервер получил: " + message);
            }
        }
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка сервера: " << ex.what() << '\n';
        return 1;
    }
}
