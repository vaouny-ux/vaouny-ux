#ifndef SHAREDMEMORYCHAT_H
#define SHAREDMEMORYCHAT_H
#include "../Common/IChatSystem.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>


class SharedMemoryChat : public IChatSystem {
public:
    SharedMemoryChat();
    explicit SharedMemoryChat(const std::string& userName);
    ~SharedMemoryChat() override;


    bool connect() override;
    bool sendMessage(const std::string& message) override;
    std::string receiveMessage() override;
    void disconnect() override;

    
    void setUserName(const std::string& userName) override;
    std::string getLastError() const override;
    bool isConnected() const override;

private:
    void setError(const std::string& message);

    std::string userName;
    std::string lastError;
    std::atomic<bool> connected;

    void* mapHandle;
    void* mappedView;
    void* mutexSemaphore;
    void* stopEvent; 

    std::uint64_t instanceId;
    std::uint64_t lastReadSequence;

    mutable std::mutex errorMutex;
    std::mutex handleMutex;
};

#endif 
