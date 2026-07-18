#include "NetworkClientManager/NetworkManager.hpp"
#include "UserService/UserService.hpp"
#include "MessageService/MessageService.hpp"
#include "DatabaseManager/DatabaseManager.hpp"
#include "RequestHandler/RequestHandler.hpp"

#include <sodium.h>
#include <iostream>

int main()
{
    try
    {
        // libsodium must be initialized before any password hashing
        if (sodium_init() < 0)
        {
            std::cerr << "Failed to initialize libsodium" << std::endl;
            return 1;
        }

        // Database connection
        std::string db_url = "mysqlx://chatapp:adi123@localhost:33060";

        DatabaseManager dbManager(db_url, "baza_Adi");

        if (!dbManager.isConnected())
        {
            std::cerr << "Failed to connect to database!" << std::endl;
            return 1;
        }

        // Create server
        ServerNetworkManager server;

        if (server.makeSocket(AF_INET, SOCK_STREAM, 0) < 0)
        {
            std::cerr << "Failed to create socket" << std::endl;
            return 1;
        }

        if (server.bindToSocket("0.0.0.0", 8080) < 0)
        {
            std::cerr << "Failed to bind socket" << std::endl;
            return 1;
        }

        if (server.listenToClient(10) < 0)
        {
            std::cerr << "Failed to start listening" << std::endl;
            return 1;
        }

        // Create services
        UserService userService(dbManager);
        MessageService messageService(server, dbManager);
        RequestHandler handler(server, userService, messageService, dbManager);

        std::cout << "Chat Server Running on Port 8080" << std::endl;

        // Accept clients
        while (server.getRunning())
        {
            struct sockaddr_in client_addr;
            socket_t client_fd = server.acceptClient(client_addr);

            if (socket_valid(client_fd))
            {
                server.createClientThread(client_fd,
                                          [&handler](socket_t fd)
                                          { handler.handleClient(fd); });
            }
        }
    }
    catch (const std::exception &e)
    {
        std::cerr << "Server error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}