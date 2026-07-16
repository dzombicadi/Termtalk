#pragma once

#include <string>
#include <functional>
#include "Network.hpp"

class NetworkManager
{
private:
    socket_t socket_fd;
    sockaddr_in sock_info;
    bool running;

public:
    NetworkManager();
    virtual ~NetworkManager();

    socket_t getSocketFd() const noexcept;
    bool getRunning() const noexcept;

    int closeConnection(socket_t fd) noexcept;
    int makeSocket(int domain, int type, int protocol);

    bool sendMessage(socket_t fd, const std::string &message);
    bool receiveMessage(socket_t fd, std::string &message);

protected:
    void setRunning(const bool run) noexcept;
    void setSocketInfo(const sockaddr_in &info) noexcept;
};

class ServerNetworkManager : public NetworkManager
{
public:
    ~ServerNetworkManager();

    int bindToSocket(const std::string &address, unsigned int port);
    int listenToClient(int num_of_clients);
    socket_t acceptClient(sockaddr_in &client_addr);
    int createClientThread(socket_t fd, std::function<void(socket_t)> handler);
};

class ClientNetworkManager : public NetworkManager
{
public:
    int connectToServer(const std::string &server_address, unsigned int port);
};
