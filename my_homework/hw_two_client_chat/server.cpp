#include "net.hpp"
#include <array>
#include <atomic>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

int main() {
    try {
        net::Runtime runtime;
        const auto listener = net::listen_on(54004, 2);
        std::array<net::socket_t, 2> clients{};
        std::array<std::string, 2> names{};
        std::array<std::mutex, 2> send_mutex;
        std::array<std::atomic<bool>, 2> active;
        active[0] = true;
        active[1] = true;

        std::cout << "Чат ожидает двух клиентов на порту 54004...\n";
        for (int i = 0; i < 2; ++i) {
            clients[i] = net::accept_one(listener);
            if (!net::receive_line(clients[i], names[i])) {
                throw std::runtime_error("Клиент отключился до отправки имени");
            }
            std::cout << "Подключился: " << names[i] << '\n';
        }

        auto receive_and_forward = [&](int index) {
            const int other = 1 - index;
            std::string message;
            while (net::receive_line(clients[index], message)) {
                if (message == "/exit") break;
                const std::string outgoing = names[index] + ": " + message;
                std::lock_guard<std::mutex> lock(send_mutex[other]);
                if (active[other]) {
                    net::send_line(clients[other], outgoing);
                }
            }

            active[index] = false;
            {
                std::lock_guard<std::mutex> lock(send_mutex[other]);
                if (active[other]) {
                    net::send_line(clients[other],
                                   "[система] " + names[index] + " отключился");
                }
            }
        };

        std::thread first(receive_and_forward, 0);
        std::thread second(receive_and_forward, 1);
        first.join();
        second.join();

        for (auto s : clients) net::close_socket(s);
        net::close_socket(listener);
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка сервера: " << ex.what() << '\n';
        return 1;
    }
}
