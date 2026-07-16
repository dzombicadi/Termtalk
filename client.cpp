#include "NetworkClientManager/NetworkManager.hpp"
#include "CommandHandler/CommandHandler.hpp"
#include "ResponseHandler/ResponseHandler.hpp"
#include "UIManager/UIManager.hpp"

#include <iostream>

int main() {
    try {
        ClientNetworkManager client;

        // Create socket
        if (client.makeSocket(AF_INET, SOCK_STREAM, 0) < 0) {
            std::cerr << "Failed to create socket\n";
            return 1;
        }

        std::cout << "Connecting to server...\n";

        if (client.connectToServer("127.0.0.1", 8080) < 0) {
            std::cerr << "Failed to connect to server\n";
            std::cerr << "Make sure the server is running!\n";
            return 1;
        }

        std::cout << "Connected to chat server!\n";

        // Create handlers
        CommandHandler commandHandler(client);
        ResponseHandler responseHandler;
        UIManager ui(client, commandHandler, responseHandler);

        // Start UI (blocking)
        ui.start();

    } catch (const std::exception& e) {
        std::cerr << "Client error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
