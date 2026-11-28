cmake_minimum_required(VERSION 4.0)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

PROJECT(http-server)

file(GLOB_RECURSE sources src/*.cpp)

add_executable(http-server ${sources})

target_include_directories(http-server PUBLIC include)

find_package(Boost REQUIRED)

target_link_libraries(http-server PUBLIC
        Boost::boost
)
