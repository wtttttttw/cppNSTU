#pragma once
#include <string>
using namespace std;

class RBTree {
private:
    enum Color { RED, BLACK };
    struct Node {
        string key;
        Color color;
        Node* left;
        Node* right;
        Node* parent;
        Node(string k, Color c) : key(k), color(c), left(nullptr), right(nullptr), parent(nullptr) {}
    };

    Node* root;

    void rotateLeft(Node* x);
    void rotateRight(Node* y);
    void fixInsert(Node* z);
    void fixDelete(Node* x);
    void rbTransplant(Node* u, Node* v);
    Node* minimum(Node* node);
    void destroyTree(Node* node);
    void savePreOrderHelper(Node* node, string& out) const;

    void preOrderHelper(Node* node) const;
    void inOrderHelper(Node* node) const;
    void postOrderHelper(Node* node) const;

public:
    RBTree();
    ~RBTree();

    RBTree(const RBTree&) = delete;
    RBTree& operator=(const RBTree&) = delete;

    void create();
    void insert(string key);
    bool find(string key) const;
    void remove(string key);
    void savePreOrder(string& out) const;

    void printPreOrder() const;
    void printInOrder() const;
    void printPostOrder() const;

    void swap(RBTree& other);

    bool saveToFile(const string& fileName) const;
    bool loadFromFile(const string& fileName);
    bool saveBinary(const string& fileName) const;
    bool loadBinary(const string& fileName);
};
