#include "net.hpp"
#include <algorithm>
#include <atomic>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Client {
    net::socket_t socket;
    std::string name;
    std::mutex send_mutex;
    std::atomic<bool> active{true};

    Client(net::socket_t s, std::string n)
        : socket(s), name(std::move(n)) {}
};

int main() {
    try {
        net::Runtime runtime;
        const auto listener = net::listen_on(54006);
        std::vector<std::shared_ptr<Client>> clients;
        std::mutex clients_mutex;
        std::mutex console_mutex;

        std::cout << "Многопользовательский чат запущен на порту 54006.\n";

        auto client_worker = [&](std::shared_ptr<Client> current) {
            std::string message;
            while (net::receive_line(current->socket, message)) {
                if (message == "/exit") break;

                {
                    std::lock_guard<std::mutex> lock(console_mutex);
                    std::cout << '[' << current->name << "] " << message << '\n';
                }

                std::vector<std::shared_ptr<Client>> snapshot;
                {
                    std::lock_guard<std::mutex> lock(clients_mutex);
                    snapshot = clients;
                }

                const std::string outgoing = current->name + ": " + message;
                for (const auto& peer : snapshot) {
                    if (peer == current || !peer->active.load()) continue;
                    std::lock_guard<std::mutex> send_lock(peer->send_mutex);
                    if (peer->active.load()) {
                        net::send_line(peer->socket, outgoing);
                    }
                }
            }

            current->active = false;
            {
                std::lock_guard<std::mutex> send_lock(current->send_mutex);
                net::shutdown_both(current->socket);
                net::close_socket(current->socket);
                current->socket = net::invalid_socket;
            }
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                clients.erase(
                    std::remove(clients.begin(), clients.end(), current),
                    clients.end()
                );
            }
            {
                std::lock_guard<std::mutex> lock(console_mutex);
                std::cout << "Отключился: " << current->name << '\n';
            }
        };

        for (;;) {
            const auto socket = net::accept_one(listener);
            std::string name;
            if (!net::receive_line(socket, name)) {
                net::close_socket(socket);
                continue;
            }

            auto client = std::make_shared<Client>(socket, name);
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                clients.push_back(client);
            }
            {
                std::lock_guard<std::mutex> lock(console_mutex);
                std::cout << "Подключился: " << name << '\n';
            }
            std::thread(client_worker, client).detach();
        }
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка сервера: " << ex.what() << '\n';
        return 1;
    }
}
