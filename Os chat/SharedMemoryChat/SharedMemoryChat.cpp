#include "SharedMemoryChat.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstring>

namespace {

constexpr std::uint32_t kBufferMagic = 0x4F534349u; 
constexpr std::size_t kRingCapacity = 64;
constexpr std::size_t kMaxPayloadBytes = 2048;

const char* const kSharedMemoryName = "Local\\OSChatSystem_SharedMem_v2";
const char* const kBinarySemaphoreName = "Local\\OSChatSystem_Semaphore_v2";

struct SharedMessageSlot {
    std::uint64_t sequence;
    std::uint64_t senderInstanceId;
    char payload[kMaxPayloadBytes];
};

struct SharedChatBuffer {
    std::uint32_t magic;
    std::uint64_t writeSequence;
    SharedMessageSlot slots[kRingCapacity];
};

std::atomic<std::uint64_t> globalInstanceCounter{1};

std::uint64_t generateInstanceId() {
    const std::uint64_t pid = static_cast<std::uint64_t>(::GetCurrentProcessId());
    const std::uint64_t seq = globalInstanceCounter.fetch_add(1);
    return (pid << 32) | (seq & 0xFFFFFFFFu);
}

} 

SharedMemoryChat::SharedMemoryChat()
    : userName("User"),
      connected(false),
      mapHandle(nullptr),
      mappedView(nullptr),
      mutexSemaphore(nullptr),
      stopEvent(::CreateEventA(nullptr, TRUE, FALSE, nullptr)),
      instanceId(generateInstanceId()),
      lastReadSequence(0) {}

SharedMemoryChat::SharedMemoryChat(const std::string& userName)
    : userName(userName.empty() ? "User" : userName),
      connected(false),
      mapHandle(nullptr),
      mappedView(nullptr),
      mutexSemaphore(nullptr),
      stopEvent(::CreateEventA(nullptr, TRUE, FALSE, nullptr)),
      instanceId(generateInstanceId()),
      lastReadSequence(0) {}

SharedMemoryChat::~SharedMemoryChat() {
    disconnect();
    if (stopEvent) {
        ::CloseHandle(static_cast<HANDLE>(stopEvent));
        stopEvent = nullptr;
    }
}

void SharedMemoryChat::setError(const std::string& message) {
    std::lock_guard<std::mutex> lock(errorMutex);
    lastError = message;
}

bool SharedMemoryChat::connect() {
    std::lock_guard<std::mutex> guard(handleMutex);
    if (connected.load()) {
        return true;
    }

    setError("");
    if (!stopEvent) {
        setError("Failed to initialize internal synchronization event.");
        return false;
    }
    ::ResetEvent(static_cast<HANDLE>(stopEvent));

    HANDLE sem = ::CreateSemaphoreA(nullptr, 1, 1, kBinarySemaphoreName);
    if (!sem) {
        setError("Failed to create synchronization semaphore.");
        return false;
    }

    HANDLE mapping = ::CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        nullptr,
        PAGE_READWRITE,
        0,
        static_cast<DWORD>(sizeof(SharedChatBuffer)),
        kSharedMemoryName
    );
    if (!mapping) {
        ::CloseHandle(sem);
        setError("Failed to create or open shared memory segment.");
        return false;
    }

    void* view = ::MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedChatBuffer));
    if (!view) {
        ::CloseHandle(mapping);
        ::CloseHandle(sem);
        setError("Failed to map shared memory into process address space.");
        return false;
    }

    ::WaitForSingleObject(sem, INFINITE);
    auto* buffer = static_cast<SharedChatBuffer*>(view);
    if (buffer->magic != kBufferMagic) {
        std::memset(buffer, 0, sizeof(SharedChatBuffer));
        buffer->magic = kBufferMagic;
        buffer->writeSequence = 0;
    }
    lastReadSequence = buffer->writeSequence;
    ::ReleaseSemaphore(sem, 1, nullptr);

    mutexSemaphore = sem;
    mapHandle = mapping;
    mappedView = view;
    connected.store(true);
    return true;
}

