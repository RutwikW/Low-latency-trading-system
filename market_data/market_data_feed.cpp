#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <string>
#include <sstream>
#include <netinet/in.h>
#include <unistd.h>

const int PORT = 9000;  // TCP port to send data on
const int INTERVAL_MS = 10;  // Interval between updates

// Generate a timestamp in ISO 8601 format
std::string get_current_timestamp() {
    using namespace std::chrono;
    auto now = system_clock::now();
    auto now_time = system_clock::to_time_t(now);
    auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::tm* ptm = std::gmtime(&now_time);
    char buffer[32];
    std::strftime(buffer, 32, "%Y-%m-%dT%H:%M:%S", ptm);
    
    std::ostringstream timestamp;
    timestamp << buffer << "." << ms.count() << "Z";
    return timestamp.str();
}

int main() {
    std::cout << "Starting market data feed on port " << PORT << "..." << std::endl;

    // Create TCP socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind socket to address
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // Listen for incoming connection
    if (listen(server_fd, 1) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    std::cout << "Waiting for client to connect..." << std::endl;
    int addrlen = sizeof(address);
    int client_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
    if (client_socket < 0) {
        perror("Accept failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    std::cout << "Client connected. Streaming data..." << std::endl;

    // Simulate market data
    double price = 100.0;
    std::default_random_engine generator;
    std::normal_distribution<double> distribution(0.0, 0.1);  // Small price movements

    while (true) {
        // Simulate slight random price change
        price += distribution(generator);

        // Create message: SYMBOL,PRICE,TIMESTAMP
        std::ostringstream message;
        message << "AAPL," << price << "," << get_current_timestamp() << "\n";

        // Send message to client
        std::string msg = message.str();
        send(client_socket, msg.c_str(), msg.size(), 0);

        // Wait for next tick
        std::this_thread::sleep_for(std::chrono::milliseconds(INTERVAL_MS));
    }

    close(client_socket);
    close(server_fd);
    return 0;
}