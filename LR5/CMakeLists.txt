cmake_minimum_required(VERSION 3.10)
project(LR5_PerlinMap CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(perlin_map
    main.cpp
    WorldMap.cpp
    MapGenerator.cpp
    PerlinNoise.cpp
    Terrain.h
    Terrains.cpp
)
