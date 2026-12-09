#pragma once
#include "Terrain.h"

// Вода (море/океан)
class Water : public Terrain {
public:
    Water() : Terrain("Море", '~', 9, true) {}
    string getDescription() const override {
        return "Водная поверхность (море/океан)";
    }
};

// Лес
class Forest : public Terrain {
public:
    Forest() : Terrain("Лес", '#', 2, false) {}
    string getDescription() const override {
        return "Лесной массив";
    }
};

// Горы
class Mountain : public Terrain {
public:
    Mountain() : Terrain("Горы", '^', 8, false) {}
    string getDescription() const override {
        return "Горная местность";
    }
};

// Пустыня
class Desert : public Terrain {
public:
    Desert() : Terrain("Пустыня", '.', 6, false) {}
    string getDescription() const override {
        return "Пустыня";
    }
};

// Равнина
class Plain : public Terrain {
public:
    Plain() : Terrain("Равнина", '-', 7, false) {}
    string getDescription() const override {
        return "Равнинная местность";
    }
};

// Болото
class Swamp : public Terrain {
public:
    Swamp() : Terrain("Болото", '%', 3, true) {}
    string getDescription() const override {
        return "Заболоченная местность";
    }
};
