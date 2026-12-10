#pragma once
#include "WorldMap.cpp"
#include <random>
#include <memory>

using namespace std;

class MapGenerator {
private:
    mt19937 rng;

    MapGenerator() : rng(random_device{}()) {}

public:
    MapGenerator(const MapGenerator&) = delete;
    MapGenerator& operator=(const MapGenerator&) = delete;

    static MapGenerator& getInstance() {
        static MapGenerator instance;
        return instance;
    }

    unsigned randomSeed() {
        return rng();
    }

    unique_ptr<WorldMap> createMap(int width, int height, unsigned seed) {
        auto map = make_unique<WorldMap>(width, height, seed);
        map->generate();
        return map;
    }

    unique_ptr<WorldMap> createRandomMap(int width, int height) {
        return createMap(width, height, randomSeed());
    }
};
