#ifndef SOCKETCHAT_H
#define SOCKETCHAT_H

#include "../Common/IChatSystem.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class SocketChat : public IChatSystem {
public:
    SocketChat();
    SocketChat(const std::string& serverIp, int serverPort, const std::string& userName = "User");
    ~SocketChat() override;

    
    bool connect() override;
    bool sendMessage(const std::string& message) override;
    std::string receiveMessage() override;
    void disconnect() override;

    
    void setUserName(const std::string& userName) override;
    void setConnectionConfig(const std::string& serverIp, int serverPort) override;
    std::string getLastError() const override;
    bool isConnected() const override;

    static bool isValidIpAddress(const std::string& ipAddress);

private:
    bool tryConnectClient(const std::string& targetIp, int targetPort, int timeoutMs);
    bool startEmbeddedServer(int port);
    void serverAcceptLoop();
    void handleServerClient(std::uintptr_t peerSocket);
    void broadcastFromServer(std::uintptr_t senderSocket, const std::string& line);
    void stopEmbeddedServer();
    void setError(const std::string& message);

    std::string serverIp;
    int serverPort;
    std::string userName;
    std::string lastError;

    std::atomic<bool> connected;
    std::atomic<std::uintptr_t> clientSocket;
    std::string receiveBuffer; 

    
    std::atomic<bool> hostingServer;
    std::atomic<std::uintptr_t> listenSocket;
    std::thread acceptThread;
    std::mutex serverClientsMutex;
    std::vector<std::uintptr_t> serverClients;
    std::vector<std::thread> clientHandlerThreads;

    mutable std::mutex errorMutex;
    std::mutex sendMutex;
};

#endif 
