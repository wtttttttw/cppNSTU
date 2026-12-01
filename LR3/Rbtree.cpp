#include "Rbtree.h"
#include <fstream>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <vector>
#include <utility>

RBTree::RBTree() : root(nullptr) {}
RBTree::~RBTree() { destroyTree(root); }

void RBTree::create() { destroyTree(root); root = nullptr; }

void RBTree::destroyTree(Node* node) {
    if (!node) return;
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

void RBTree::rotateLeft(Node* x) {
    Node* y = x->right;
    x->right = y->left;
    if (y->left) y->left->parent = x;
    y->parent = x->parent;
    if (!x->parent) root = y;
    else if (x == x->parent->left) x->parent->left = y;
    else x->parent->right = y;
    y->left = x;
    x->parent = y;
}

void RBTree::rotateRight(Node* x) {
    Node* y = x->left;
    x->left = y->right;
    if (y->right) y->right->parent = x;
    y->parent = x->parent;
    if (!x->parent) root = y;
    else if (x == x->parent->right) x->parent->right = y;
    else x->parent->left = y;
    y->right = x;
    x->parent = y;
}

void RBTree::fixInsert(Node* z) {
    while (z->parent && z->parent->color == RED) {
        if (z->parent == z->parent->parent->left) {
            Node* y = z->parent->parent->right;
            if (y && y->color == RED) {
                z->parent->color = BLACK;
                y->color = BLACK;
                z->parent->parent->color = RED;
                z = z->parent->parent;
            } else {
                if (z == z->parent->right) { z = z->parent; rotateLeft(z); }
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                rotateRight(z->parent->parent);
            }
        } else {
            Node* y = z->parent->parent->left;
            if (y && y->color == RED) {
                z->parent->color = BLACK;
                y->color = BLACK;
                z->parent->parent->color = RED;
                z = z->parent->parent;
            } else {
                if (z == z->parent->left) { z = z->parent; rotateRight(z); }
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                rotateLeft(z->parent->parent);
            }
        }
    }
    root->color = BLACK;
}

void RBTree::insert(string key) {
    int numKey = 0;
    try { numKey = stoi(key); } catch (...) { return; }

    Node* z = new Node(key, RED);
    Node* y = nullptr;
    Node* x = root;
    while (x != nullptr) {
        y = x;
        int numX = 0;
        try { numX = stoi(x->key); } catch (...) { numX = 0; }
        if (numKey < numX) x = x->left;
        else if (numKey > numX) x = x->right;
        else { delete z; return; }
    }
    z->parent = y;
    if (!y) root = z;
    else {
        int numY = 0;
        try { numY = stoi(y->key); } catch (...) { numY = 0; }
        if (numKey < numY) y->left = z;
        else y->right = z;
    }
    fixInsert(z);
}

bool RBTree::find(string key) const {
    int numKey = 0;
    try { numKey = stoi(key); } catch (...) { return false; }
    Node* cur = root;
    while (cur) {
        int numCur = 0;
        try { numCur = stoi(cur->key); } catch (...) { numCur = 0; }
        if (numCur == numKey) return true;
        if (numKey < numCur) cur = cur->left;
        else cur = cur->right;
    }
    return false;
}

RBTree::Node* RBTree::minimum(Node* node) {
    while (node->left) node = node->left;
    return node;
}

void RBTree::rbTransplant(Node* u, Node* v) {
    if (!u->parent) root = v;
    else if (u == u->parent->left) u->parent->left = v;
    else u->parent->right = v;
    if (v) v->parent = u->parent;
}

void RBTree::fixDelete(Node* x) {
    while (x != root && (!x || x->color == BLACK)) {
        if (!x) break;
        if (x == x->parent->left) {
            Node* w = x->parent->right;
            if (!w) break;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                rotateLeft(x->parent);
                w = x->parent->right;
                if (!w) break;
            }
            if ((!w->left || w->left->color == BLACK) && (!w->right || w->right->color == BLACK)) {
                w->color = RED;
                x = x->parent;
            } else {
                if (!w->right || w->right->color == BLACK) {
                    if (w->left) w->left->color = BLACK;
                    w->color = RED;
                    rotateRight(w);
                    w = x->parent->right;
                    if (!w) break;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                if (w->right) w->right->color = BLACK;
                rotateLeft(x->parent);
                x = root;
            }
        } else {
            Node* w = x->parent->left;
            if (!w) break;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                rotateRight(x->parent);
                w = x->parent->left;
                if (!w) break;
            }
            if ((!w->right || w->right->color == BLACK) && (!w->left || w->left->color == BLACK)) {
                w->color = RED;
                x = x->parent;
            } else {
                if (!w->left || w->left->color == BLACK) {
                    if (w->right) w->right->color = BLACK;
                    w->color = RED;
                    rotateLeft(w);
                    w = x->parent->left;
                    if (!w) break;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                if (w->left) w->left->color = BLACK;
                rotateRight(x->parent);
                x = root;
            }
        }
    }
    if (x) x->color = BLACK;
}

void RBTree::remove(string key) {
    int numKey = 0;
    try { numKey = stoi(key); } catch (...) { return; }
    Node* z = root;
    while (z) {
        int numZ = 0;
        try { numZ = stoi(z->key); } catch (...) { numZ = 0; }
        if (numZ == numKey) break;
        if (numKey < numZ) z = z->left;
        else z = z->right;
    }
    if (!z) return;

    Node* y = z;
    Node* x = nullptr;
    Color yOrigColor = y->color;

    if (!z->left) {
        x = z->right;
        rbTransplant(z, z->right);
    } else if (!z->right) {
        x = z->left;
        rbTransplant(z, z->left);
    } else {
        y = minimum(z->right);
        yOrigColor = y->color;
        x = y->right;
        if (y->parent == z) {
            if (x) x->parent = y;
        } else {
            rbTransplant(y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }
        rbTransplant(z, y);
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;
    }
    delete z;
    if (yOrigColor == BLACK) fixDelete(x);
}

void RBTree::savePreOrderHelper(Node* node, string& out) const {
    if (!node) return;
    out += node->key + " " + (node->color == RED ? "R" : "B") + " ";
    savePreOrderHelper(node->left, out);
    savePreOrderHelper(node->right, out);
}

void RBTree::savePreOrder(string& out) const { savePreOrderHelper(root, out); }

void RBTree::preOrderHelper(Node* node) const {
    if (!node) return;
    cout << node->key << "(" << (node->color == RED ? "R" : "B") << ") ";
    preOrderHelper(node->left);
    preOrderHelper(node->right);
}

void RBTree::inOrderHelper(Node* node) const {
    if (!node) return;
    inOrderHelper(node->left);
    cout << node->key << "(" << (node->color == RED ? "R" : "B") << ") ";
    inOrderHelper(node->right);
}

void RBTree::postOrderHelper(Node* node) const {
    if (!node) return;
    postOrderHelper(node->left);
    postOrderHelper(node->right);
    cout << node->key << "(" << (node->color == RED ? "R" : "B") << ") ";
}

void RBTree::printPreOrder() const {
    if (!root) { cout << "-> EMPTY" << endl; return; }
    cout << "-> PreOrder:  ";
    preOrderHelper(root);
    cout << endl;
}

void RBTree::printInOrder() const {
    if (!root) { cout << "-> EMPTY" << endl; return; }
    cout << "-> InOrder:   ";
    inOrderHelper(root);
    cout << endl;
}

void RBTree::printPostOrder() const {
    if (!root) { cout << "-> EMPTY" << endl; return; }
    cout << "-> PostOrder: ";
    postOrderHelper(root);
    cout << endl;
}

void RBTree::swap(RBTree& other) {
    std::swap(root, other.root);
}

bool RBTree::saveToFile(const string& fileName) const {
    ofstream out(fileName);
    if (!out) return false;
    out << "R\n";
    string pre;
    savePreOrder(pre);
    istringstream iss(pre);
    string key, color;
    while (iss >> key >> color) out << key << "\n";
    return true;
}

bool RBTree::loadFromFile(const string& fileName) {
    ifstream in(fileName);
    if (!in) return false;
    string type;
    if (!getline(in, type) || type != "R") return false;
    RBTree loaded;
    string key;
    while (getline(in, key)) {
        if (!key.empty()) loaded.insert(key);
    }
    swap(loaded);
    return true;
}

bool RBTree::saveBinary(const string& fileName) const {
    ofstream out(fileName, ios::binary);
    if (!out) return false;
    out.write("R", 1);
    string pre;
    savePreOrder(pre);
    istringstream iss(pre);
    vector<string> keys;
    string key, color;
    while (iss >> key >> color) keys.push_back(key);
    uint32_t count = static_cast<uint32_t>(keys.size());
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (const auto& k : keys) {
        uint32_t len = static_cast<uint32_t>(k.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        out.write(k.data(), len);
    }
    return true;
}

bool RBTree::loadBinary(const string& fileName) {
    ifstream in(fileName, ios::binary);
    if (!in) return false;
    char type = 0;
    if (!in.read(&type, 1) || type != 'R') return false;
    uint32_t count = 0;
    if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) return false;
    RBTree loaded;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t len = 0;
        if (!in.read(reinterpret_cast<char*>(&len), sizeof(len))) return false;
        string k(len, '\0');
        if (len > 0 && !in.read(&k[0], len)) return false;
        loaded.insert(k);
    }
    swap(loaded);
    return true;
}
