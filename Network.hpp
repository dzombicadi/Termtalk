#pragma once

// Platform socket compatibility layer.
// Everything below exposes one set of names (socket_t, close_socket, ...)
// so NetworkManager compiles unchanged on both Windows (Winsock2) and
// Linux (POSIX sockets).

#include <string>
#include <system_error>

#ifdef _WIN32

#include <winsock2.h>
#include <ws2tcpip.h>

using socket_t = SOCKET;
inline constexpr socket_t INVALID_SOCKET_FD = INVALID_SOCKET;

inline bool socket_valid(socket_t s) { return s != INVALID_SOCKET; }
inline int close_socket(socket_t s) { return closesocket(s); }
inline int last_socket_error() { return WSAGetLastError(); }

// Winsock needs WSAStartup once per process before any socket call
inline bool init_sockets() {
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
}

// Winsock's send/recv take char* and int, POSIX takes void* and size_t;
// these wrappers hide the difference
inline int sock_send(socket_t s, const void* buf, size_t len, int flags) {
    return ::send(s, static_cast<const char*>(buf), static_cast<int>(len), flags);
}
inline int sock_recv(socket_t s, void* buf, size_t len, int flags) {
    return ::recv(s, static_cast<char*>(buf), static_cast<int>(len), flags);
}

#else

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cerrno>

using socket_t = int;
inline constexpr socket_t INVALID_SOCKET_FD = -1;

inline bool socket_valid(socket_t s) { return s >= 0; }
inline int close_socket(socket_t s) { return ::close(s); }
inline int last_socket_error() { return errno; }

inline bool init_sockets() { return true; }  // nothing to initialize on POSIX

inline int sock_send(socket_t s, const void* buf, size_t len, int flags) {
    return static_cast<int>(::send(s, buf, len, flags));
}
inline int sock_recv(socket_t s, void* buf, size_t len, int flags) {
    return static_cast<int>(::recv(s, buf, len, flags));
}

#endif

inline std::string print_error(const int errnum) {
    return std::system_category().message(errnum);
}
