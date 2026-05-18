cmake_minimum_required(VERSION 3.8)
project(MeetingServer)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (MSVC)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

include_directories(src)
include_directories(src/common)
include_directories(src/gateway)
include_directories(src/modules)
include_directories(src/dao)
include_directories(src/security)
include_directories(src/signaling)
include_directories(src/media)
include_directories(src/infra)

file(GLOB_RECURSE SERVER_SOURCES src/*.cpp)

add_executable(meeting_server ${SERVER_SOURCES})

if (UNIX)
    target_link_libraries(meeting_server pthread)
endif()
