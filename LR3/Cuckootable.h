#pragma once
#include <string>
#include "array.h"
using namespace std;

class Cuckootable {
private:
    MyArray table1;
    MyArray table2;
    int capacity;
    int maxKicks;
    int hash1(const string& key) const;
    int hash2(const string& key) const;
    bool insertInternal(const string& key, const string& value);
    void rehash();
public:
    Cuckootable(int cap = 10);
    ~Cuckootable();
    void insert(const string& key, const string& value);
    string get(const string& key) const;
    void remove(const string& key);
    void print() const;
    void swap(Cuckootable& other);
    bool saveToFile(const string& fileName) const;
    bool loadFromFile(const string& fileName);
    bool saveBinary(const string& fileName) const;
    bool loadBinary(const string& fileName);
};
