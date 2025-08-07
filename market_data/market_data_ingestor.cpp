#include <iostream>
#include <string>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>

const char* SERVER_IP = "127.0.0.1";
const int SERVER_PORT = 9000;
const int BUFFER_SIZE = 1024;

int main() {
    std::cout << "Starting market data ingestor..." << std::endl;

    // Create a TCP socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    // Set up the server address struct
    sockaddr_in server_address{};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(SERVER_PORT);

    if (inet_pton(AF_INET, SERVER_IP, &server_address.sin_addr) <= 0) {
        std::cerr << "Invalid address or address not supported\n";
        return 1;
    }

    // Connect to the market data feed server
    if (connect(sock, (struct sockaddr*)&server_address, sizeof(server_address)) < 0) {
        perror("Connection failed");
        return 1;
    }

    std::cout << "Connected to market data feed.\n";

    // Open pipe to the Python XGBoost signal generator
    FILE* pipe = popen("python3 ../strategy/xgboost_signal_generator.py", "w");
    if (!pipe) {
        std::cerr << "Failed to open pipe to Python script.\n";
        close(sock);
        return 1;
    }

    std::cout << "Piping data to Python model...\n";

    char buffer[BUFFER_SIZE];
    while (true) {
        std::memset(buffer, 0, BUFFER_SIZE);
        ssize_t bytes_received = recv(sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_received > 0) {
            // Send the received data line to the Python script
            fprintf(pipe, "%s\n", buffer);
            fflush(pipe); // Ensure it goes through immediately
        } else if (bytes_received == 0) {
            std::cout << "Server closed the connection.\n";
            break;
        } else {
            perror("Receive failed");
            break;
        }
    }

    pclose(pipe);

    close(sock);
    return 0;
}