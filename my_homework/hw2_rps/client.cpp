#include "net.hpp"
#include <iostream>
#include <string>

int main() {
    try {
        net::Runtime runtime;
        const auto server = net::connect_to("127.0.0.1", 54002);

        std::string choice;
        std::cout << "Выберите: камень (r), ножницы (s), бумага (p): ";
        std::getline(std::cin, choice);
        if (!net::send_line(server, choice)) {
            throw std::runtime_error("Не удалось отправить выбор");
        }

        std::string result;
        if (net::receive_line(server, result)) {
            std::cout << "Результат: " << result << '\n';
        } else {
            std::cout << "Сервер не прислал результат.\n";
        }
        net::close_socket(server);
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка клиента: " << ex.what() << '\n';
        return 1;
    }
}
