#include "NetworkManager.hpp"

#include <iostream>
#include <cstring>
#include <thread>
#include "Network.hpp"

NetworkManager::NetworkManager() : socket_fd(INVALID_SOCKET_FD), running(false) {}

NetworkManager::~NetworkManager() {
    if (socket_valid(socket_fd)) closeConnection(socket_fd);
}

socket_t NetworkManager::getSocketFd() const noexcept {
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

int NetworkManager::closeConnection(socket_t fd) noexcept {
    if (close_socket(fd) == -1) {
        std::cerr << print_error(last_socket_error()) << std::endl;
        return -1;
    }
    return 0;
}

int NetworkManager::makeSocket(int domain, int type, int protocol) {
    // WSAStartup on Windows, no-op on POSIX; runs once per process
    static const bool sockets_ready = init_sockets();
    if (!sockets_ready) {
        std::cerr << "Socket layer initialization failed" << std::endl;
        return -1;
    }

    socket_fd = socket(domain, type, protocol);
    if (!socket_valid(socket_fd)) {
        std::cerr << print_error(last_socket_error()) << std::endl;
        return -1;
    }

    int opt = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt)) == -1) {
        std::cerr << print_error(last_socket_error()) << std::endl;
        return -1;
    }

    return 0;
}

bool NetworkManager::sendMessage(socket_t fd, const std::string &message) {
    uint32_t len = htonl(message.size());

    if (sock_send(fd, &len, sizeof(len), 0) != static_cast<int>(sizeof(len))) {
        std::cerr << print_error(last_socket_error()) << std::endl;
        return false;
    }

    size_t all = 0;
    while (all < message.size()) {
        int sent = sock_send(fd, message.data() + all, message.size() - all, 0);
        if (sent < 1) {
            std::cerr << print_error(last_socket_error()) << std::endl;
            return false;
        }
        all += sent;
    }

    return true;
}

bool NetworkManager::receiveMessage(socket_t fd, std::string &message)
{
    uint32_t msg_len = 0;
    if (sock_recv(fd, &msg_len, sizeof(msg_len), MSG_WAITALL) <= 0) {
        return false;
    }

    uint32_t len = ntohl(msg_len);
    if (len > 10 * 1024 * 1024) {
        return false;
    }

    message.resize(len);
    if (sock_recv(fd, message.data(), len, MSG_WAITALL) <= 0) {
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

    if (address.empty() || address == "0.0.0.0") {
        server.sin_addr.s_addr = INADDR_ANY;
    } else if (inet_pton(AF_INET, address.c_str(), &server.sin_addr) <= 0) {
        std::cerr << "Invalid bind address: " << address << std::endl;
        return -1;
    }

    if (bind(getSocketFd(), (sockaddr *)&server, sizeof(server)) == -1) {
        std::cerr << print_error(last_socket_error()) << std::endl;
        return -1;
    }

    setSocketInfo(server);
    return 0;
}

int ServerNetworkManager::listenToClient(int num_of_clients)
{
    if (listen(getSocketFd(), num_of_clients) == -1) {
        std::cerr << print_error(last_socket_error()) << std::endl;
        return -1;
    }

    setRunning(true);
    return 0;
}

socket_t ServerNetworkManager::acceptClient(sockaddr_in &client_addr)
{
    socklen_t len = sizeof(client_addr);
    return accept(getSocketFd(), (sockaddr *)&client_addr, &len);
}

int ServerNetworkManager::createClientThread(socket_t fd, std::function<void(socket_t)> handler)
{
    // detached: the thread exits when its client disconnects, nothing has to join it
    std::thread(handler, fd).detach();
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
        std::cerr << print_error(last_socket_error()) << std::endl;
        return -1;
    }

    setSocketInfo(server);
    setRunning(true);
    return 0;
}
