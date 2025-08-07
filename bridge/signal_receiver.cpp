#include <iostream>
#include <string>
#include <sstream>
#include <netinet/in.h>
#include <unistd.h>
#include "json.hpp"
#include <random>
#include <iomanip>

using json = nlohmann::json;
const int PORT = 9100;
const int BUFFER_SIZE = 1024;

// Simulated last known price
double get_last_known_price(const std::string& symbol) {
    if (symbol == "AAPL") return 189.23;
    if (symbol == "GOOG") return 2745.50;
    return 100.00;
}

// Simulate slippage
double apply_slippage(double price) {
    std::default_random_engine generator;
    std::normal_distribution<double> distribution(0.0, 0.002);
    double slippage_percent = distribution(generator);
    return price * (1.0 + slippage_percent);
}

// Simulate partial fills
double simulate_fill_ratio() {
    std::default_random_engine generator;
    std::uniform_real_distribution<double> distribution(0.7, 1.0);
    return distribution(generator);
}

void execute_order(const std::string& side, const std::string& symbol, int quantity) {
    std::cout << "Received signal: " << side << " " << quantity << " " << symbol << std::endl;

    double base_price = get_last_known_price(symbol);
    double filled_price = apply_slippage(base_price);
    double fill_ratio = simulate_fill_ratio();
    int filled_quantity = static_cast<int>(quantity * fill_ratio);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Executed " << side << " " << filled_quantity << "/" << quantity << " " << symbol
              << " @ $" << filled_price
              << " (fill: " << static_cast<int>(fill_ratio * 100) << "%, slippage: "
              << ((filled_price - base_price) / base_price) * 100 << "%)" << std::endl;
}

int main() {
    std::cout << "SIGNAL RECEIVER running on port " << PORT << "..." << std::endl;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        perror("Socket failed");
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    std::cout << "Waiting for Python signal generator to connect..." << std::endl;
    int addrlen = sizeof(address);
    while (true) {
        int client_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
        if (client_socket < 0) {
            perror("Accept failed");
            continue;
        }

        char buffer[BUFFER_SIZE] = {0};
        ssize_t valread = read(client_socket, buffer, BUFFER_SIZE);
        if (valread > 0) {
            try {
                json signal = json::parse(buffer);
                std::string side = signal["side"];
                std::string symbol = signal["symbol"];
                int quantity = signal["quantity"];
                execute_order(side, symbol, quantity);
            } catch (const std::exception& e) {
                std::cerr << "Error parsing JSON: " << e.what() << std::endl;
            }
        }

        close(client_socket);
    }

    close(server_fd);
    return 0;
}