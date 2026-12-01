#include "stack.h"
#include <fstream>
#include <cstdint>
#include <utility>

MyStack::MyStack() : data(nullptr), size(0), capacity(0) {}

MyStack::~MyStack() { if (data) delete[] data; }

void MyStack::create() {
    if (data) delete[] data;
    capacity = 4;
    data = new string[capacity];
    size = 0;
}

void MyStack::push(const string& val) {
    if (!data) create();
    if (size == capacity) {
        capacity *= 2;
        string* newData = new string[capacity];
        for (int i = 0; i < size; i++) newData[i] = data[i];
        delete[] data;
        data = newData;
    }
    data[size++] = val;
}

string MyStack::pop() {
    if (size == 0) return "";
    return data[--size];
}

string MyStack::peek() const {
    if (size == 0) return "";
    return data[size - 1];
}

void MyStack::print() const {
    if (size == 0) { cout << "-> EMPTY" << endl; return; }
    cout << "-> ";
    for (int i = size - 1; i >= 0; i--) cout << data[i] << " ";
    cout << endl;
}

void MyStack::swap(MyStack& other) {
    std::swap(data, other.data);
    std::swap(size, other.size);
    std::swap(capacity, other.capacity);
}

// ---------- Текстовый формат ----------
bool MyStack::saveToFile(const string& fileName) const {
    ofstream out(fileName);
    if (!out) return false;
    out << "S\n";
    for (int i = 0; i < size; ++i) out << data[i] << "\n";
    return true;
}

bool MyStack::loadFromFile(const string& fileName) {
    ifstream in(fileName);
    if (!in) return false;
    string type;
    if (!getline(in, type) || type != "S") return false;
    MyStack loaded;
    loaded.create();
    string value;
    while (getline(in, value)) {
        if (!value.empty()) loaded.push(value);
    }
    swap(loaded);
    return true;
}

// ---------- Бинарный формат ----------
bool MyStack::saveBinary(const string& fileName) const {
    ofstream out(fileName, ios::binary);
    if (!out) return false;
    out.write("S", 1);
    uint32_t count = static_cast<uint32_t>(size);
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (int i = 0; i < size; ++i) {
        uint32_t len = static_cast<uint32_t>(data[i].size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        out.write(data[i].data(), len);
    }
    return true;
}

bool MyStack::loadBinary(const string& fileName) {
    ifstream in(fileName, ios::binary);
    if (!in) return false;
    char type = 0;
    if (!in.read(&type, 1) || type != 'S') return false;
    uint32_t count = 0;
    if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    MyStack loaded;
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
