#include "net.hpp"
#include <iostream>
#include <string>

int main() {
    try {
        net::Runtime runtime;
        const auto server = net::connect_to("127.0.0.1", 54005);

        std::string name, description, priority, hours;
        std::cout << "Имя заявителя: ";
        std::getline(std::cin, name);
        std::cout << "Описание проблемы (одна строка): ";
        std::getline(std::cin, description);
        std::cout << "Приоритет (низкий/средний/высокий): ";
        std::getline(std::cin, priority);
        std::cout << "Ожидаемое время решения в часах: ";
        std::getline(std::cin, hours);

        if (!net::send_line(server, name) ||
            !net::send_line(server, description) ||
            !net::send_line(server, priority) ||
            !net::send_line(server, hours)) {
            throw std::runtime_error("Не удалось отправить заявку");
        }

        std::string answer;
        if (net::receive_line(server, answer)) {
            std::cout << answer << '\n';
        }
        net::close_socket(server);
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка клиента: " << ex.what() << '\n';
        return 1;
    }
}
