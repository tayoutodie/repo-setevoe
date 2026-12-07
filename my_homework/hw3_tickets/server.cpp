#include "net.hpp"
#include <atomic>
#include <cmath>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

bool parse_hours(const std::string& text, double& value) {
    try {
        std::size_t used = 0;
        value = std::stod(text, &used);
        return used == text.size() && std::isfinite(value) && value >= 0.0;
    } catch (...) {
        return false;
    }
}

int main() {
    try {
        net::Runtime runtime;
        const auto listener = net::listen_on(54005);
        std::atomic<int> next_id{1};
        std::mutex log_mutex;

        std::cout << "Сервер заявок запущен на порту 54005.\n";
        for (;;) {
            const auto client = net::accept_one(listener);
            std::thread([client, &next_id, &log_mutex]() {
                std::string name, description, priority, hours_text;
                const bool received =
                    net::receive_line(client, name) &&
                    net::receive_line(client, description) &&
                    net::receive_line(client, priority) &&
                    net::receive_line(client, hours_text);

                double hours = 0.0;
                if (!received || name.empty() || description.empty() ||
                    !parse_hours(hours_text, hours)) {
                    net::send_line(client, "Ошибка: заявка заполнена некорректно.");
                    net::close_socket(client);
                    return;
                }

                const int id = next_id++;
                {
                    std::lock_guard<std::mutex> lock(log_mutex);
                    std::cout << "\nЗаявка №" << id
                              << "\nЗаявитель: " << name
                              << "\nПроблема: " << description
                              << "\nПриоритет: " << priority
                              << "\nВремя решения: " << hours << " ч.\n";
                    std::ofstream file("requests.log", std::ios::app);
                    file << "Заявка №" << id << '\n'
                         << "Заявитель: " << name << '\n'
                         << "Проблема: " << description << '\n'
                         << "Приоритет: " << priority << '\n'
                         << "Время решения: " << hours << " ч.\n"
                         << "------------------------------\n";
                }

                net::send_line(client, "Заявка №" + std::to_string(id) +
                                        " принята техподдержкой.");
                net::close_socket(client);
            }).detach();
        }
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка сервера: " << ex.what() << '\n';
        return 1;
    }
}
