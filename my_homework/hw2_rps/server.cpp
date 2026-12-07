#include "net.hpp"
#include <cctype>
#include <iostream>
#include <string>

char normalize_choice(const std::string& value) {
    if (value == "r" || value == "R" || value == "камень" || value == "Камень") return 'r';
    if (value == "p" || value == "P" || value == "бумага" || value == "Бумага") return 'p';
    if (value == "s" || value == "S" || value == "ножницы" || value == "Ножницы") return 's';
    return '?';
}

std::string result_for(char first, char second) {
    if (first == '?' || second == '?') return "Некорректный выбор";
    if (first == second) return "Ничья";
    const bool first_wins =
        (first == 'r' && second == 's') ||
        (first == 's' && second == 'p') ||
        (first == 'p' && second == 'r');
    return first_wins ? "Победа" : "Поражение";
}

int main() {
    try {
        net::Runtime runtime;
        const auto listener = net::listen_on(54002, 2);
        std::cout << "Сервер КНБ ожидает двух игроков на порту 54002...\n";

        const auto player1 = net::accept_one(listener);
        std::cout << "Игрок 1 подключился.\n";
        const auto player2 = net::accept_one(listener);
        std::cout << "Игрок 2 подключился.\n";

        std::string choice1, choice2;
        const bool ok1 = net::receive_line(player1, choice1);
        const bool ok2 = net::receive_line(player2, choice2);

        if (ok1 && ok2) {
            const char a = normalize_choice(choice1);
            const char b = normalize_choice(choice2);
            const std::string r1 = result_for(a, b);
            const std::string r2 = result_for(b, a);
            net::send_line(player1, r1);
            net::send_line(player2, r2);
            std::cout << "Выборы получены. Игрок 1: " << r1
                      << "; игрок 2: " << r2 << '\n';
        } else {
            if (ok1) net::send_line(player1, "Соперник отключился");
            if (ok2) net::send_line(player2, "Соперник отключился");
        }

        net::close_socket(player1);
        net::close_socket(player2);
        net::close_socket(listener);
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка сервера: " << ex.what() << '\n';
        return 1;
    }
}
