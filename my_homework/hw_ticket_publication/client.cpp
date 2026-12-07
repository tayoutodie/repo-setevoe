#include "net.hpp"
#include <iostream>
#include <string>

int main() {
    try {
        net::Runtime runtime;
        const auto server = net::connect_to("127.0.0.1", 54008);

        std::string name, category, priority, description, hours;
        std::cout << "ФИО заявителя: ";
        std::getline(std::cin, name);
        std::cout << "Категория (ПО/сеть/оборудование/другое): ";
        std::getline(std::cin, category);
        std::cout << "Приоритет (низкий/средний/высокий): ";
        std::getline(std::cin, priority);
        std::cout << "Описание проблемы (одна строка): ";
        std::getline(std::cin, description);
        std::cout << "Оценка времени решения, часов: ";
        std::getline(std::cin, hours);

        const bool sent =
            net::send_line(server, name) &&
            net::send_line(server, category) &&
            net::send_line(server, priority) &&
            net::send_line(server, description) &&
            net::send_line(server, hours);

        if (!sent) throw std::runtime_error("Ошибка передачи заявки");

        std::string answer;
        if (net::receive_line(server, answer)) std::cout << answer << '\n';
        net::close_socket(server);
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка клиента: " << ex.what() << '\n';
        return 1;
    }
}
