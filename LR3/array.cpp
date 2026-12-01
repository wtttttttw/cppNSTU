#include "array.h"
#include <fstream>
#include <cstdint>
#include <utility>

MyArray::MyArray() : data(nullptr), size(0), capacity(0) {}

MyArray::~MyArray() { if (data != nullptr) delete[] data; }

void MyArray::create() {
    if (data != nullptr) delete[] data;
    capacity = 4;
    data = new string[capacity];
    size = 0;
}

void MyArray::push_back(string val) {
    if (data == nullptr) create();
    if (size == capacity) {
        capacity *= 2;
        string* newData = new string[capacity];
        for (int i = 0; i < size; i++) newData[i] = data[i];
        delete[] data;
        data = newData;
    }
    data[size++] = val;
}

void MyArray::insert_at(int index, string val) {
    if (index < 0 || index > size) return;
    int oldSize = size;
    push_back("");
    if (size != oldSize + 1) return;
    for (int i = size - 1; i > index; i--) data[i] = data[i - 1];
    data[index] = val;
}

void MyArray::remove_at(int index) {
    if (index < 0 || index >= size) return;
    for (int i = index; i < size - 1; i++) data[i] = data[i + 1];
    size--;
}

string MyArray::get(int index) const {
    if (index < 0 || index >= size) return "ERROR: Index out of bounds";
    return data[index];
}

void MyArray::set(int index, string val) {
    if (index >= 0 && index < size) data[index] = val;
}

int MyArray::length() const { return size; }

void MyArray::swap(MyArray& other) {
    std::swap(data, other.data);
    std::swap(size, other.size);
    std::swap(capacity, other.capacity);
}

bool MyArray::saveToFile(const string& fileName) const {
    ofstream out(fileName);
    if (!out) return false;
    out << "A\n";
    for (int i = 0; i < size; ++i) out << data[i] << "\n";
    return true;
}

bool MyArray::loadFromFile(const string& fileName) {
    ifstream in(fileName);
    if (!in) return false;
    string type;
    if (!getline(in, type) || type != "A") return false;
    MyArray loaded;
    loaded.create();
    string line;
    while (getline(in, line)) loaded.push_back(line);
    swap(loaded);
    return true;
}

bool MyArray::saveBinary(const string& fileName) const {
    ofstream out(fileName, ios::binary);
    if (!out) return false;
    out.write("A", 1);
    uint32_t count = static_cast<uint32_t>(size);
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (int i = 0; i < size; ++i) {
        uint32_t len = static_cast<uint32_t>(data[i].size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        out.write(data[i].data(), len);
    }
    return true;
}

bool MyArray::loadBinary(const string& fileName) {
    ifstream in(fileName, ios::binary);
    if (!in) return false;
    char type = 0;
    if (!in.read(&type, 1) || type != 'A') return false;
    uint32_t count = 0;
    if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    MyArray loaded;
    loaded.create();
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t len = 0;
        if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
        string s(len, '\0');
        if (len > 0 && !in.read(&s[0], len)) return false;
        loaded.push_back(s);
    }
    swap(loaded);
    return true;
}
