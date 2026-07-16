cmake_minimum_required(VERSION 3.16)
project(chat_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Project headers are included relative to the repo root,
# e.g. "NetworkClientManager/NetworkManager.hpp" and <Network.hpp>
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

find_package(Threads REQUIRED)

# --- Dependencies -----------------------------------------------------------
# find_path/find_library search the standard system locations on Linux
# (apt: nlohmann-json3-dev, libsodium-dev, MySQL Connector/C++) and the
# vcpkg tree on Windows when the vcpkg toolchain file is used.

find_path(NLOHMANN_JSON_INCLUDE_DIR nlohmann/json.hpp)
if(NOT NLOHMANN_JSON_INCLUDE_DIR)
    message(FATAL_ERROR "nlohmann/json.hpp not found (Linux: apt install nlohmann-json3-dev, Windows: vcpkg install nlohmann-json)")
endif()

find_path(MYSQL_CONCPP_INCLUDE_DIR mysqlx/xdevapi.h)
find_library(MYSQL_CONCPP_LIBRARY NAMES mysqlcppconnx)
if(NOT MYSQL_CONCPP_INCLUDE_DIR OR NOT MYSQL_CONCPP_LIBRARY)
    message(FATAL_ERROR "MySQL Connector/C++ (X DevAPI) not found - install mysql-connector-c++ so mysqlx/xdevapi.h and libmysqlcppconnx are available")
endif()

find_path(SODIUM_INCLUDE_DIR sodium.h)
find_library(SODIUM_LIBRARY NAMES sodium libsodium)
if(NOT SODIUM_INCLUDE_DIR OR NOT SODIUM_LIBRARY)
    message(FATAL_ERROR "libsodium not found (Linux: apt install libsodium-dev, Windows: vcpkg install libsodium)")
endif()

# --- Server -----------------------------------------------------------------
add_executable(server
    server.cpp
    NetworkClientManager/NetworkManager.cpp
    DatabaseManager/DatabaseManager.cpp
    UserService/UserService.cpp
    MessageService/MessageService.cpp
    RequestHandler/RequestHandler.cpp
)
target_include_directories(server PRIVATE
    ${NLOHMANN_JSON_INCLUDE_DIR}
    ${MYSQL_CONCPP_INCLUDE_DIR}
    ${SODIUM_INCLUDE_DIR}
)
target_link_libraries(server PRIVATE
    ${MYSQL_CONCPP_LIBRARY}
    ${SODIUM_LIBRARY}
    Threads::Threads
)

# --- Client -----------------------------------------------------------------
# The client needs the mysqlx *headers* only because Network.hpp includes
# <mysqlx/xdevapi.h>; it uses no database symbols, so nothing is linked.
add_executable(client
    client.cpp
    NetworkClientManager/NetworkManager.cpp
    CommandHandler/CommandHandler.cpp
    ResponseHandler/ResponseHandler.cpp
    UIManager/UIManager.cpp
)
target_include_directories(client PRIVATE
    ${NLOHMANN_JSON_INCLUDE_DIR}
    ${MYSQL_CONCPP_INCLUDE_DIR}
)
target_link_libraries(client PRIVATE Threads::Threads)

# --- Platform ---------------------------------------------------------------
# Winsock for the Windows build (the socket abstraction layer in
# NetworkManager is the remaining step before Windows compiles).
if(WIN32)
    target_link_libraries(server PRIVATE ws2_32)
    target_link_libraries(client PRIVATE ws2_32)
endif()
