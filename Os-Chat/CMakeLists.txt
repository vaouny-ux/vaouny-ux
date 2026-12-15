cmake_minimum_required(VERSION 3.16)

project(OS_Chat_System VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt 6 automatic MOC / UIC / RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Threads REQUIRED)

# Common chat backends (implementing Common/IChatSystem.h; swap with Members 1-4 files if needed)
set(CHAT_BACKEND_SOURCES
    Common/IChatSystem.h
    SocketChat/SocketChat.h
    SocketChat/SocketChat.cpp
    SharedMemoryChat/SharedMemoryChat.h
    SharedMemoryChat/SharedMemoryChat.cpp
)

# ---------------------------------------------------------
# Target 1: Unified Qt 6 GUI Application
# ---------------------------------------------------------
set(GUI_SOURCES
    GUI/main.cpp
    GUI/MainWindow.h
    GUI/MainWindow.cpp
    GUI/ChatWorker.h
    GUI/ChatWorker.cpp
    GUI/MessageBubbleWidget.h
    GUI/MessageBubbleWidget.cpp
)

add_executable(OSChatGUI WIN32
    ${CHAT_BACKEND_SOURCES}
    ${GUI_SOURCES}
)

target_include_directories(OSChatGUI PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Common
    ${CMAKE_CURRENT_SOURCE_DIR}/SocketChat
    ${CMAKE_CURRENT_SOURCE_DIR}/SharedMemoryChat
    ${CMAKE_CURRENT_SOURCE_DIR}/GUI
)

target_link_libraries(OSChatGUI PRIVATE
    Qt6::Widgets
    Threads::Threads
)

# Pre-link Winsock2 on Windows so Members 1 & 2 socket code compiles with zero CMake edits
if(WIN32)
    target_link_libraries(OSChatGUI PRIVATE ws2_32)
endif()

# ---------------------------------------------------------
# Target 2: Integration & Interface Contract Test Suite
# ---------------------------------------------------------
enable_testing()

add_executable(OSChatTests
    ${CHAT_BACKEND_SOURCES}
    Tests/ChatIntegrationTests.cpp
)

target_include_directories(OSChatTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Common
    ${CMAKE_CURRENT_SOURCE_DIR}/SocketChat
    ${CMAKE_CURRENT_SOURCE_DIR}/SharedMemoryChat
)

target_link_libraries(OSChatTests PRIVATE
    Threads::Threads
)

if(WIN32)
    target_link_libraries(OSChatTests PRIVATE ws2_32)
endif()

add_test(NAME ChatIntegrationTests COMMAND OSChatTests)
