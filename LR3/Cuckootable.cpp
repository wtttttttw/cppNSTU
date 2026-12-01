#include "Cuckootable.h"
#include <iostream>
#include <fstream>
#include <cstdint>
using namespace std;

Cuckootable::Cuckootable(int cap) : capacity(cap < 8 ? 8 : cap), maxKicks(500) {
    table1.create();
    table2.create();
    for (int i = 0; i < capacity; ++i) {
        table1.push_back("");
        table2.push_back("");
    }
}

Cuckootable::~Cuckootable() {}

int Cuckootable::hash1(const string& key) const {
    unsigned long h = 5381;
    for (size_t i = 0; i < key.size(); ++i) {
        h = ((h << 5) + h) + static_cast<unsigned char>(key[i]);
    }
    return static_cast<int>(h % static_cast<unsigned long>(capacity));
}

int Cuckootable::hash2(const string& key) const {
    unsigned long h = 0;
    for (size_t i = 0; i < key.size(); ++i) {
        h = (h * 131 + static_cast<unsigned char>(key[i])) ^ (h >> 3);
    }
    return static_cast<int>(h % static_cast<unsigned long>(capacity));
}

static void splitKV(const string& s, string& key, string& value) {
    size_t pos = s.find(':');
    if (pos == string::npos) { key = ""; value = ""; return; }
    key = s.substr(0, pos);
    value = s.substr(pos + 1);
}

struct KV {
    string key;
    string value;
};

void Cuckootable::rehash() {
    int maxItems = capacity * 2;
    KV* allItems = new KV[maxItems];
    int itemCount = 0;

    for (int i = 0; i < capacity; ++i) {
        string s1 = table1.get(i);
        if (!s1.empty()) {
            splitKV(s1, allItems[itemCount].key, allItems[itemCount].value);
            ++itemCount;
        }
        string s2 = table2.get(i);
        if (!s2.empty()) {
            splitKV(s2, allItems[itemCount].key, allItems[itemCount].value);
            ++itemCount;
        }
    }

    bool success = false;
    int newCapacity = capacity;
    while (!success) {
        newCapacity *= 2;
        Cuckootable temp(newCapacity);
        success = true;
        for (int i = 0; i < itemCount; ++i) {
            if (!temp.insertInternal(allItems[i].key, allItems[i].value)) {
                success = false;
                break;
            }
        }
        if (success) {
            table1.swap(temp.table1);
            table2.swap(temp.table2);
            capacity = temp.capacity;
        }
    }
    delete[] allItems;
}

bool Cuckootable::insertInternal(const string& key, const string& value) {
    string curKey = key;
    string curKV = key + ":" + value;

    // Журнал изменений: за одну итерацию может добавиться до ДВУХ записей
    // (сначала из table1, затем из table2), поэтому размер — 2 * maxKicks.
    int journalSize = maxKicks * 2;
    int* changeTable = new int[journalSize];
    int* changeIndex = new int[journalSize];
    string* changeValue = new string[journalSize];
    int changeCount = 0;

    bool result = false;
    for (int i = 0; i < maxKicks; ++i) {
        int pos1 = hash1(curKey);
        string occ1 = table1.get(pos1);
        if (occ1 == "") {
            for (int j = 0; j < changeCount; ++j) {
                if (changeTable[j] == 1) table1.set(changeIndex[j], changeValue[j]);
                else table2.set(changeIndex[j], changeValue[j]);
            }
            table1.set(pos1, curKV);
            result = true;
            break;
        }
        // Запись в журнал: в pos1 должен лечь curKV.
        if (changeCount < journalSize) {
            changeTable[changeCount] = 1;
            changeIndex[changeCount] = pos1;
            changeValue[changeCount] = curKV;
            ++changeCount;
        }
        string occKey, occVal;
        splitKV(occ1, occKey, occVal);
        curKey = occKey;
        curKV = occ1;

        int pos2 = hash2(curKey);
        string occ2 = table2.get(pos2);
        if (occ2 == "") {
            for (int j = 0; j < changeCount; ++j) {
                if (changeTable[j] == 1) table1.set(changeIndex[j], changeValue[j]);
                else table2.set(changeIndex[j], changeValue[j]);
            }
            table2.set(pos2, curKV);
            result = true;
            break;
        }
        if (changeCount < journalSize) {
            changeTable[changeCount] = 2;
            changeIndex[changeCount] = pos2;
            changeValue[changeCount] = curKV;
            ++changeCount;
        }
        splitKV(occ2, occKey, occVal);
        curKey = occKey;
        curKV = occ2;
    }

    delete[] changeTable;
    delete[] changeIndex;
    delete[] changeValue;
    return result;
}

void Cuckootable::insert(const string& key, const string& value) {
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (insertInternal(key, value)) return;
        rehash();
    }
    cerr << "Error: Cuckoo hash cycle detected! Could not insert " << key << endl;
}

