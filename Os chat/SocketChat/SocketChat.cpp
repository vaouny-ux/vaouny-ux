#include "SocketChat.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <sstream>

namespace {

constexpr std::uintptr_t kInvalidSocketHandle = static_cast<std::uintptr_t>(INVALID_SOCKET);

struct WinsockInitializer {
    bool ok = false;
    WinsockInitializer() {
        WSADATA wsaData{};
        ok = (WSAStartup(MAKEWORD(2, 2), &wsaData) == 0);
    }
    ~WinsockInitializer() {
        if (ok) {
            WSACleanup();
        }
    }
};

bool ensureWinsockInitialized() {
    static WinsockInitializer initializer;
    return initializer.ok;
}

bool isLocalHostAddress(const std::string& ip) {
    return ip == "127.0.0.1" || ip == "localhost" || ip == "0.0.0.0";
}

bool sendAllBytes(SOCKET sock, const char* data, int length) {
    int totalSent = 0;
    while (totalSent < length) {
        int sent = ::send(sock, data + totalSent, length - totalSent, 0);
        if (sent <= 0) {
            return false;
        }
        totalSent += sent;
    }
    return true;
}

} 

SocketChat::SocketChat()
    : serverIp("127.0.0.1"),
      serverPort(8080),
      userName("User"),
      connected(false),
      clientSocket(kInvalidSocketHandle),
      hostingServer(false),
      listenSocket(kInvalidSocketHandle) {}

SocketChat::SocketChat(const std::string& serverIp, int serverPort, const std::string& userName)
    : serverIp(serverIp),
      serverPort(serverPort),
      userName(userName.empty() ? "User" : userName),
      connected(false),
      clientSocket(kInvalidSocketHandle),
      hostingServer(false),
      listenSocket(kInvalidSocketHandle) {}

SocketChat::~SocketChat() {
    disconnect();
}

bool SocketChat::isValidIpAddress(const std::string& ipAddress) {
    if (ipAddress == "localhost") {
        return true;
    }

    std::stringstream ss(ipAddress);
    std::string segment;
    int segmentCount = 0;

    while (std::getline(ss, segment, '.')) {
        if (segment.empty() || segment.size() > 3) {
            return false;
        }
        for (char c : segment) {
            if (c < '0' || c > '9') {
                return false;
            }
        }
        int value = std::stoi(segment);
        if (value < 0 || value > 255) {
            return false;
        }
        ++segmentCount;
    }

    return segmentCount == 4 && !ipAddress.empty() && ipAddress.back() != '.';
}

void SocketChat::setError(const std::string& message) {
    std::lock_guard<std::mutex> lock(errorMutex);
    lastError = message;
}

bool SocketChat::tryConnectClient(const std::string& targetIp, int targetPort, int timeoutMs) {
    const std::string resolvedIp = (targetIp == "localhost") ? "127.0.0.1" : targetIp;

    SOCKET sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<u_short>(targetPort));
    if (::inet_pton(AF_INET, resolvedIp.c_str(), &addr.sin_addr) != 1) {
        ::closesocket(sock);
        return false;
    }

    u_long nonBlocking = 1;
    ::ioctlsocket(sock, FIONBIO, &nonBlocking);

    int rc = ::connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    bool ok = false;
    if (rc == 0) {
        ok = true;
    } else if (WSAGetLastError() == WSAEWOULDBLOCK) {
        fd_set writeSet;
        FD_ZERO(&writeSet);
        FD_SET(sock, &writeSet);

        timeval tv{};
        tv.tv_sec = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;

        if (::select(0, nullptr, &writeSet, nullptr, &tv) > 0) {
            int soError = 0;
            int optLen = sizeof(soError);
            if (::getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&soError), &optLen) == 0 && soError == 0) {
                ok = true;
            }
        }
    }

    if (!ok) {
        ::closesocket(sock);
        return false;
    }

    u_long blocking = 0;
    ::ioctlsocket(sock, FIONBIO, &blocking);

    clientSocket.store(static_cast<std::uintptr_t>(sock));
    return true;
}

