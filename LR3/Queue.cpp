#include "Queue.h"
#include <fstream>
#include <cstdint>
#include <iostream>
#include <utility>

MyQueue::MyQueue() : data(nullptr), head(0), tail(0), capacity(0) {}
MyQueue::~MyQueue() { if (data) delete[] data; }

void MyQueue::create() {
    if (data) delete[] data;
    capacity = 4;
    data = new string[capacity];
    head = 0; tail = 0;
}

void MyQueue::push(string val) {
    if (!data) create();
    if (tail == capacity) {
        capacity *= 2;
        string* newData = new string[capacity];
        int newHead = 0;
        for (int i = head; i < tail; i++) newData[newHead++] = data[i];
        delete[] data;
        data = newData;
        tail = newHead;
        head = 0;
    }
    data[tail++] = val;
}

string MyQueue::pop() {
    if (head == tail) return "EMPTY";
    return data[head++];
}

string MyQueue::peek() {
    if (head == tail) return "EMPTY";
    return data[head];
}

void MyQueue::print() const {
    if (head == tail) {
        cout << "-> EMPTY" << endl;
        return;
    }
    cout << "-> ";
    for (int i = head; i < tail; i++) {
        cout << data[i] << " ";
    }
    cout << endl;
}

void MyQueue::swap(MyQueue& other) {
    std::swap(data, other.data);
    std::swap(head, other.head);
    std::swap(tail, other.tail);
    std::swap(capacity, other.capacity);
}

bool MyQueue::saveToFile(const string& fileName) const {
    ofstream out(fileName);
    if (!out) return false;
    out << "Q\n";
    for (int i = head; i < tail; ++i) out << data[i] << "\n";
    return true;
}

bool MyQueue::loadFromFile(const string& fileName) {
    ifstream in(fileName);
    if (!in) return false;
    string type;
    if (!getline(in, type) || type != "Q") return false;
    MyQueue loaded;
    loaded.create();
    string line;
    while (getline(in, line)) loaded.push(line);
    swap(loaded);
    return true;
}

bool MyQueue::saveBinary(const string& fileName) const {
    ofstream out(fileName, ios::binary);
    if (!out) return false;
    out.write("Q", 1);
    uint32_t count = static_cast<uint32_t>(tail - head);
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (int i = head; i < tail; ++i) {
        uint32_t len = static_cast<uint32_t>(data[i].size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        out.write(data[i].data(), len);
    }
    return true;
}

bool MyQueue::loadBinary(const string& fileName) {
    ifstream in(fileName, ios::binary);
    if (!in) return false;
    char type = 0;
    if (!in.read(&type, 1) || type != 'Q') return false;
    uint32_t count = 0;
    if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    MyQueue loaded;
    loaded.create();
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t len = 0;
        if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
        string s(len, '\0');
        if (len > 0 && !in.read(&s[0], len)) return false;
        loaded.push(s);
    }
    swap(loaded);
    return true;
}