string Cuckootable::get(const string& key) const {
    int h1 = hash1(key);
    string s1 = table1.get(h1);
    if (s1 != "") {
        string k, v;
        splitKV(s1, k, v);
        if (k == key) return v;
    }
    int h2 = hash2(key);
    string s2 = table2.get(h2);
    if (s2 != "") {
        string k, v;
        splitKV(s2, k, v);
        if (k == key) return v;
    }
    return "NOT_FOUND";
}

void Cuckootable::remove(const string& key) {
    int h1 = hash1(key);
    string s1 = table1.get(h1);
    if (s1 != "") {
        string k, v;
        splitKV(s1, k, v);
        if (k == key) { table1.set(h1, ""); return; }
    }
    int h2 = hash2(key);
    string s2 = table2.get(h2);
    if (s2 != "") {
        string k, v;
        splitKV(s2, k, v);
        if (k == key) { table2.set(h2, ""); return; }
    }
}

void Cuckootable::print() const {
    cout << "--- Cuckoo Hash Table (cap=" << capacity << ") ---" << endl;
    cout << "Table1:" << endl;
    for (int i = 0; i < capacity; ++i) {
        string s = table1.get(i);
        if (!s.empty()) cout << "  [" << i << "] " << s << endl;
    }
    cout << "Table2:" << endl;
    for (int i = 0; i < capacity; ++i) {
        string s = table2.get(i);
        if (!s.empty()) cout << "  [" << i << "] " << s << endl;
    }
}

void Cuckootable::swap(Cuckootable& other) {
    table1.swap(other.table1);
    table2.swap(other.table2);
    int tmp = capacity; capacity = other.capacity; other.capacity = tmp;
    tmp = maxKicks; maxKicks = other.maxKicks; other.maxKicks = tmp;
}

bool Cuckootable::saveToFile(const string& fileName) const {
    ofstream out(fileName);
    if (!out) return false;
    out << "C\n";
    out << capacity << "\n";
    for (int i = 0; i < capacity; ++i) {
        string s = table1.get(i);
        if (!s.empty()) out << "1 " << s << "\n";
    }
    for (int i = 0; i < capacity; ++i) {
        string s = table2.get(i);
        if (!s.empty()) out << "2 " << s << "\n";
    }
    return true;
}

bool Cuckootable::loadFromFile(const string& fileName) {
    ifstream in(fileName);
    if (!in) return false;
    string marker;
    if (!getline(in, marker) || marker != "C") return false;
    int cap;
    if (!(in >> cap)) return false;
    Cuckootable loaded(cap);
    int tableIdx;
    string kv;
    while (in >> tableIdx) {
        getline(in >> ws, kv);
        string k, v;
        splitKV(kv, k, v);
        if (k.empty()) continue;
        if (tableIdx == 1) {
            int h = loaded.hash1(k);
            loaded.table1.set(h, kv);
        } else {
            int h = loaded.hash2(k);
            loaded.table2.set(h, kv);
        }
    }
    swap(loaded);
    return true;
}

bool Cuckootable::saveBinary(const string& fileName) const {
    ofstream out(fileName, ios::binary);
    if (!out) return false;
    out.write("C", 1);
    uint32_t cap = static_cast<uint32_t>(capacity);
    out.write(reinterpret_cast<const char*>(&cap), sizeof(cap));
    uint32_t count = 0;
    for (int i = 0; i < capacity; ++i) if (!table1.get(i).empty()) ++count;
    for (int i = 0; i < capacity; ++i) if (!table2.get(i).empty()) ++count;
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (int i = 0; i < capacity; ++i) {
        string s = table1.get(i);
        if (!s.empty()) {
            uint8_t t = 1;
            out.write(reinterpret_cast<const char*>(&t), 1);
            uint32_t len = static_cast<uint32_t>(s.size());
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(s.data(), len);
        }
    }
    for (int i = 0; i < capacity; ++i) {
        string s = table2.get(i);
        if (!s.empty()) {
            uint8_t t = 2;
            out.write(reinterpret_cast<const char*>(&t), 1);
            uint32_t len = static_cast<uint32_t>(s.size());
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(s.data(), len);
        }
    }
    return true;
}

bool Cuckootable::loadBinary(const string& fileName) {
    ifstream in(fileName, ios::binary);
    if (!in) return false;
    char type = 0;
    if (!in.read(&type, 1) || type != 'C') return false;
    uint32_t cap = 0;
    if (!in.read(reinterpret_cast<char*>(&cap), sizeof(cap))) return false;
    uint32_t count = 0;
    if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    Cuckootable loaded(static_cast<int>(cap));
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t t = 0;
        if (!in.read(reinterpret_cast<char*>(&t), 1)) return false;
        uint32_t len = 0;
        if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
        string s(len, '\0');
        if (len > 0 && !in.read(&s[0], len)) return false;
        string k, v;
        splitKV(s, k, v);
        if (k.empty()) continue;
        if (t == 1) {
            int h = loaded.hash1(k);
            loaded.table1.set(h, s);
        } else {
            int h = loaded.hash2(k);
            loaded.table2.set(h, s);
        }
    }
    swap(loaded);
    return true;
}
