#include "TcpSocket.hpp"
#include <iostream>
#include <string>

int main() {
    try {
        net::Runtime runtime;
        TcpClient client;
        client.connect("127.0.0.1", 54009);

        std::cout << "Введите текст; /exit — выход.\n";
        std::string message;
        while (std::getline(std::cin, message)) {
            if (message == "/exit") break;
            client.send_line(message);

            std::string answer;
            if (!client.receive_line(answer)) break;
            std::cout << answer << '\n';
        }
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка клиента: " << ex.what() << '\n';
        return 1;
    }
}
