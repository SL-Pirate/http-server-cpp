cmake_minimum_required(VERSION 4.0)

PROJECT(http-server)

file(GLOB_RECURSE sources src/*.cpp)


add_executable(http-server ${sources})

target_include_directories(http-server PUBLIC include)

find_package(asio REQUIRED)

target_link_libraries(http-server PUBLIC 
    asio::asio
)
