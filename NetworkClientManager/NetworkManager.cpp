#include "NetworkManager.hpp"

#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include "Network.hpp"

NetworkManager::NetworkManager() : socket_fd(-1), running(false) {}

NetworkManager::~NetworkManager() {
    if (socket_fd != 0) closeConnection(socket_fd);
}

int NetworkManager::getSocketFd() const noexcept {
    return socket_fd;
}

bool NetworkManager::getRunning() const noexcept {
    return running;
}

void NetworkManager::setRunning(const bool run) noexcept {
    running = run;
}

void NetworkManager::setSocketInfo(const sockaddr_in &info) noexcept {
    sock_info = info;
}

int NetworkManager::closeConnection(int fd) noexcept {
    if (close(fd) == -1) {
        std::cerr << print_error(errno) << std::endl;
        return -1;
    }
    return 0;
}

int NetworkManager::makeSocket(int domain, int type, int protocol) {
    socket_fd = socket(domain, type, protocol);
    if (socket_fd == -1) {
        std::cerr << print_error(errno) << std::endl;
        return -1;
    }

    int opt = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        std::cerr << print_error(errno) << std::endl;
        return -1;
    }

    return socket_fd;
}

bool NetworkManager::sendMessage(int fd, const std::string &message) {
    uint32_t len = htonl(message.size());

    if (send(fd, &len, sizeof(len), 0) != sizeof(len)) {
        std::cerr << print_error(errno) << std::endl;
        return false;
    }

    size_t all = 0;
    while (all < message.size()) {
        ssize_t sent = send(fd, message.data() + all, message.size() - all, 0);
        if (sent < 1) {
            std::cerr << print_error(errno) << std::endl;
            return false;
        }
        all += sent;
    }

    return true;
}

bool NetworkManager::receiveMessage(int fd, std::string &message)
{
    uint32_t msg_len = 0;
    if (recv(fd, &msg_len, sizeof(msg_len), MSG_WAITALL) <= 0) {
        return false;
    }

    uint32_t len = ntohl(msg_len);
    if (len > 10 * 1024 * 1024) {
        return false;
    }

    message.resize(len);
    if (recv(fd, message.data(), len, MSG_WAITALL) <= 0) {
        return false;
    }

    return true;
}

ServerNetworkManager::~ServerNetworkManager()
{
    setRunning(false);
}

int ServerNetworkManager::bindToSocket(const std::string &address, unsigned int port)
{
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    server.sin_addr.s_addr = address.empty() || address == "0.0.0.0" ? INADDR_ANY : inet_addr(address.c_str());

    if (bind(getSocketFd(), (sockaddr *)&server, sizeof(server)) == -1) {
        std::cerr << print_error(errno) << std::endl;
        return -1;
    }

    setSocketInfo(server);
    return 0;
}

int ServerNetworkManager::listenToClient(int num_of_clients)
{
    if (listen(getSocketFd(), num_of_clients) == -1) {
        std::cerr << print_error(errno) << std::endl;
        return -1;
    }

    setRunning(true);
    return 0;
}

int ServerNetworkManager::acceptClient(sockaddr_in &client_addr)
{
    socklen_t len = sizeof(client_addr);
    return accept(getSocketFd(), (sockaddr *)&client_addr, &len);
}

int ServerNetworkManager::createClientThread(int fd, std::function<void(int)> handler)
{
    threads.emplace_back(handler, fd);
    return 0;
}

int ClientNetworkManager::connectToServer(const std::string &server_address, unsigned int port)
{
    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    if (inet_pton(AF_INET, server_address.c_str(), &server.sin_addr) <= 0) {
        return -1;
    }

    if (connect(getSocketFd(), (sockaddr *)&server, sizeof(server)) == -1) {
        std::cerr << print_error(errno) << std::endl;
        return -1;
    }

    setSocketInfo(server);
    setRunning(true);
    return 0;
}
