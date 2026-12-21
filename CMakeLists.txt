cmake_minimum_required(VERSION 3.16)
project(cpp-practice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Чтобы CMake генерировал compile_commands.json для clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(cpp-practice
    src/main.cpp
    src/Common.cpp
    src/PeerManager.cpp
    src/TcpClient.cpp
    src/TcpServer.cpp
    src/UdpSocket.cpp
)

target_include_directories(cpp-practice PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(WIN32)
    target_link_libraries(cpp-practice PRIVATE ws2_32)
endif()

if(MINGW)
    # std::print / std::println need libstdc++exp with MinGW GCC.
    target_link_libraries(cpp-practice PRIVATE stdc++exp)
endif()
