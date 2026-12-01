#include "linkedList.h"
#include <fstream>
#include <cstdint>
#include <iostream>
#include <utility>

ForwardList::ForwardList() : head(nullptr) {}
ForwardList::~ForwardList() { create(); }

void ForwardList::create() {
    while (head != nullptr) {
        Node* tmp = head;
        head = head->next;
        delete tmp;
    }
}

void ForwardList::push_front(string val) {
    Node* newNode = new Node(val);
    newNode->next = head;
    head = newNode;
}

void ForwardList::push_back(string val) {
    Node* newNode = new Node(val);
    if (!head) { head = newNode; return; }
    Node* cur = head;
    while (cur->next) cur = cur->next;
    cur->next = newNode;
}

void ForwardList::insert_after(string target, string val) {
    Node* cur = head;
    while (cur && cur->value != target) cur = cur->next;
    if (cur) {
        Node* newNode = new Node(val);
        newNode->next = cur->next;
        cur->next = newNode;
    }
}

void ForwardList::insert_before(string target, string val) {
    if (!head) return;
    if (head->value == target) { push_front(val); return; }
    Node* cur = head;
    while (cur->next && cur->next->value != target) cur = cur->next;
    if (cur->next) {
        Node* newNode = new Node(val);
        newNode->next = cur->next;
        cur->next = newNode;
    }
}

void ForwardList::remove(string val) {
    if (!head) return;
    if (head->value == val) { pop_front(); return; }
    Node* cur = head;
    while (cur->next && cur->next->value != val) cur = cur->next;
    if (cur->next) {
        Node* tmp = cur->next;
        cur->next = tmp->next;
        delete tmp;
    }
}

void ForwardList::pop_front() {
    if (!head) return;
    Node* tmp = head;
    head = head->next;
    delete tmp;
}

void ForwardList::pop_back() {
    if (!head) return;
    if (!head->next) { delete head; head = nullptr; return; }
    Node* cur = head;
    while (cur->next->next) cur = cur->next;
    delete cur->next;
    cur->next = nullptr;
}

void ForwardList::remove_after(string target) {
    Node* cur = head;
    while (cur && cur->value != target) cur = cur->next;
    if (cur && cur->next) {
        Node* tmp = cur->next;
        cur->next = tmp->next;
        delete tmp;
    }
}

void ForwardList::remove_before(string target) {
    if (!head || head->value == target) return;
    if (head->next && head->next->value == target) { pop_front(); return; }
    Node* cur = head;
    while (cur->next && cur->next->next && cur->next->next->value != target) cur = cur->next;
    if (cur->next && cur->next->next) {
        Node* tmp = cur->next;
        cur->next = tmp->next;
        delete tmp;
    }
}

bool ForwardList::find(string val) const {
    Node* cur = head;
    while (cur) {
        if (cur->value == val) return true;
        cur = cur->next;
    }
    return false;
}

void ForwardList::print() const {
    Node* cur = head;
    if (!cur) { cout << "-> EMPTY" << endl; return; }
    cout << "-> ";
    while (cur) { cout << cur->value << " "; cur = cur->next; }
    cout << endl;
}

string ForwardList::get_first() const { return head ? head->value : "EMPTY"; }

string ForwardList::get_last() const {
    if (!head) return "EMPTY";
    Node* cur = head;
    while (cur->next) cur = cur->next;
    return cur->value;
}

void ForwardList::swap(ForwardList& other) {
    std::swap(head, other.head);
}

bool ForwardList::saveToFile(const string& fileName) const {
    ofstream out(fileName);
    if (!out) return false;
    out << "L\n";
    Node* cur = head;
    while (cur) { out << cur->value << "\n"; cur = cur->next; }
    return true;
}

bool ForwardList::loadFromFile(const string& fileName) {
    ifstream in(fileName);
    if (!in) return false;
    string type;
    if (!getline(in, type) || type != "L") return false;
    ForwardList loaded;
    string line;
    while (getline(in, line)) loaded.push_back(line);
    swap(loaded);
    return true;
}

bool ForwardList::saveBinary(const string& fileName) const {
    ofstream out(fileName, ios::binary);
    if (!out) return false;
    out.write("L", 1);
    uint32_t count = 0;
    for (Node* cur = head; cur; cur = cur->next) ++count;
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (Node* cur = head; cur; cur = cur->next) {
        uint32_t len = static_cast<uint32_t>(cur->value.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        out.write(cur->value.data(), len);
    }
    return true;
}

bool ForwardList::loadBinary(const string& fileName) {
    ifstream in(fileName, ios::binary);
    if (!in) return false;
    char type = 0;
    if (!in.read(&type, 1) || type != 'L') return false;
    uint32_t count = 0;
    if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    ForwardList loaded;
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
