#include "net.hpp"
#include <iostream>
#include <string>
#include <thread>

int main() {
    try {
        net::Runtime runtime;
        const auto server = net::connect_to("127.0.0.1", 54006);

        std::string name;
        std::cout << "Имя пользователя: ";
        std::getline(std::cin, name);
        if (name.empty()) name = "Аноним";
        if (!net::send_line(server, name)) {
            throw std::runtime_error("Не удалось отправить имя");
        }

        std::thread receiver([&]() {
            std::string message;
            while (net::receive_line(server, message)) {
                std::cout << "\n" << message << "\n> " << std::flush;
            }
            std::cout << "\nСоединение с сервером закрыто.\n";
        });

        std::cout << "Пишите сообщения; /exit — выход.\n> ";
        std::string message;
        while (std::getline(std::cin, message)) {
            if (!net::send_line(server, message) || message == "/exit") break;
            std::cout << "> ";
        }

        net::shutdown_send(server);
        receiver.join();
        net::close_socket(server);
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка клиента: " << ex.what() << '\n';
        return 1;
    }
}
