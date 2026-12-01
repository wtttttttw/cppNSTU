#pragma once
#include <string>
using namespace std;

class MyQueue {
private:
    string* data;
    int head;
    int tail;
    int capacity;

public:
    MyQueue();
    ~MyQueue();

    MyQueue(const MyQueue&) = delete;
    MyQueue& operator=(const MyQueue&) = delete;

    void create();
    void push(string val);
    string pop();
    string peek();
    void print() const;

    void swap(MyQueue& other);

    bool saveToFile(const string& fileName) const;
    bool loadFromFile(const string& fileName);
    bool saveBinary(const string& fileName) const;
    bool loadBinary(const string& fileName);
};
