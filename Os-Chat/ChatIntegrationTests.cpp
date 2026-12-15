#include "../Common/IChatSystem.h"
#include "../SharedMemoryChat/SharedMemoryChat.h"
#include "../SocketChat/SocketChat.h"

#include <chrono>
#include <future>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <type_traits>

namespace {

int testsPassed = 0;
int testsFailed = 0;

void assertTrue(bool condition, const std::string& testName, const std::string& detail = "") {
    if (condition) {
        ++testsPassed;
        std::cout << "[PASS] " << testName << "\n";
    } else {
        ++testsFailed;
        std::cerr << "[FAIL] " << testName;
        if (!detail.empty()) {
            std::cerr << " -> " << detail;
        }
        std::cerr << "\n";
    }
}

void testStandardizedDataTypes() {
    static_assert(std::is_same_v<decltype(std::declval<IChatSystem&>().connect()), bool>,
                  "connect() must return bool");
    static_assert(std::is_same_v<decltype(std::declval<IChatSystem&>().sendMessage(std::string{})), bool>,
                  "sendMessage(const std::string&) must return bool");
    static_assert(std::is_same_v<decltype(std::declval<IChatSystem&>().receiveMessage()), std::string>,
                  "receiveMessage() must return std::string");
    static_assert(std::is_same_v<decltype(std::declval<IChatSystem&>().disconnect()), void>,
                  "disconnect() must return void");

    assertTrue(true, "Standardized IChatSystem signatures & return types (bool / std::string / void)");
}

void testPolymorphicInterface(std::unique_ptr<IChatSystem> chat, int port, const std::string& label) {
    assertTrue(chat != nullptr, label + ": Non-null IChatSystem instance");
    assertTrue(!chat->sendMessage("Before connect"), label + ": Rejects sendMessage() when disconnected");

    chat->setUserName("Tester");
    chat->setConnectionConfig("127.0.0.1", port);

    const bool connectedOk = chat->connect();
    assertTrue(connectedOk, label + ": connect() succeeds", chat->getLastError());

    assertTrue(!chat->sendMessage(""), label + ": Rejects empty message");

    const bool sentOk = chat->sendMessage("Tester: Hello IPC");
    assertTrue(sentOk, label + ": sendMessage() returns true while connected", chat->getLastError());

    chat->disconnect();
    chat->disconnect();
    assertTrue(!chat->isConnected(), label + ": disconnect() is clean and idempotent");
}

void testSocketChatValidationAndTwoPeerExchange() {
    SocketChat invalidIpChat("999.999.1.1", 18081, "Tester");
    assertTrue(!invalidIpChat.connect(), "SocketChat: Rejects invalid IPv4 address");
    assertTrue(!invalidIpChat.getLastError().empty(), "SocketChat: Populates error message on invalid IP");

    SocketChat invalidPortChat("127.0.0.1", 70000, "Tester");
    assertTrue(!invalidPortChat.connect(), "SocketChat: Rejects out-of-range port");

    
    constexpr int testPort = 18089;
    SocketChat peer1("127.0.0.1", testPort, "User1");
    SocketChat peer2("127.0.0.1", testPort, "User2");

    assertTrue(peer1.connect(), "SocketChat (2-Peer): Peer 1 connects", peer1.getLastError());
    assertTrue(peer2.connect(), "SocketChat (2-Peer): Peer 2 connects to Peer 1 host", peer2.getLastError());

    auto recvAtPeer2 = std::async(std::launch::async, [&peer2]() { return peer2.receiveMessage(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(40));

    assertTrue(peer1.sendMessage("User1: Hello from Window 1"), "SocketChat (2-Peer): Peer 1 sends message");
    const auto status1 = recvAtPeer2.wait_for(std::chrono::seconds(2));
    assertTrue(status1 == std::future_status::ready, "SocketChat (2-Peer): Peer 2 receives within timeout");
    if (status1 == std::future_status::ready) {
        const std::string msg = recvAtPeer2.get();
        assertTrue(msg == "User1: Hello from Window 1", "SocketChat (2-Peer): Message payload matches", "Got: " + msg);
    }

    auto recvAtPeer1 = std::async(std::launch::async, [&peer1]() { return peer1.receiveMessage(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(40));

    assertTrue(peer2.sendMessage("User2: Reply from Window 2"), "SocketChat (2-Peer): Peer 2 sends reply");
    const auto status2 = recvAtPeer1.wait_for(std::chrono::seconds(2));
    assertTrue(status2 == std::future_status::ready, "SocketChat (2-Peer): Peer 1 receives reply within timeout");
    if (status2 == std::future_status::ready) {
        const std::string reply = recvAtPeer1.get();
        assertTrue(reply == "User2: Reply from Window 2", "SocketChat (2-Peer): Reply payload matches", "Got: " + reply);
    }

    peer2.disconnect();
    peer1.disconnect();
}

void testSharedMemoryTwoPeerExchange() {
    SharedMemoryChat peer1("User1");
    SharedMemoryChat peer2("User2");

    assertTrue(peer1.connect(), "SharedMemoryChat (2-Peer): Peer 1 attaches", peer1.getLastError());
    assertTrue(peer2.connect(), "SharedMemoryChat (2-Peer): Peer 2 attaches", peer2.getLastError());

    auto recvAtPeer2 = std::async(std::launch::async, [&peer2]() { return peer2.receiveMessage(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    assertTrue(peer1.sendMessage("User1: Shared memory ping"), "SharedMemoryChat (2-Peer): Peer 1 writes message");
    const auto status1 = recvAtPeer2.wait_for(std::chrono::seconds(2));
    assertTrue(status1 == std::future_status::ready, "SharedMemoryChat (2-Peer): Peer 2 reads within timeout");
    if (status1 == std::future_status::ready) {
        const std::string msg = recvAtPeer2.get();
        assertTrue(msg == "User1: Shared memory ping", "SharedMemoryChat (2-Peer): Payload matches", "Got: " + msg);
    }

    auto recvAtPeer1 = std::async(std::launch::async, [&peer1]() { return peer1.receiveMessage(); });
    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    assertTrue(peer2.sendMessage("User2: Shared memory pong"), "SharedMemoryChat (2-Peer): Peer 2 writes reply");
    const auto status2 = recvAtPeer1.wait_for(std::chrono::seconds(2));
    assertTrue(status2 == std::future_status::ready, "SharedMemoryChat (2-Peer): Peer 1 reads reply within timeout");
    if (status2 == std::future_status::ready) {
        const std::string reply = recvAtPeer1.get();
        assertTrue(reply == "User2: Shared memory pong", "SharedMemoryChat (2-Peer): Reply matches", "Got: " + reply);
    }

    peer2.disconnect();
    peer1.disconnect();
}

void testBlockingReceiveUnblocksOnDisconnect(IChatSystem& chat, const std::string& label) {
    assertTrue(chat.connect(), label + " (Thread Test): Connected", chat.getLastError());

    auto receiveFuture = std::async(std::launch::async, [&chat]() {
        return chat.receiveMessage();
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    chat.disconnect();

    const auto status = receiveFuture.wait_for(std::chrono::milliseconds(800));
    assertTrue(status == std::future_status::ready,
               label + " (Thread Test): Blocking receiveMessage() unblocks promptly on disconnect()");
}

} 

int main() {
    std::cout << "=========================================================\n";
    std::cout << "  OS Chat System — Member 5 Integration & Contract Tests \n";
    std::cout << "=========================================================\n\n";

    testStandardizedDataTypes();

    testPolymorphicInterface(std::make_unique<SocketChat>(), 18085, "SocketChat");
    testPolymorphicInterface(std::make_unique<SharedMemoryChat>(), 0, "SharedMemoryChat");

    testSocketChatValidationAndTwoPeerExchange();
    testSharedMemoryTwoPeerExchange();

    {
        SocketChat socketChat("127.0.0.1", 18087, "ConcurrencyTest");
        testBlockingReceiveUnblocksOnDisconnect(socketChat, "SocketChat");
        
        assertTrue(socketChat.connect(), "SocketChat: Reconnects cleanly after disconnect", socketChat.getLastError());
        socketChat.disconnect();

        SharedMemoryChat shmChat("ConcurrencyTest");
        testBlockingReceiveUnblocksOnDisconnect(shmChat, "SharedMemoryChat");
        assertTrue(shmChat.connect(), "SharedMemoryChat: Reconnects cleanly after disconnect", shmChat.getLastError());
        shmChat.disconnect();
    }

    
    {
        const std::string arabicMsg = "User1: \xD8\xA7\xD9\x84\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85 \xD8\xB9\xD9\x84\xD9\x8A\xD9\x83\xD9\x85"; // "User1: السلام عليكم"
        SharedMemoryChat s1("User1"), s2("User2");
        assertTrue(s1.connect() && s2.connect(), "SharedMemoryChat (UTF-8): Both peers connect");
        auto fut = std::async(std::launch::async, [&s2]() { return s2.receiveMessage(); });
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        assertTrue(s1.sendMessage(arabicMsg), "SharedMemoryChat (UTF-8): Sends Arabic text");
        const bool ok = (fut.wait_for(std::chrono::seconds(2)) == std::future_status::ready) && (fut.get() == arabicMsg);
        assertTrue(ok, "SharedMemoryChat (UTF-8): Arabic UTF-8 payload preserved intact");
        s2.disconnect();
        s1.disconnect();
    }

    std::cout << "\n=========================================================\n";
    std::cout << "  Summary: " << testsPassed << " passed, " << testsFailed << " failed\n";
    std::cout << "=========================================================\n";

    return (testsFailed == 0) ? 0 : 1;
}