bool SocketChat::startEmbeddedServer(int port) {
    SOCKET srv = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (srv == INVALID_SOCKET) {
        return false;
    }

    int opt = 1;
    ::setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<u_short>(port));

    if (::bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        ::closesocket(srv);
        return false;
    }

    if (::listen(srv, SOMAXCONN) == SOCKET_ERROR) {
        ::closesocket(srv);
        return false;
    }

    listenSocket.store(static_cast<std::uintptr_t>(srv));
    hostingServer.store(true);
    acceptThread = std::thread(&SocketChat::serverAcceptLoop, this);
    return true;
}

void SocketChat::serverAcceptLoop() {
    while (hostingServer.load()) {
        SOCKET srv = static_cast<SOCKET>(listenSocket.load());
        if (srv == INVALID_SOCKET) {
            break;
        }

        sockaddr_in clientAddr{};
        int addrLen = sizeof(clientAddr);
        SOCKET peer = ::accept(srv, reinterpret_cast<sockaddr*>(&clientAddr), &addrLen);
        if (peer == INVALID_SOCKET) {
            break;
        }

        if (!hostingServer.load()) {
            ::closesocket(peer);
            break;
        }

        const auto peerHandle = static_cast<std::uintptr_t>(peer);
        {
            std::lock_guard<std::mutex> lock(serverClientsMutex);
            serverClients.push_back(peerHandle);
            clientHandlerThreads.emplace_back(&SocketChat::handleServerClient, this, peerHandle);
        }
    }
}

void SocketChat::handleServerClient(std::uintptr_t peerSocket) {
    SOCKET peer = static_cast<SOCKET>(peerSocket);
    std::string pending;
    char chunk[1024];

    while (hostingServer.load()) {
        int received = ::recv(peer, chunk, sizeof(chunk), 0);
        if (received <= 0) {
            break;
        }

        pending.append(chunk, received);
        std::size_t nlPos = std::string::npos;
        while ((nlPos = pending.find('\n')) != std::string::npos) {
            std::string line = pending.substr(0, nlPos + 1);
            pending.erase(0, nlPos + 1);
            if (line.size() > 1) {
                broadcastFromServer(peerSocket, line);
            }
        }
    }

    {
        std::lock_guard<std::mutex> lock(serverClientsMutex);
        serverClients.erase(
            std::remove(serverClients.begin(), serverClients.end(), peerSocket),
            serverClients.end()
        );
    }
    
    ::closesocket(peer);
}

void SocketChat::broadcastFromServer(std::uintptr_t senderSocket, const std::string& line) {
    std::lock_guard<std::mutex> lock(serverClientsMutex);
    for (std::uintptr_t targetHandle : serverClients) {
        if (targetHandle == senderSocket) {
            continue;
        }
        sendAllBytes(static_cast<SOCKET>(targetHandle), line.data(), static_cast<int>(line.size()));
    }
}

void SocketChat::stopEmbeddedServer() {
    if (!hostingServer.exchange(false)) {
        return;
    }

    const std::uintptr_t srvHandle = listenSocket.exchange(kInvalidSocketHandle);
    if (srvHandle != kInvalidSocketHandle) {
        ::closesocket(static_cast<SOCKET>(srvHandle));
    }

    if (acceptThread.joinable()) {
        acceptThread.join();
    }

    std::vector<std::uintptr_t> clientsCopy;
    std::vector<std::thread> threadsToJoin;
    {
        std::lock_guard<std::mutex> lock(serverClientsMutex);
        clientsCopy = serverClients;
        threadsToJoin.swap(clientHandlerThreads);
    }

    
    for (std::uintptr_t handle : clientsCopy) {
        ::shutdown(static_cast<SOCKET>(handle), SD_BOTH);
    }

    for (std::thread& t : threadsToJoin) {
        if (t.joinable()) {
            t.join();
        }
    }

    {
        std::lock_guard<std::mutex> lock(serverClientsMutex);
        serverClients.clear();
    }
}

