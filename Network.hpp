#include <iostream>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include <vector>
#include <thread>
#include <iostream>
#include <functional>

#include <fstream>
#include <nlohmann/json.hpp>

#include <mysqlx/xdevapi.h>

#define socket_family AF_INET
#define socket_type SOCK_STREAM
#define socket_address INADDR_ANY
#define PORT 8080

inline std::string print_error(const int errnum) {
    char buf[256];
    strerror_r(errnum, buf, sizeof(buf));
    return std::string(buf);
}
