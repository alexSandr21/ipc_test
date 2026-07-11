cmake_minimum_required(VERSION 3.16)

project(IPCTest VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_executable(IPCTest ${SOURCES})

target_compile_options(IPCTest PRIVATE
    $<$<CONFIG:Debug>:-g3 -O0>
)

target_compile_options(IPCTest PRIVATE
    $<$<CONFIG:Release>:-O3>
)

target_include_directories(IPCTest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(IPCTest PRIVATE rt)

find_package(Threads REQUIRED)

target_link_libraries(IPCTest PRIVATE Threads::Threads)
