#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <memory>
#include <utility>
#include <cstdio>
#include <cstdlib>

#include "array.h"
#include "linkedList.h"
#include "doublyList.h"
#include "stack.h"
#include "Queue.h"
#include "Rbtree.h"
#include "Chaintable.h"
#include "Cuckootable.h"

using namespace std;

// ---------- Разбор аргументов ----------
struct Options {
    string file = "data.txt";
    bool binary = false;
    string query;
};

static bool parseArgs(int argc, char** argv, Options& opt) {
    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if (a == "--file" && i + 1 < argc) {
            opt.file = argv[++i];
        } else if (a == "--format" && i + 1 < argc) {
            string f = argv[++i];
            if (f == "binary") opt.binary = true;
            else if (f == "text") opt.binary = false;
            else { cerr << "Unknown format: " << f << "\n"; return false; }
        } else if (a == "--query" && i + 1 < argc) {
            opt.query = argv[++i];
        } else {
            cerr << "Unknown argument: " << a << "\n";
            return false;
        }
    }
    return !opt.query.empty();
}

// ---------- Хранилище структур ----------
// Без STL-контейнеров: свой динамический массив пар (имя, unique_ptr<T>).
// unique_ptr решает владение и исключает двойное освобождение.

template <typename T>
struct NamedPtr {
    string name;
    unique_ptr<T> ptr;
};

template <typename T>
struct PtrList {
    NamedPtr<T>* items;
    int count;
    int capacity;

    PtrList() : items(nullptr), count(0), capacity(0) {}
    ~PtrList() { delete[] items; }

    PtrList(const PtrList&) = delete;
    PtrList& operator=(const PtrList&) = delete;

    T* find(const string& name) const {
        for (int i = 0; i < count; ++i)
            if (items[i].name == name) return items[i].ptr.get();
        return nullptr;
    }

    void add(const string& name, unique_ptr<T> ptr) {
        if (count == capacity) {
            int newCap = capacity == 0 ? 4 : capacity * 2;
            NamedPtr<T>* newItems = new NamedPtr<T>[newCap];
            for (int i = 0; i < count; ++i) {
                newItems[i].name = items[i].name;
                newItems[i].ptr = std::move(items[i].ptr);
            }
            delete[] items;
            items = newItems;
            capacity = newCap;
        }
        items[count].name = name;
        items[count].ptr = std::move(ptr);
        ++count;
    }

    void removeAt(int idx) {
        if (idx < 0 || idx >= count) return;
        for (int i = idx; i < count - 1; ++i) {
            items[i].name = items[i + 1].name;
            items[i].ptr = std::move(items[i + 1].ptr);
        }
        items[count - 1].ptr.reset();
        --count;
    }
};

struct Storage {
    PtrList<MyStack> stacks;
    PtrList<MyQueue> queues;
    PtrList<MyArray> arrays;
    PtrList<RBTree> trees;
    PtrList<Chaintable> chaintables;
    PtrList<Cuckootable> cuckootables;
};

// ---------- Имена файлов для структур ----------
static string structFile(const string& base, const string& type, const string& name) {
    return base + "." + type + "." + name;
}

// ---------- Загрузка одной структуры нужного типа ----------
static bool loadStack(Storage& s, const Options& opt, const string& name) {
    string f = structFile(opt.file, "stack", name);
    ifstream probe(f);
    if (!probe.good()) return false;
    probe.close();
    auto st = make_unique<MyStack>();
    st->create();
    bool ok = opt.binary ? st->loadBinary(f) : st->loadFromFile(f);
    if (!ok) { cerr << "Failed to load stack " << name << "\n"; return false; }
    s.stacks.add(name, std::move(st));
    return true;
}

static bool loadQueue(Storage& s, const Options& opt, const string& name) {
    string f = structFile(opt.file, "queue", name);
    ifstream probe(f);
    if (!probe.good()) return false;
    probe.close();
    auto q = make_unique<MyQueue>();
    q->create();
    bool ok = opt.binary ? q->loadBinary(f) : q->loadFromFile(f);
    if (!ok) { cerr << "Failed to load queue " << name << "\n"; return false; }
    s.queues.add(name, std::move(q));
    return true;
}