bool SharedMemoryChat::sendMessage(const std::string& message) {
    if (message.empty()) {
        setError("Cannot write an empty message to shared memory.");
        return false;
    }

    std::lock_guard<std::mutex> guard(handleMutex);
    if (!connected.load() || !mappedView || !mutexSemaphore) {
        setError("Cannot send message: shared memory is not attached.");
        return false;
    }

    ::WaitForSingleObject(static_cast<HANDLE>(mutexSemaphore), INFINITE);

    auto* buffer = static_cast<SharedChatBuffer*>(mappedView);
    const std::uint64_t nextSeq = ++buffer->writeSequence;
    SharedMessageSlot& slot = buffer->slots[nextSeq % kRingCapacity];
    slot.sequence = nextSeq;
    slot.senderInstanceId = instanceId;

    std::size_t copyLen = (message.size() < kMaxPayloadBytes - 1)
        ? message.size()
        : (kMaxPayloadBytes - 1);
    
    if (copyLen < message.size()) {
        while (copyLen > 0 && (static_cast<unsigned char>(message[copyLen]) & 0xC0u) == 0x80u) {
            --copyLen;
        }
    }
    std::memcpy(slot.payload, message.data(), copyLen);
    slot.payload[copyLen] = '\0';

    ::ReleaseSemaphore(static_cast<HANDLE>(mutexSemaphore), 1, nullptr);
    return true;
}

std::string SharedMemoryChat::receiveMessage() {
    while (connected.load()) {
        std::string incoming;
        {
            std::lock_guard<std::mutex> guard(handleMutex);
            if (!connected.load() || !mappedView || !mutexSemaphore) {
                return "";
            }

            ::WaitForSingleObject(static_cast<HANDLE>(mutexSemaphore), INFINITE);
            auto* buffer = static_cast<SharedChatBuffer*>(mappedView);

            if (buffer->writeSequence > lastReadSequence) {
                if (buffer->writeSequence - lastReadSequence > kRingCapacity) {
                    lastReadSequence = buffer->writeSequence - kRingCapacity;
                }

                while (lastReadSequence < buffer->writeSequence) {
                    ++lastReadSequence;
                    const SharedMessageSlot& slot = buffer->slots[lastReadSequence % kRingCapacity];
                    if (slot.sequence == lastReadSequence && slot.senderInstanceId != instanceId) {
                        incoming.assign(slot.payload);
                        break;
                    }
                }
            }
            ::ReleaseSemaphore(static_cast<HANDLE>(mutexSemaphore), 1, nullptr);
        }

        if (!incoming.empty()) {
            return incoming;
        }

        const DWORD waitResult = ::WaitForSingleObject(static_cast<HANDLE>(stopEvent), 25);
        if (waitResult == WAIT_OBJECT_0) {
            return "";
        }
    }

    return "";
}

void SharedMemoryChat::disconnect() {
    connected.store(false);
    if (stopEvent) {
        ::SetEvent(static_cast<HANDLE>(stopEvent));
    }

    std::lock_guard<std::mutex> guard(handleMutex);
    if (mappedView) {
        ::UnmapViewOfFile(mappedView);
        mappedView = nullptr;
    }
    if (mapHandle) {
        ::CloseHandle(static_cast<HANDLE>(mapHandle));
        mapHandle = nullptr;
    }
    if (mutexSemaphore) {
        ::CloseHandle(static_cast<HANDLE>(mutexSemaphore));
        mutexSemaphore = nullptr;
    }
}

void SharedMemoryChat::setUserName(const std::string& newUserName) {
    userName = newUserName.empty() ? "User" : newUserName;
}

std::string SharedMemoryChat::getLastError() const {
    std::lock_guard<std::mutex> lock(errorMutex);
    return lastError;
}

bool SharedMemoryChat::isConnected() const {
    return connected.load();
}
