#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <string>
#include <random>
#include <iomanip>

// Simulated last known price (in a real system, this would come from live market data)
double get_last_known_price(const std::string& symbol) {
    if (symbol == "AAPL") return 189.23;
    if (symbol == "GOOG") return 2745.50;
    return 100.00;  // default
}

// Simulate slippage as a percentage of the price
double apply_slippage(double price) {
    std::default_random_engine generator;
    std::normal_distribution<double> distribution(0.0, 0.002); // 0.2% std dev
    double slippage_percent = distribution(generator);
    return price * (1.0 + slippage_percent);
}

// Simulate partial fill percentage
double simulate_fill_ratio() {
    std::default_random_engine generator;
    std::uniform_real_distribution<double> distribution(0.7, 1.0);  // 70% to 100%
    return distribution(generator);
}

void execute_order(const std::string& side, const std::string& symbol, int quantity) {
    std::cout << "Processing order: " << side << " " << quantity << " shares of " << symbol << std::endl;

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
    std::cout << "ORDER EXECUTION ENGINE starting on port 9001..." << std::endl;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        perror("Socket failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(9001);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        return 1;
    }

    if (listen(server_fd, 3) < 0) {
        perror("Listen failed");
        return 1;
    }

    std::cout << "Listening for client connections on port 9001..." << std::endl;

    while (true) {
        int addrlen = sizeof(address);
        int client_fd = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
        if (client_fd < 0) {
            perror("Accept failed");
            continue;
        }

        std::cout << "New client connected." << std::endl;

        char buffer[1024] = {0};
        while (true) {
            ssize_t bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
            if (bytes_read <= 0) break;
            buffer[bytes_read] = '\0';

            std::string input(buffer);
            input.erase(std::remove(input.begin(), input.end(), '\n'), input.end());
            std::istringstream iss(input);
            std::string side, symbol, qty_str;
            if (std::getline(iss, side, ',') && std::getline(iss, symbol, ',') && std::getline(iss, qty_str)) {
                int quantity = std::stoi(qty_str);
                execute_order(side, symbol, quantity);
            }
        }

        std::cout << "Client disconnected." << std::endl;
        close(client_fd);
    }
}