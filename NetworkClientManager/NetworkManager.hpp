#pragma once

#include <string>
#include <vector>
#include <thread>
#include <functional>
#include <netinet/in.h>

class NetworkManager {
private:
    int socket_fd;
    sockaddr_in sock_info;
    bool running;

public:
    NetworkManager();
    virtual ~NetworkManager();

    int getSocketFd() const noexcept;
    bool getRunning() const noexcept;

    int closeConnection(int fd) noexcept;
    int makeSocket(int domain, int type, int protocol);

    bool sendMessage(int fd, const std::string& message);
    bool receiveMessage(int fd, std::string& message);

protected:
    void setRunning(const bool run) noexcept;
    void setSocketInfo(const sockaddr_in& info) noexcept;
};


class ServerNetworkManager : public NetworkManager {
private:
    std::vector<std::thread> threads;

public:
    ~ServerNetworkManager();

    int bindToSocket(const std::string& address, unsigned int port);
    int listenToClient(int num_of_clients);
    int acceptClient(sockaddr_in& client_addr);
    int createClientThread(int fd, std::function<void(int)> handler);
};


class ClientNetworkManager : public NetworkManager {
public:
    int connectToServer(const std::string& server_address, unsigned int port);
};
