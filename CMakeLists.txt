cmake_minimum_required(VERSION 3.31)
project(echo_server)

set(CMAKE_CXX_
        STANDARD 20)
set(PORT "8080")
add_executable(echo_server echo_server.cpp)
add_executable(echo_client echo_client.cpp)

if(WIN32)
    target_link_libraries(echo_server PRIVATE ws2_32 mswsock)
    target_link_libraries(echo_client PRIVATE ws2_32 mswsock)
endif()