static bool loadArray(Storage& s, const Options& opt, const string& name) {
    string f = structFile(opt.file, "array", name);
    ifstream probe(f);
    if (!probe.good()) return false;
    probe.close();
    auto a = make_unique<MyArray>();
    a->create();
    bool ok = opt.binary ? a->loadBinary(f) : a->loadFromFile(f);
    if (!ok) { cerr << "Failed to load array " << name << "\n"; return false; }
    s.arrays.add(name, std::move(a));
    return true;
}

static bool loadTree(Storage& s, const Options& opt, const string& name) {
    string f = structFile(opt.file, "tree", name);
    ifstream probe(f);
    if (!probe.good()) return false;
    probe.close();
    auto t = make_unique<RBTree>();
    bool ok = opt.binary ? t->loadBinary(f) : t->loadFromFile(f);
    if (!ok) { cerr << "Failed to load tree " << name << "\n"; return false; }
    s.trees.add(name, std::move(t));
    return true;
}

static bool loadChaintable(Storage& s, const Options& opt, const string& name) {
    string f = structFile(opt.file, "chain", name);
    ifstream probe(f);
    if (!probe.good()) return false;
    probe.close();
    auto c = make_unique<Chaintable>();
    bool ok = opt.binary ? c->loadBinary(f) : c->loadFromFile(f);
    if (!ok) { cerr << "Failed to load chaintable " << name << "\n"; return false; }
    s.chaintables.add(name, std::move(c));
    return true;
}

static bool loadCuckootable(Storage& s, const Options& opt, const string& name) {
    string f = structFile(opt.file, "cuckoo", name);
    ifstream probe(f);
    if (!probe.good()) return false;
    probe.close();
    auto c = make_unique<Cuckootable>();
    bool ok = opt.binary ? c->loadBinary(f) : c->loadFromFile(f);
    if (!ok) { cerr << "Failed to load cuckootable " << name << "\n"; return false; }
    s.cuckootables.add(name, std::move(c));
    return true;
}

// ---------- Сохранение структур после запроса ----------
static bool saveStack(Storage& s, const Options& opt, const string& name) {
    auto* p = s.stacks.find(name);
    if (!p) return true;
    string f = structFile(opt.file, "stack", name);
    bool ok = opt.binary ? p->saveBinary(f) : p->saveToFile(f);
    if (!ok) cerr << "Save failed for stack " << name << "\n";
    return ok;
}

static bool saveQueue(Storage& s, const Options& opt, const string& name) {
    auto* p = s.queues.find(name);
    if (!p) return true;
    string f = structFile(opt.file, "queue", name);
    bool ok = opt.binary ? p->saveBinary(f) : p->saveToFile(f);
    if (!ok) cerr << "Save failed for queue " << name << "\n";
    return ok;
}

static bool saveArray(Storage& s, const Options& opt, const string& name) {
    auto* p = s.arrays.find(name);
    if (!p) return true;
    string f = structFile(opt.file, "array", name);
    bool ok = opt.binary ? p->saveBinary(f) : p->saveToFile(f);
    if (!ok) cerr << "Save failed for array " << name << "\n";
    return ok;
}

static bool saveTree(Storage& s, const Options& opt, const string& name) {
    auto* p = s.trees.find(name);
    if (!p) return true;
    string f = structFile(opt.file, "tree", name);
    bool ok = opt.binary ? p->saveBinary(f) : p->saveToFile(f);
    if (!ok) cerr << "Save failed for tree " << name << "\n";
    return ok;
}

static bool saveChaintable(Storage& s, const Options& opt, const string& name) {
    auto* p = s.chaintables.find(name);
    if (!p) return true;
    string f = structFile(opt.file, "chain", name);
    bool ok = opt.binary ? p->saveBinary(f) : p->saveToFile(f);
    if (!ok) cerr << "Save failed for chaintable " << name << "\n";
    return ok;
}

