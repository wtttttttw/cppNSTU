cmake_minimum_required(VERSION 3.14)
project(DataStructures LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR})

set(COMMON_SOURCES
    array.cpp
    linkedList.cpp
    doublyList.cpp
    stack.cpp
    Queue.cpp
    Rbtree.cpp
    Chaintable.cpp
    Cuckootable.cpp
)

add_executable(main main.cpp ${COMMON_SOURCES})

add_executable(test_boost tests/tests_boost.cpp ${COMMON_SOURCES})
target_link_libraries(test_boost pthread)

find_package(GTest QUIET)
if(GTest_FOUND)
    add_executable(test_google tests/tests_google.cpp ${COMMON_SOURCES})
    target_link_libraries(test_google GTest::GTest GTest::Main pthread)
endif()

find_package(Catch2 3 QUIET)
if(Catch2_FOUND)
    add_executable(test_catch tests/tests_catch.cpp ${COMMON_SOURCES})
    target_link_libraries(test_catch Catch2::Catch2WithMain)
endif()

find_package(benchmark QUIET)
if(benchmark_FOUND)
    add_executable(benchmark benchmark.cpp ${COMMON_SOURCES})
    target_link_libraries(benchmark benchmark::benchmark pthread)
    target_compile_options(benchmark PRIVATE -O3)
endif()
