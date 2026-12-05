cmake_minimum_required(VERSION 3.20)

project(qtApp)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets Network)

add_executable(qtApp 
client/main.cpp
server/server.cpp
client/client.cpp)

target_link_libraries(qtApp PRIVATE Qt5::Widgets Qt5::Network)