static bool saveCuckootable(Storage& s, const Options& opt, const string& name) {
    auto* p = s.cuckootables.find(name);
    if (!p) return true;
    string f = structFile(opt.file, "cuckoo", name);
    bool ok = opt.binary ? p->saveBinary(f) : p->saveToFile(f);
    if (!ok) cerr << "Save failed for cuckootable " << name << "\n";
    return ok;
}

// ---------- Выполнение запроса ----------
static int runQuery(Storage& s, const string& query) {
    istringstream iss(query);
    string cmd, name;
    iss >> cmd >> name;
    if (cmd.empty() || name.empty()) {
        cerr << "Bad query: " << query << "\n";
        return 2;
    }

    if (cmd == "SPUSH") {
        string value; iss >> value;
        MyStack* st = s.stacks.find(name);
        if (!st) {
            auto up = make_unique<MyStack>();
            up->create();
            s.stacks.add(name, std::move(up));
            st = s.stacks.find(name);
        }
        st->push(value);
        cout << "OK\n";
    } else if (cmd == "SPOP") {
        MyStack* st = s.stacks.find(name);
        if (!st) { cerr << "No stack " << name << "\n"; return 3; }
        cout << st->pop() << "\n";
    } else if (cmd == "SPEEK") {
        MyStack* st = s.stacks.find(name);
        if (!st) { cerr << "No stack " << name << "\n"; return 3; }
        cout << st->peek() << "\n";
    } else if (cmd == "QPUSH") {
        string value; iss >> value;
        MyQueue* q = s.queues.find(name);
        if (!q) {
            auto up = make_unique<MyQueue>();
            up->create();
            s.queues.add(name, std::move(up));
            q = s.queues.find(name);
        }
        q->push(value);
        cout << "OK\n";
    } else if (cmd == "QPOP") {
        MyQueue* q = s.queues.find(name);
        if (!q) { cerr << "No queue " << name << "\n"; return 3; }
        cout << q->pop() << "\n";
    } else if (cmd == "QPEEK") {
        MyQueue* q = s.queues.find(name);
        if (!q) { cerr << "No queue " << name << "\n"; return 3; }
        cout << q->peek() << "\n";
    } else if (cmd == "AADD") {
        string value; iss >> value;
        MyArray* a = s.arrays.find(name);
        if (!a) {
            auto up = make_unique<MyArray>();
            up->create();
            s.arrays.add(name, std::move(up));
            a = s.arrays.find(name);
        }
        a->push_back(value);
        cout << "OK\n";
    } else if (cmd == "AGET") {
        int idx = 0; iss >> idx;
        MyArray* a = s.arrays.find(name);
        if (!a) { cerr << "No array " << name << "\n"; return 3; }
        cout << a->get(idx) << "\n";
    } else if (cmd == "TADD") {
        string key; iss >> key;
        RBTree* t = s.trees.find(name);
        if (!t) {
            auto up = make_unique<RBTree>();
            s.trees.add(name, std::move(up));
            t = s.trees.find(name);
        }
        t->insert(key);
        cout << "OK\n";
    } else if (cmd == "TFIND") {
        string key; iss >> key;
        RBTree* t = s.trees.find(name);
        if (!t) { cerr << "No tree " << name << "\n"; return 3; }
        cout << (t->find(key) ? "FOUND" : "NOT_FOUND") << "\n";
    } else if (cmd == "TDEL") {
        string key; iss >> key;
        RBTree* t = s.trees.find(name);
        if (!t) { cerr << "No tree " << name << "\n"; return 3; }
        t->remove(key);
        cout << "OK\n";
    } else if (cmd == "HINS") {
        string key, value; iss >> key >> value;
        Chaintable* c = s.chaintables.find(name);
        if (!c) {
            s.chaintables.add(name, make_unique<Chaintable>());
            c = s.chaintables.find(name);
        }
        c->insert(key, value);
        cout << "OK\n";
    } else if (cmd == "HGET") {
        string key; iss >> key;
        Chaintable* c = s.chaintables.find(name);
        if (!c) { cerr << "No chaintable " << name << "\n"; return 3; }
        cout << c->get(key) << "\n";
    } else if (cmd == "HDEL") {
        string key; iss >> key;
        Chaintable* c = s.chaintables.find(name);
        if (!c) { cerr << "No chaintable " << name << "\n"; return 3; }
        c->remove(key);
        cout << "OK\n";
    } else if (cmd == "CINS") {
        string key, value; iss >> key >> value;
        Cuckootable* c = s.cuckootables.find(name);
        if (!c) {
            s.cuckootables.add(name, make_unique<Cuckootable>());
            c = s.cuckootables.find(name);
        }
        c->insert(key, value);
        cout << "OK\n";
    } else if (cmd == "CGET") {
        string key; iss >> key;
        Cuckootable* c = s.cuckootables.find(name);
        if (!c) { cerr << "No cuckootable " << name << "\n"; return 3; }
        cout << c->get(key) << "\n";
    } else if (cmd == "CDEL") {
        string key; iss >> key;
        Cuckootable* c = s.cuckootables.find(name);
        if (!c) { cerr << "No cuckootable " << name << "\n"; return 3; }
        c->remove(key);
        cout << "OK\n";
    } else if (cmd == "LOAD") {
        bool any = false;
        any |= loadStack(s, Options{}, name);
        any |= loadQueue(s, Options{}, name);
        any |= loadArray(s, Options{}, name);
        any |= loadTree(s, Options{}, name);
        any |= loadChaintable(s, Options{}, name);
        any |= loadCuckootable(s, Options{}, name);
        if (!any) { cerr << "Nothing loaded for " << name << "\n"; return 3; }
        cout << "OK\n";
    } else if (cmd == "PRINT") {
        bool found = false;
        if (MyStack* st = s.stacks.find(name)) { st->print(); found = true; }
        if (MyQueue* q = s.queues.find(name)) { q->print(); found = true; }
        if (MyArray* a = s.arrays.find(name)) {
            cout << "-> ";
            for (int i = 0; i < a->length(); ++i) cout << a->get(i) << " ";
            cout << "\n";
            found = true;
        }
        if (RBTree* t = s.trees.find(name)) { t->printInOrder(); found = true; }
        if (Chaintable* c = s.chaintables.find(name)) { c->print(); found = true; }
        if (Cuckootable* c = s.cuckootables.find(name)) { c->print(); found = true; }
        if (!found) { cerr << "No structure " << name << "\n"; return 3; }
    } else {
        cerr << "Unknown command: " << cmd << "\n";
        return 2;
    }
    return 0;
}

