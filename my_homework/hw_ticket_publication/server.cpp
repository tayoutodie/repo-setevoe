#include "net.hpp"
#include <atomic>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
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

std::string csv(const std::string& value) {
    std::string result = "\"";
    for (char c : value) {
        if (c == '"') result += "\"\"";
        else result += c;
    }
    result += '"';
    return result;
}

std::string now_text() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

int main() {
    try {
        net::Runtime runtime;
        const auto listener = net::listen_on(54008);
        std::atomic<int> next_id{1};
        std::mutex file_mutex;
        std::mutex console_mutex;

        std::cout << "Портал публикации заявок запущен на порту 54008.\n";
        for (;;) {
            const auto client = net::accept_one(listener);
            std::thread([client, &next_id, &file_mutex, &console_mutex]() {
                std::string name, category, priority, description, hours_text;
                const bool ok =
                    net::receive_line(client, name) &&
                    net::receive_line(client, category) &&
                    net::receive_line(client, priority) &&
                    net::receive_line(client, description) &&
                    net::receive_line(client, hours_text);

                double hours = 0.0;
                if (!ok || name.empty() || description.empty() ||
                    !parse_hours(hours_text, hours)) {
                    net::send_line(client, "Отклонено: проверьте заполнение полей.");
                    net::close_socket(client);
                    return;
                }

                const int id = next_id++;
                const std::string created = now_text();
                {
                    std::lock_guard<std::mutex> lock(file_mutex);
                    std::ofstream file("tickets.csv", std::ios::app);
                    if (file.tellp() == 0) {
                        file << "id,created,applicant,category,priority,description,hours,status\n";
                    }
                    file << id << ',' << csv(created) << ',' << csv(name) << ','
                         << csv(category) << ',' << csv(priority) << ','
                         << csv(description) << ',' << hours << ','
                         << csv("Принята") << '\n';
                }
                {
                    std::lock_guard<std::mutex> lock(console_mutex);
                    std::cout << "Заявка №" << id << " | " << created
                              << " | " << name << " | " << category
                              << " | " << priority << " | " << hours << " ч.\n"
                              << "Описание: " << description << '\n';
                }

                net::send_line(client, "Заявка №" + std::to_string(id) +
                                        " опубликована. Статус: принята.");
                net::close_socket(client);
            }).detach();
        }
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка сервера: " << ex.what() << '\n';
        return 1;
    }
}
