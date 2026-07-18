# TermTalk

A client–server terminal chat application written in modern C++17, with a MySQL
database backend, a JSON message protocol over raw TCP sockets, multithreaded
request handling, and Argon2id password hashing.

Runs natively on **Linux** and **Windows** through a small POSIX/Winsock
compatibility layer — no frameworks, sockets are handled by hand.

---

## Table of Contents

- [About the Project](#about-the-project)
  - [Background](#background)
- [Features](#features)
- [Architecture](#architecture)
- [Protocol](#protocol)
- [Demo](#demo)
- [Getting Started](#getting-started)
  - [Prerequisites](#prerequisites)
  - [Database Setup](#database-setup)
  - [Building on Linux](#building-on-linux)
  - [Building on Windows](#building-on-windows)
- [Running](#running)
- [Security](#security)
- [Known Limitations](#known-limitations)
- [Project Structure](#project-structure)

---

## About the Project

This is a from-scratch chat system: a multithreaded TCP **server** that talks to
a MySQL database, and a terminal **client** with a menu-driven UI. The two
communicate using length-prefixed JSON messages over a socket — every request
and response is a small JSON document, framed by a 4-byte length header so
messages never split or merge on the wire.

The goal of the project is to demonstrate systems-level C++ without hiding
behind frameworks: raw BSD/Winsock sockets, manual thread management,
mutex-guarded shared state, prepared SQL statements, and password hashing done
correctly.

**Tech stack:**

| Layer | Technology |
|---|---|
| Language | C++17 |
| Networking | POSIX sockets / Winsock2 (custom compatibility layer) |
| Serialization | [nlohmann/json](https://github.com/nlohmann/json) |
| Database | MySQL 8 via [Connector/C++ X DevAPI](https://dev.mysql.com/doc/x-devapi-userguide/en/) |
| Password hashing | [libsodium](https://libsodium.gitbook.io/doc/) — Argon2id |
| Build system | CMake (+ vcpkg on Windows) |

### Background

This application was built during a **Software Engineer internship at HTEC
Group**, organized through my college, working **one 8-hour workday per week**
alongside my studies. The
goals of the internship went beyond the code itself:

- practice **object-oriented design** in C++ on a real, multi-module codebase
- learn how professional teams actually work — **Jira** for task tracking,
  **Bitbucket** for repositories, branches, and pull requests
- experience what it means when many people collaborate on one project:
  tickets, code reviews, and splitting work into independent modules

The original version was written **entirely by hand, without any AI
assistance** — using only official documentation (man pages, the MySQL X DevAPI
guide, the nlohmann/json reference). The first commit preserves that fully
hand-written state. Later commits are a polish pass: build system, security
hardening, concurrency fixes, and cross-platform support.

## Features

- **Accounts** — register and log in; passwords are hashed with Argon2id
  (salt and cost parameters embedded in the hash, constant-time verification)
- **Private chat** — 1-on-1 conversations with full history stored in MySQL
- **Friend system** — send friend requests, list pending requests, accept them;
  you can only message users who accepted your request
- **Group chat** — create groups, add friends to them, group message history;
  the server enforces group membership on every message
- **Concurrent clients** — the server spawns a detached thread per connection;
  shared state (logged-in users, the database session) is mutex-protected
- **Cross-platform** — one codebase compiles on Linux (g++) and Windows (MSVC)

## Architecture

```mermaid
flowchart LR
    subgraph Client
        UI[UIManager<br/>terminal menus] --> CH[CommandHandler<br/>builds JSON requests]
        UI --> RH2[ResponseHandler<br/>renders server replies]
        CH --> CNet[ClientNetworkManager]
        RH2 --> CNet
    end

    CNet <-->|length-prefixed JSON / TCP :8080| SNet

    subgraph Server
        SNet[ServerNetworkManager<br/>accept + thread per client] --> REQ[RequestHandler<br/>dispatch by request type]
        REQ --> US[UserService]
        REQ --> MS[MessageService]
        US --> DB[DatabaseManager]
        MS --> DB
        DB <--> MySQL[(MySQL 8<br/>X DevAPI :33060)]
    end
```

Each module has one job:

| Module | Role |
|---|---|
| `Network.hpp` | Platform compatibility layer — `socket_t`, send/recv wrappers, one `#ifdef` for Winsock vs POSIX |
| `NetworkClientManager/` | Socket lifecycle: create, bind, listen, accept, connect, framed send/receive |
| `RequestHandler/` | Server-side dispatcher — validates each JSON request and routes it to a service |
| `UserService/`, `MessageService/` | Business logic: accounts, contacts, private and group messages |
| `DatabaseManager/` | All SQL, via prepared statements; a mutex serializes access to the shared session |
| `CommandHandler/` | Client-side request builder |
| `ResponseHandler/` | Client-side response renderer |
| `UIManager/` | Terminal menu loop |

## Protocol

Every message is UTF-8 JSON preceded by a 4-byte big-endian length. Examples:

```jsonc
// client -> server
{ "type": "login",    "username": "Adi", "password": "..." }
{ "type": "message",  "to": "Sara",      "content": "Hello!" }
{ "type": "group_message", "group_id": 1, "content": "Meeting at 5" }

// server -> client
{ "type": "login_response", "success": true, "username": "Adi", "message": "Login successful" }
{ "type": "error", "message": "You are not in this group" }
```

Malformed JSON or wrong field types never crash the server — every request is
parsed and processed inside a `try`/`catch`, and errors go back to the client
as an `error` response.

## Demo

```text
1. Login
2. Register
3. Exit
Choice: 1
Username: Adi
Password: ******

--- Logged in as Adi ---
1. Open chat
2. Open group chat
3. Create group
4. Add user to group
5. Add a friend
6. List friend requests
7. Logout
Choice: 1
Chat with: Sara

--- Chat history ---
[15-07-2026 18:02:11] Adi: Hello Sara!
[15-07-2026 18:02:40] Sara: Hey Adi, how are you?
(type /exit to leave chat)
>
```

## Getting Started

### Prerequisites

- A C++17 compiler (g++ on Linux, MSVC / VS 2022 Build Tools on Windows)
- CMake ≥ 3.16 (≥ 3.20 on Windows, for presets)
- **MySQL Server 8** with the X Plugin enabled (it is by default, port `33060`)
- Libraries: nlohmann/json, MySQL Connector/C++ (X DevAPI), libsodium

### Database Setup

Run the included SQL script against your local MySQL server:

```sh
mysql -u root -p < Projekat-HTEC-Adi.sql
```

It creates the `baza_Adi` schema, all tables in dependency order, sample data
(users, friendships, messages, a group), and the `chatapp` MySQL account the
server connects with. The connection string lives at the top of `server.cpp`:

```
mysqlx://chatapp:adi123@localhost:33060
```

> Note: sample users are seeded with pre-generated Argon2id hashes. The easiest
> way to try the app is to **register a fresh account** in the client.

### Building on Linux

```sh
sudo apt install build-essential cmake nlohmann-json3-dev libsodium-dev
# install MySQL Connector/C++ from https://dev.mysql.com/downloads/connector/cpp/

cmake -B build
cmake --build build
```

### Building on Windows

1. Install [VS 2022 Build Tools](https://visualstudio.microsoft.com/downloads/) (C++ workload) and [vcpkg](https://github.com/microsoft/vcpkg)
2. Install dependencies and set the environment variable:

```bat
vcpkg install mysql-connector-cpp libsodium nlohmann-json
setx VCPKG_ROOT "C:\path\to\vcpkg"
```

3. From the **x64 Native Tools Command Prompt for VS 2022**:

```bat
cmake --preset vcpkg
cmake --build build
```

## Running

Start the server first, then any number of clients:

```sh
./build/server     # Chat Server Running on Port 8080
./build/client     # connects to 127.0.0.1:8080
```

Everything runs on **localhost** by design — this is a local/LAN demo project,
not an internet-facing service.

## Security

- **Argon2id password hashing** via libsodium (`crypto_pwhash_str`) — per-user
  salt, memory-hard parameters, constant-time verification; plaintext passwords
  are never stored or logged
- **Prepared statements** everywhere — user input never gets concatenated into
  SQL
- **Server-side authorization** — login state, friendship, and group membership
  are checked on the server for every request; the client is never trusted
- **Framed protocol with a size cap** — messages above 10 MB are rejected,
  malformed input is answered with an error instead of crashing a thread

## Known Limitations

Honest list of what this project does *not* do (by design, to keep it simple):

- Chat is request/response — new messages appear when you send or reopen a
  chat, there is no server push to idle clients
- Traffic is plain TCP on localhost; there is no TLS layer
- One shared database session, serialized with a mutex — fine for a demo,
  a connection pool would be the production answer
- Database credentials are hardcoded in `server.cpp` for easy local setup

## Project Structure

```text
├── CMakeLists.txt            # cross-platform build
├── CMakePresets.json         # vcpkg preset for Windows
├── Network.hpp               # POSIX/Winsock compatibility layer
├── Projekat-HTEC-Adi.sql     # schema + sample data + DB user
├── server.cpp / client.cpp   # entry points
├── NetworkClientManager/     # socket lifecycle + framing
├── RequestHandler/           # server request dispatch
├── UserService/              # accounts, friends, groups
├── MessageService/           # private & group messages
├── DatabaseManager/          # all SQL (X DevAPI)
├── CommandHandler/           # client request builder
├── ResponseHandler/          # client response renderer
└── UIManager/                # terminal UI
```
