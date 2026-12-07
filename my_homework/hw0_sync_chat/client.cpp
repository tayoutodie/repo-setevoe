#include "net.hpp"
#include <iostream>
#include <string>

int main() {
    try {
        net::Runtime runtime;
        const auto server = net::connect_to("127.0.0.1", 54001);

        std::string username;
        std::cout << "Ваше имя: ";
        std::getline(std::cin, username);
        if (username.empty()) username = "Аноним";
        if (!net::send_line(server, username)) {
            throw std::runtime_error("Не удалось отправить имя");
        }

        std::cout << "Вводите сообщения. Для выхода напишите /exit.\n";
        std::string message;
        while (std::getline(std::cin, message)) {
            if (message == "/exit") break;
            if (!net::send_line(server, message)) {
                std::cerr << "Соединение с сервером потеряно.\n";
                break;
            }
        }

        net::shutdown_send(server);
        net::close_socket(server);
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка клиента: " << ex.what() << '\n';
        return 1;
    }
}
