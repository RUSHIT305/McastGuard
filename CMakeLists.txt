cmake_minimum_required(VERSION 3.20)

project(McastGuard VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(mcastguard
    src/reorder_engine.cpp
    src/feed_arbiter.cpp
)

target_include_directories(mcastguard
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(mcastguard_tests
    tests/engine_tests.cpp
)

target_link_libraries(mcastguard_tests
    PRIVATE
        mcastguard
)

add_executable(mcastguard_demo
    src/demo.cpp
)

target_link_libraries(mcastguard_demo
    PRIVATE
        mcastguard
)

enable_testing()

add_test(
    NAME mcastguard_tests
    COMMAND mcastguard_tests
)
