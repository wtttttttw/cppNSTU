#pragma once
#include <string>
using namespace std;

class MyArray {
private:
    string* data;
    int size;
    int capacity;

public:
    MyArray();
    ~MyArray();

    MyArray(const MyArray&) = delete;
    MyArray& operator=(const MyArray&) = delete;

    void create();
    void push_back(string val);
    void insert_at(int index, string val);
    void remove_at(int index);
    string get(int index) const;
    void set(int index, string val);
    int length() const;

    void swap(MyArray& other);

    bool saveToFile(const string& fileName) const;
    bool loadFromFile(const string& fileName);
    bool saveBinary(const string& fileName) const;
    bool loadBinary(const string& fileName);
};
