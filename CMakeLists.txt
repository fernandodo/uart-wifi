cmake_minimum_required(VERSION 3.16)
project(uart-wifi-bridge)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

file(GLOB SOURCES "src/*.cpp")
file(GLOB HEADERS "include/*.h")

include_directories(include)

add_executable(uart-wifi-bridge ${SOURCES} ${HEADERS})

target_link_libraries(uart-wifi-bridge
    Threads::Threads
)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")