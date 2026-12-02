cmake_minimum_required(VERSION 4.0)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

PROJECT(http-server)

include(FetchContent)

file(GLOB_RECURSE sources src/*.cpp)

add_executable(http-server ${sources})

target_include_directories(http-server PUBLIC include)

FetchContent_Declare(
        MimeTypes
        GIT_REPOSITORY https://github.com/lasselukkari/MimeTypes.git
)

FetchContent_MakeAvailable(MimeTypes)

find_package(Boost REQUIRED)
find_package(ZLIB REQUIRED)
find_package(CLI11 REQUIRED)
find_package(brotli REQUIRED)

target_link_options(http-server PRIVATE
        -static-libstdc++
        -static-libgcc
)

target_link_libraries(http-server PUBLIC
        Boost::boost
        CLI11::CLI11
        MimeTypes
        ZLIB::ZLIB
        brotli::brotli
)
