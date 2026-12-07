#include "net.hpp"
#include <atomic>
#include <iostream>
#include <string>
#include <thread>

int main() {
    try {
        net::Runtime runtime;
        const auto server = net::connect_to("127.0.0.1", 54004);

        std::string name;
        std::cout << "Имя: ";
        std::getline(std::cin, name);
        if (name.empty()) name = "Игрок";
        net::send_line(server, name);

        std::atomic<bool> receiving{true};
        std::thread receiver([&]() {
            std::string message;
            while (net::receive_line(server, message)) {
                std::cout << "\n" << message << "\n> " << std::flush;
            }
            receiving = false;
        });

        std::cout << "Чат запущен. Для выхода введите /exit.\n> ";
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
