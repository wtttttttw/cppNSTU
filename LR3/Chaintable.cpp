#include "Chaintable.h"
#include <iostream>
#include <fstream>
#include <cstdint>
#include <vector>
#include <utility>

Chaintable::Chaintable(int cap) {
    capacity = cap;
    table.create();
    buckets = new ForwardList*[capacity];
    for (int i = 0; i < capacity; i++) {
        buckets[i] = new ForwardList();
        table.push_back("Bucket_" + to_string(i));
    }
}

Chaintable::~Chaintable() {
    for (int i = 0; i < capacity; i++) delete buckets[i];
    delete[] buckets;
}

void Chaintable::swap(Chaintable& other) {
    std::swap(buckets, other.buckets);
    std::swap(capacity, other.capacity);
    table.swap(other.table);
}

int Chaintable::hashFunc(const string& key) const {
    int hash = 0;
    for (size_t i = 0; i < key.length(); i++) {
        hash = (hash * 31 + key[i]) % capacity;
    }
    return hash;
}

int Chaintable::getSize() {
    int count = 0;
    for (int i = 0; i < capacity; i++) {
        ForwardList& list = *buckets[i];
        ForwardList temp;
        int n = 0;
        while (true) {
            string first = list.get_first();
            if (first == "EMPTY") break;
            list.pop_front();
            temp.push_front(first);
            n++;
        }
        while (true) {
            string first = temp.get_first();
            if (first == "EMPTY") break;
            temp.pop_front();
            list.push_front(first);
        }
        count += n;
    }
    return count;
}

void Chaintable::insert(const string& key, const string& value) {
    int index = hashFunc(key);
    ForwardList& list = *buckets[index];
    ForwardList temp;
    bool found = false;
    while (true) {
        string first = list.get_first();
        if (first == "EMPTY") break;
        list.pop_front();
        string prefix = key + ":";
        if (first.substr(0, prefix.length()) == prefix) {
            temp.push_front(first + "," + value);
            found = true;
        } else {
            temp.push_front(first);
        }
    }
    if (!found) temp.push_front(key + ":" + value);
    while (true) {
        string first = temp.get_first();
        if (first == "EMPTY") break;
        temp.pop_front();
        list.push_front(first);
    }
}

string Chaintable::get(const string& key) {
    int index = hashFunc(key);
    ForwardList& list = *buckets[index];
    ForwardList temp;
    string result = "NOT_FOUND";
    string prefix = key + ":";
    while (true) {
        string first = list.get_first();
        if (first == "EMPTY") break;
        list.pop_front();
        temp.push_front(first);
        if (first.substr(0, prefix.length()) == prefix) {
            result = first.substr(prefix.length());
            break;
        }
    }
    while (true) {
        string first = temp.get_first();
        if (first == "EMPTY") break;
        temp.pop_front();
        list.push_front(first);
    }
    return result;
}

void Chaintable::remove(const string& key) {
    int index = hashFunc(key);
    ForwardList& list = *buckets[index];
    ForwardList temp;
    string prefix = key + ":";
    while (true) {
        string first = list.get_first();
        if (first == "EMPTY") break;
        list.pop_front();
        if (first.substr(0, prefix.length()) != prefix) {
            temp.push_front(first);
        }
    }
    while (true) {
        string first = temp.get_first();
        if (first == "EMPTY") break;
        temp.pop_front();
        list.push_front(first);
    }
}

void Chaintable::print() {
    cout << "--- Hash Table (Chaining) ---" << endl;
    for (int i = 0; i < capacity; i++) {
        cout << table.get(i) << ": ";
        buckets[i]->print();
    }
}

bool Chaintable::saveToFile(const string& fileName) const {
    ofstream out(fileName);
    if (!out) return false;
    out << "H\n";
    for (int i = 0; i < capacity; i++) {
        ForwardList& list = *buckets[i];
        ForwardList temp;
        while (true) {
            string first = list.get_first();
            if (first == "EMPTY") break;
            list.pop_front();
            temp.push_front(first);
            size_t pos = first.find(':');
            if (pos != string::npos) {
                out << first.substr(0, pos) << " " << first.substr(pos + 1) << "\n";
            }
        }
        while (true) {
            string first = temp.get_first();
            if (first == "EMPTY") break;
            temp.pop_front();
            list.push_front(first);
        }
    }
    return true;
}

bool Chaintable::loadFromFile(const string& fileName) {
    ifstream in(fileName);
    if (!in) return false;
    string type;
    if (!getline(in, type) || type != "H") return false;
    Chaintable loaded(capacity);
    string key, value;
    while (in >> key >> value) loaded.insert(key, value);
    swap(loaded);
    return true;
}

bool Chaintable::saveBinary(const string& fileName) const {
    ofstream out(fileName, ios::binary);
    if (!out) return false;
    out.write("H", 1);
    vector<pair<string,string>> items;
    for (int i = 0; i < capacity; i++) {
        ForwardList& list = *buckets[i];
        ForwardList temp;
        while (true) {
            string first = list.get_first();
            if (first == "EMPTY") break;
            list.pop_front();
            temp.push_front(first);
            size_t pos = first.find(':');
            if (pos != string::npos) {
                items.emplace_back(first.substr(0, pos), first.substr(pos + 1));
            }
        }
        while (true) {
            string first = temp.get_first();
            if (first == "EMPTY") break;
            temp.pop_front();
            list.push_front(first);
        }
    }
    uint32_t count = static_cast<uint32_t>(items.size());
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (auto& pr : items) {
        uint32_t len = static_cast<uint32_t>(pr.first.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        out.write(pr.first.data(), len);
        len = static_cast<uint32_t>(pr.second.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        out.write(pr.second.data(), len);
    }
    return true;
}

bool Chaintable::loadBinary(const string& fileName) {
    ifstream in(fileName, ios::binary);
    if (!in) return false;
    char type = 0;
    if (!in.read(&type, 1) || type != 'H') return false;
    uint32_t count = 0;
    if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    Chaintable loaded(capacity);
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t len = 0;
        if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
        string k(len, '\0');
        if (len > 0 && !in.read(&k[0], len)) return false;
        if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
        string v(len, '\0');
        if (len > 0 && !in.read(&v[0], len)) return false;
        loaded.insert(k, v);
    }
    swap(loaded);
    return true;
}
