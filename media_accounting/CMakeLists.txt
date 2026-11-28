cmake_minimum_required(VERSION 3.16)
project(MediaAccounting LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8 /EHsc)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)

set(SOURCES
    src/main.cpp
    src/errors.cpp
    src/record.cpp
    src/binary_io.cpp
    src/auth.cpp
    src/processor.cpp
    src/menu.cpp
)

add_executable(media_accounting ${SOURCES})

# На Windows может понадобиться дополнительная линковка, но для STL достаточно
if(WIN32)
    # ничего специального
endif()

message(STATUS "Build MediaAccounting (учёт носителей конфиденциальной информации)")
