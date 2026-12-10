#pragma once
#include "Terrain.h"
#include "Terrains.cpp"
#include "PerlinNoise.cpp"
#include <vector>
#include <memory>
#include <iostream>
#include <iomanip>
#include <map>

using namespace std;

class WorldMap {
private:
    int width;
    int height;
    unsigned seed;
    PerlinNoise noise;
    vector<vector<shared_ptr<Terrain>>> terrainGrid;

    map<string, shared_ptr<Terrain>> prototypes;

    void initPrototypes() {
        prototypes["water"]    = make_shared<Water>();
        prototypes["forest"]   = make_shared<Forest>();
        prototypes["mountain"] = make_shared<Mountain>();
        prototypes["desert"]   = make_shared<Desert>();
        prototypes["plain"]    = make_shared<Plain>();
        prototypes["swamp"]    = make_shared<Swamp>();
    }

    shared_ptr<Terrain> classify(double elevation, double moisture) const {
        if (elevation < -0.15) return prototypes.at("water");
        if (elevation > 0.45)  return prototypes.at("mountain");
        if (elevation > 0.25)  return prototypes.at("forest");
        if (moisture < -0.25)  return prototypes.at("desert");
        if (moisture > 0.35)   return prototypes.at("swamp");
        return prototypes.at("plain");
    }

public:
    WorldMap(int width, int height, unsigned seed)
        : width(width), height(height), seed(seed), noise(seed),
          terrainGrid(height, vector<shared_ptr<Terrain>>(width))
    {
        initPrototypes();
    }

    void generate() {
        const double scale = 0.08;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                double elevation = noise.octaveNoise(x, y, 5, 0.5, scale);
                double moisture  = noise.octaveNoise(x + 1000, y + 1000, 4, 0.55, scale);
                terrainGrid[y][x] = classify(elevation, moisture);
            }
        }
    }

    void draw() const {
        cout << "\n=== Карта мира " << width << "x" << height
             << " (seed=" << seed << ") ===\n\n";
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                cout << terrainGrid[y][x]->getSymbol();
            }
            cout << '\n';
        }
    }

    void printLegend() const {
        cout << "\n=== Легенда ===\n";
        map<char, string> seen;
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x) {
                auto t = terrainGrid[y][x];
                seen[t->getSymbol()] = t->getName();
            }
        for (auto& p : seen)
            cout << "  " << p.first << " — " << p.second << '\n';
    }

    void printStatistics() const {
        map<string, int> stats;
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x)
                stats[terrainGrid[y][x]->getName()]++;

        int total = width * height;
        cout << "\n=== Статистика ландшафтов ===\n";
        for (auto& p : stats) {
            double percent = 100.0 * p.second / total;
            cout << "  " << left << setw(10) << p.first
                 << ": " << setw(5) << p.second
                 << " (" << fixed << setprecision(1)
                 << percent << "%)\n";
        }
    }

    int getWidth()  const { return width; }
    int getHeight() const { return height; }
    unsigned getSeed() const { return seed; }
};
