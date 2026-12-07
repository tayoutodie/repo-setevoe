#include "net.hpp"
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

int main() {
    try {
        net::Runtime runtime;
        const auto listener = net::listen_on(54001);
        std::mutex console_mutex;

        std::cout << "Сервер части 1 запущен на порту 54001\n";
        for (;;) {
            const auto client = net::accept_one(listener);
            std::thread([client, &console_mutex]() {
                std::string username;
                if (!net::receive_line(client, username)) {
                    net::close_socket(client);
                    return;
                }

                {
                    std::lock_guard<std::mutex> lock(console_mutex);
                    std::cout << "Подключился пользователь: " << username << '\n';
                }

                std::string message;
                while (net::receive_line(client, message)) {
                    std::lock_guard<std::mutex> lock(console_mutex);
                    std::cout << '[' << username << "] " << message << '\n';
                }

                {
                    std::lock_guard<std::mutex> lock(console_mutex);
                    std::cout << "Отключился пользователь: " << username << '\n';
                }
                net::close_socket(client);
            }).detach();
        }
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка сервера: " << ex.what() << '\n';
        return 1;
    }
}
