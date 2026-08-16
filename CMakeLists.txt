cmake_minimum_required(VERSION 3.10)
project(getfile)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)

find_package(CURL REQUIRED)

add_executable(getfile
    src/main.cpp
    src/download.cpp
)

target_link_libraries(getfile PRIVATE CURL::libcurl)