bool SocketChat::connect() {
    if (connected.load()) {
        return true;
    }

    if (!ensureWinsockInitialized()) {
        setError("Failed to initialize Windows Sockets (Winsock2).");
        return false;
    }

    if (!isValidIpAddress(serverIp)) {
        setError("Invalid host IP address '" + serverIp + "'. Use IPv4 (e.g. 127.0.0.1) or localhost.");
        return false;
    }

    if (serverPort < 1 || serverPort > 65535) {
        setError("Invalid port number. Port must be between 1 and 65535.");
        return false;
    }

    receiveBuffer.clear();
    setError("");

    const bool localTarget = isLocalHostAddress(serverIp);
    const int connectTimeoutMs = localTarget ? 300 : 2000;

    
    if (tryConnectClient(serverIp, serverPort, connectTimeoutMs)) {
        connected.store(true);
        return true;
    }


    if (localTarget) {
        if (startEmbeddedServer(serverPort)) {
            if (tryConnectClient("127.0.0.1", serverPort, 600)) {
                connected.store(true);
                return true;
            }
            stopEmbeddedServer();
        }
    }

    setError("Could not connect to " + serverIp + ":" + std::to_string(serverPort) +
             ". Ensure a server is running on that address and port.");
    return false;
}

bool SocketChat::sendMessage(const std::string& message) {
    if (!connected.load()) {
        setError("Cannot send message: not connected.");
        return false;
    }

    if (message.empty()) {
        setError("Cannot send an empty message.");
        return false;
    }

    std::string framed = message;
    std::replace(framed.begin(), framed.end(), '\r', ' ');
    std::replace(framed.begin(), framed.end(), '\n', ' ');
    framed.push_back('\n');

    std::lock_guard<std::mutex> lock(sendMutex);
    const std::uintptr_t handle = clientSocket.load();
    if (handle == kInvalidSocketHandle ||
        !sendAllBytes(static_cast<SOCKET>(handle), framed.data(), static_cast<int>(framed.size()))) {
        setError("Failed to send message over socket.");
        return false;
    }

    return true;
}

std::string SocketChat::receiveMessage() {
    while (connected.load()) {
        const std::size_t nlPos = receiveBuffer.find('\n');
        if (nlPos != std::string::npos) {
            std::string line = receiveBuffer.substr(0, nlPos);
            receiveBuffer.erase(0, nlPos + 1);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (!line.empty()) {
                return line;
            }
            continue;
        }

        const std::uintptr_t handle = clientSocket.load();
        if (handle == kInvalidSocketHandle) {
            return "";
        }

        char chunk[1024];
        int bytesRead = ::recv(static_cast<SOCKET>(handle), chunk, sizeof(chunk), 0);
        if (bytesRead <= 0) {
            connected.store(false);
            return "";
        }

        receiveBuffer.append(chunk, bytesRead);
    }

    return "";
}

void SocketChat::disconnect() {
    connected.store(false);

    const std::uintptr_t sockHandle = clientSocket.exchange(kInvalidSocketHandle);
    if (sockHandle != kInvalidSocketHandle) {
        SOCKET sock = static_cast<SOCKET>(sockHandle);
        ::shutdown(sock, SD_BOTH);
        ::closesocket(sock);
    }

    stopEmbeddedServer();
}

void SocketChat::setUserName(const std::string& newUserName) {
    userName = newUserName.empty() ? "User" : newUserName;
}

void SocketChat::setConnectionConfig(const std::string& newServerIp, int newServerPort) {
    serverIp = newServerIp;
    serverPort = newServerPort;
}

std::string SocketChat::getLastError() const {
    std::lock_guard<std::mutex> lock(errorMutex);
    return lastError;
}

bool SocketChat::isConnected() const {
    return connected.load();
}
