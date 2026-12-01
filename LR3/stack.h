#pragma once
#include <string>
#include <iostream>
using namespace std;

class MyStack {
private:
    string* data;
    int size;
    int capacity;
public:
    MyStack();
    ~MyStack();

    MyStack(const MyStack&) = delete;
    MyStack& operator=(const MyStack&) = delete;

    void create();
    void push(const string& val);
    string pop();
    string peek() const;
    bool empty() const { return size == 0; }
    int getSize() const { return size; }
    void print() const;
    void swap(MyStack& other);
    bool saveToFile(const string& fileName) const;
    bool loadFromFile(const string& fileName);
    bool saveBinary(const string& fileName) const;
    bool loadBinary(const string& fileName);
};