// ---------- main ----------
int main(int argc, char** argv) {
    Options opt;
    if (!parseArgs(argc, argv, opt)) {
        cerr << "Usage: " << argv[0]
             << " --file <path> [--format text|binary] --query 'CMD NAME [ARGS]'\n";
        return 1;
    }

    Storage storage;

    istringstream qs(opt.query);
    string cmd, qname;
    qs >> cmd >> qname;

    loadStack(storage, opt, qname);
    loadQueue(storage, opt, qname);
    loadArray(storage, opt, qname);
    loadTree(storage, opt, qname);
    loadChaintable(storage, opt, qname);
    loadCuckootable(storage, opt, qname);

    int rc = runQuery(storage, opt.query);
    if (rc != 0) return rc;

    if (cmd == "SPUSH" || cmd == "SPOP") {
        if (!saveStack(storage, opt, qname)) return 4;
    } else if (cmd == "QPUSH" || cmd == "QPOP") {
        if (!saveQueue(storage, opt, qname)) return 4;
    } else if (cmd == "AADD") {
        if (!saveArray(storage, opt, qname)) return 4;
    } else if (cmd == "TADD" || cmd == "TDEL") {
        if (!saveTree(storage, opt, qname)) return 4;
    } else if (cmd == "HINS" || cmd == "HDEL") {
        if (!saveChaintable(storage, opt, qname)) return 4;
    } else if (cmd == "CINS" || cmd == "CDEL") {
        if (!saveCuckootable(storage, opt, qname)) return 4;
    }

    return 0;
}
