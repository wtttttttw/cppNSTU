#pragma once
#include <string>
#include <memory>

using namespace std;

// Абстрактный базовый класс ландшафта
class Terrain {
protected:
    string name;
    char symbol;
    int color;
    bool water;

public:
    Terrain(const string& name, char symbol, int color, bool water = false)
        : name(name), symbol(symbol), color(color), water(water) {}

    virtual ~Terrain() = default;

    virtual char getSymbol() const { return symbol; }
    virtual string getName() const { return name; }
    virtual int getColor() const { return color; }
    virtual bool isWater() const { return water; }

    virtual string getDescription() const {
        return name;
    }
};
