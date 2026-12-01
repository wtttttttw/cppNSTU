#pragma once
#include <string>
#include "array.h"
#include "linkedList.h"

using namespace std;

class Chaintable {
private:
    MyArray table;
    ForwardList** buckets;
    int capacity;
    int hashFunc(const string& key) const;
    Chaintable(const Chaintable&) = delete;
    Chaintable& operator=(const Chaintable&) = delete;
    
public:
    Chaintable(int cap = 10);
    ~Chaintable();

    void insert(const string& key, const string& value);
    string get(const string& key);
    int getSize();
    void remove(const string& key);
    void print();

    void swap(Chaintable& other);

    bool saveToFile(const string& fileName) const;
    bool loadFromFile(const string& fileName);
    bool saveBinary(const string& fileName) const;
    bool loadBinary(const string& fileName);
};
