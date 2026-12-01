#include <catch2/catch_test_macros.hpp>
#include "array.h"
#include "linkedList.h"
#include "doublyList.h"
#include "stack.h"
#include "Queue.h"
#include "Rbtree.h"
#include "Chaintable.h"
#include "Cuckootable.h"
#include <cstdio>
#include <string>
using namespace std;

static void removeFile(const string& name) {
    std::remove(name.c_str());
}

// ==================== MyArray ====================
TEST_CASE("MyArray basic operations", "[array]") {
    MyArray arr; arr.create();
    arr.push_back("a"); arr.push_back("b");
    REQUIRE(arr.length() == 2);
    REQUIRE(arr.get(0) == "a");
    REQUIRE(arr.get(1) == "b");
}

TEST_CASE("MyArray insert and remove", "[array]") {
    MyArray arr; arr.create();
    arr.push_back("a"); arr.push_back("c");
    arr.insert_at(1, "b");
    REQUIRE(arr.get(1) == "b");
    arr.remove_at(1);
    REQUIRE(arr.get(1) == "c");
}

TEST_CASE("MyArray out of bounds", "[array]") {
    MyArray arr; arr.create();
    REQUIRE(arr.get(0) == "ERROR: Index out of bounds");
    REQUIRE(arr.get(-1) == "ERROR: Index out of bounds");
}

TEST_CASE("MyArray grow and set", "[array]") {
    MyArray arr; arr.create();
    for (int i = 0; i < 100; ++i) arr.push_back("v" + to_string(i));
    REQUIRE(arr.length() == 100);
    arr.set(50, "changed");
    REQUIRE(arr.get(50) == "changed");
    REQUIRE(arr.get(99) == "v99");
}

TEST_CASE("MyArray text serialization", "[array][serialization]") {
    MyArray arr; arr.create();
    arr.push_back("one"); arr.push_back("two words"); arr.push_back("three");
    string file = "test_array.txt";
    REQUIRE(arr.saveToFile(file));
    MyArray loaded;
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.length() == 3);
    REQUIRE(loaded.get(0) == "one");
    REQUIRE(loaded.get(1) == "two words");
    REQUIRE(loaded.get(2) == "three");
    removeFile(file);
}

TEST_CASE("MyArray binary serialization", "[array][serialization]") {
    MyArray arr; arr.create();
    arr.push_back("alpha"); arr.push_back("beta gamma");
    string file = "test_array.bin";
    REQUIRE(arr.saveBinary(file));
    MyArray loaded;
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.length() == 2);
    REQUIRE(loaded.get(0) == "alpha");
    REQUIRE(loaded.get(1) == "beta gamma");
    removeFile(file);
}

TEST_CASE("MyArray rejects foreign file", "[array][serialization]") {
    MyArray arr; arr.create(); arr.push_back("x");
    string file = "test_array_wrong.txt";
    REQUIRE(arr.saveToFile(file));
    ForwardList list;
    REQUIRE_FALSE(list.loadFromFile(file));
    removeFile(file);
}

TEST_CASE("MyArray swap", "[array]") {
    MyArray a, b; a.create(); b.create();
    a.push_back("x"); b.push_back("y");
    a.swap(b);
    REQUIRE(a.get(0) == "y");
    REQUIRE(b.get(0) == "x");
}

TEST_CASE("MyArray load missing file", "[array][serialization]") {
    MyArray arr; arr.create();
    REQUIRE_FALSE(arr.loadFromFile("nonexistent_array.txt"));
    REQUIRE_FALSE(arr.loadBinary("nonexistent_array.bin"));
}

// ==================== ForwardList ====================
TEST_CASE("ForwardList push and find", "[forward]") {
    ForwardList list;
    list.push_back("a"); list.push_back("b"); list.push_front("z");
    REQUIRE(list.get_first() == "z");
    REQUIRE(list.get_last() == "b");
    REQUIRE(list.find("a"));
    REQUIRE_FALSE(list.find("missing"));
}

TEST_CASE("ForwardList remove and pop", "[forward]") {
    ForwardList list;
    list.push_back("a"); list.push_back("b"); list.push_back("c");
    list.remove("b");
    REQUIRE_FALSE(list.find("b"));
    list.pop_front();
    REQUIRE(list.get_first() == "c");
    list.pop_back();
    REQUIRE(list.get_first() == "EMPTY");
}

TEST_CASE("ForwardList insert before/after", "[forward]") {
    ForwardList list;
    list.push_back("b");
    list.insert_before("b", "a");
    list.insert_after("b", "c");
    REQUIRE(list.get_first() == "a");
    REQUIRE(list.get_last() == "c");
}

TEST_CASE("ForwardList text serialization", "[forward][serialization]") {
    ForwardList list;
    list.push_back("one"); list.push_back("two"); list.push_back("three");
    string file = "test_forward.txt";
    REQUIRE(list.saveToFile(file));
    ForwardList loaded;
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.get_first() == "one");
    REQUIRE(loaded.get_last() == "three");
    REQUIRE(loaded.find("two"));
    removeFile(file);
}

TEST_CASE("ForwardList binary serialization", "[forward][serialization]") {
    ForwardList list;
    list.push_back("x"); list.push_back("y z");
    string file = "test_forward.bin";
    REQUIRE(list.saveBinary(file));
    ForwardList loaded;
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.get_first() == "x");
    REQUIRE(loaded.get_last() == "y z");
    removeFile(file);
}

TEST_CASE("ForwardList swap and print", "[forward]") {
    ForwardList a, b;
    a.push_back("x"); b.push_back("y");
    a.print();
    a.swap(b);
    REQUIRE(a.get_first() == "y");
    REQUIRE(b.get_first() == "x");
}

TEST_CASE("ForwardList load missing file", "[forward][serialization]") {
    ForwardList list;
    REQUIRE_FALSE(list.loadFromFile("nonexistent_fwd.txt"));
    REQUIRE_FALSE(list.loadBinary("nonexistent_fwd.bin"));
}

// ==================== DoubleList ====================
TEST_CASE("DoubleList push front/back", "[double]") {
    DoubleList list;
    list.push_back("b"); list.push_front("a");
    REQUIRE(list.get_first() == "a");
    REQUIRE(list.get_last() == "b");
}

TEST_CASE("DoubleList insert and remove", "[double]") {
    DoubleList list;
    list.push_back("b");
    list.insert_before("b", "a");
    list.insert_after("b", "c");
    REQUIRE(list.get_first() == "a");
    REQUIRE(list.get_last() == "c");
    list.remove("b");
    REQUIRE_FALSE(list.find("b"));
}

TEST_CASE("DoubleList text serialization", "[double][serialization]") {
    DoubleList list;
    list.push_back("first"); list.push_back("second");
    string file = "test_double.txt";
    REQUIRE(list.saveToFile(file));
    DoubleList loaded;
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.get_first() == "first");
    REQUIRE(loaded.get_last() == "second");
    removeFile(file);
}

TEST_CASE("DoubleList binary serialization", "[double][serialization]") {
    DoubleList list;
    list.push_back("p"); list.push_back("q r");
    string file = "test_double.bin";
    REQUIRE(list.saveBinary(file));
    DoubleList loaded;
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.get_first() == "p");
    REQUIRE(loaded.get_last() == "q r");
    removeFile(file);
}

TEST_CASE("DoubleList swap and print", "[double]") {
    DoubleList a, b;
    a.push_back("x"); b.push_back("y");
    a.print();
    a.swap(b);
    REQUIRE(a.get_first() == "y");
    REQUIRE(b.get_first() == "x");
}

TEST_CASE("DoubleList load missing file", "[double][serialization]") {
    DoubleList list;
    REQUIRE_FALSE(list.loadFromFile("nonexistent_dbl.txt"));
    REQUIRE_FALSE(list.loadBinary("nonexistent_dbl.bin"));
}

// ==================== MyStack (НЕ ШАБЛОННЫЙ, только string) ====================
TEST_CASE("MyStack push/pop/peek", "[stack]") {
    MyStack s; s.create();
    s.push("hello"); s.push("world");
    REQUIRE(s.peek() == "world");
    REQUIRE(s.pop() == "world");
    REQUIRE(s.pop() == "hello");
    REQUIRE(s.empty());
}

TEST_CASE("MyStack empty pop returns empty string", "[stack]") {
    MyStack s; s.create();
    REQUIRE(s.pop() == "");
    REQUIRE(s.peek() == "");
}

TEST_CASE("MyStack text serialization", "[stack][serialization]") {
    MyStack s; s.create();
    s.push("a"); s.push("b c");
    string file = "test_stack.txt";
    REQUIRE(s.saveToFile(file));
    MyStack loaded;
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.getSize() == 2);
    REQUIRE(loaded.pop() == "b c");
    REQUIRE(loaded.pop() == "a");
    removeFile(file);
}

TEST_CASE("MyStack binary serialization", "[stack][serialization]") {
    MyStack s; s.create();
    s.push("x"); s.push("y z");
    string file = "test_stack.bin";
    REQUIRE(s.saveBinary(file));
    MyStack loaded;
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.pop() == "y z");
    REQUIRE(loaded.pop() == "x");
    removeFile(file);
}

TEST_CASE("MyStack swap and print", "[stack]") {
    MyStack a, b; a.create(); b.create();
    a.push("x"); b.push("y");
    a.print();
    a.swap(b);
    REQUIRE(a.pop() == "y");
    REQUIRE(b.pop() == "x");
}

TEST_CASE("MyStack load missing file", "[stack][serialization]") {
    MyStack s; s.create();
    REQUIRE_FALSE(s.loadFromFile("nonexistent_stack.txt"));
    REQUIRE_FALSE(s.loadBinary("nonexistent_stack.bin"));
}

TEST_CASE("MyStack grow and multiple operations", "[stack]") {
    MyStack s; s.create();
    for (int i = 0; i < 50; ++i) s.push("v" + to_string(i));
    REQUIRE(s.getSize() == 50);
    REQUIRE(s.pop() == "v49");
    REQUIRE(s.getSize() == 49);
}

// ==================== MyQueue ====================
TEST_CASE("MyQueue push/pop/peek", "[queue]") {
    MyQueue q; q.create();
    q.push("1"); q.push("2");
    REQUIRE(q.peek() == "1");
    REQUIRE(q.pop() == "1");
    REQUIRE(q.pop() == "2");
    REQUIRE(q.pop() == "EMPTY");
}

TEST_CASE("MyQueue grow and preserve order", "[queue]") {
    MyQueue q; q.create();
    for (int i = 0; i < 50; ++i) q.push(to_string(i));
    for (int i = 0; i < 50; ++i) REQUIRE(q.pop() == to_string(i));
}

TEST_CASE("MyQueue text serialization", "[queue][serialization]") {
    MyQueue q; q.create();
    q.push("first"); q.push("second word");
    string file = "test_queue.txt";
    REQUIRE(q.saveToFile(file));
    MyQueue loaded;
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.pop() == "first");
    REQUIRE(loaded.pop() == "second word");
    removeFile(file);
}

TEST_CASE("MyQueue binary serialization", "[queue][serialization]") {
    MyQueue q; q.create();
    q.push("a"); q.push("b c");
    string file = "test_queue.bin";
    REQUIRE(q.saveBinary(file));
    MyQueue loaded;
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.pop() == "a");
    REQUIRE(loaded.pop() == "b c");
    removeFile(file);
}

TEST_CASE("MyQueue swap and print", "[queue]") {
    MyQueue a, b; a.create(); b.create();
    a.push("x"); b.push("y");
    a.print();
    a.swap(b);
    REQUIRE(a.pop() == "y");
    REQUIRE(b.pop() == "x");
}

TEST_CASE("MyQueue load missing file", "[queue][serialization]") {
    MyQueue q; q.create();
    REQUIRE_FALSE(q.loadFromFile("nonexistent_queue.txt"));
    REQUIRE_FALSE(q.loadBinary("nonexistent_queue.bin"));
}

// ==================== RBTree ====================
TEST_CASE("RBTree insert and find", "[rbtree]") {
    RBTree tree;
    tree.insert("10"); tree.insert("20"); tree.insert("5");
    REQUIRE(tree.find("10"));
    REQUIRE(tree.find("20"));
    REQUIRE(tree.find("5"));
    REQUIRE_FALSE(tree.find("99"));
}

TEST_CASE("RBTree duplicate insert ignored", "[rbtree]") {
    RBTree tree;
    tree.insert("10"); tree.insert("10");
    REQUIRE(tree.find("10"));
}

TEST_CASE("RBTree remove leaf and root", "[rbtree]") {
    RBTree tree;
    tree.insert("10"); tree.insert("5"); tree.insert("15");
    tree.remove("5");
    REQUIRE_FALSE(tree.find("5"));
    REQUIRE(tree.find("10"));
    tree.remove("10");
    REQUIRE_FALSE(tree.find("10"));
    REQUIRE(tree.find("15"));
}

TEST_CASE("RBTree invalid key ignored", "[rbtree]") {
    RBTree tree;
    tree.insert("abc");
    REQUIRE_FALSE(tree.find("abc"));
}

TEST_CASE("RBTree text serialization", "[rbtree][serialization]") {
    RBTree tree;
    tree.insert("10"); tree.insert("5"); tree.insert("15"); tree.insert("3");
    string file = "test_rbtree.txt";
    REQUIRE(tree.saveToFile(file));
    RBTree loaded;
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.find("10"));
    REQUIRE(loaded.find("5"));
    REQUIRE(loaded.find("15"));
    REQUIRE(loaded.find("3"));
    REQUIRE_FALSE(loaded.find("99"));
    removeFile(file);
}

TEST_CASE("RBTree binary serialization", "[rbtree][serialization]") {
    RBTree tree;
    tree.insert("100"); tree.insert("50"); tree.insert("150");
    string file = "test_rbtree.bin";
    REQUIRE(tree.saveBinary(file));
    RBTree loaded;
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.find("100"));
    REQUIRE(loaded.find("50"));
    REQUIRE(loaded.find("150"));
    removeFile(file);
}

TEST_CASE("RBTree complex remove", "[rbtree]") {
    RBTree tree;
    for (int i = 1; i <= 15; ++i) tree.insert(to_string(i));
    tree.remove("8"); tree.remove("4"); tree.remove("12");
    REQUIRE_FALSE(tree.find("8"));
    REQUIRE_FALSE(tree.find("4"));
    REQUIRE_FALSE(tree.find("12"));
    REQUIRE(tree.find("1"));
    REQUIRE(tree.find("15"));
    REQUIRE(tree.find("7"));
}

TEST_CASE("RBTree print", "[rbtree]") {
    RBTree tree;
    tree.insert("10"); tree.insert("5");
    tree.printPreOrder();
    tree.printInOrder();
    tree.printPostOrder();
    REQUIRE(true);
}

TEST_CASE("RBTree load missing file", "[rbtree][serialization]") {
    RBTree tree;
    REQUIRE_FALSE(tree.loadFromFile("nonexistent_rb.txt"));
    REQUIRE_FALSE(tree.loadBinary("nonexistent_rb.bin"));
}

// ==================== Chaintable ====================
TEST_CASE("Chaintable insert/get/remove", "[chaintable]") {
    Chaintable table(5);
    table.insert("key1", "val1"); table.insert("key2", "val2");
    REQUIRE(table.get("key1") == "val1");
    REQUIRE(table.get("key2") == "val2");
    table.remove("key1");
    REQUIRE(table.get("key1") == "NOT_FOUND");
}

TEST_CASE("Chaintable getSize counts entries", "[chaintable]") {
    Chaintable table(4);
    table.insert("a", "1"); table.insert("b", "2"); table.insert("c", "3");
    REQUIRE(table.getSize() >= 3);
}

TEST_CASE("Chaintable text serialization", "[chaintable][serialization]") {
    Chaintable table(5);
    table.insert("alpha", "1"); table.insert("beta", "2");
    string file = "test_chain.txt";
    REQUIRE(table.saveToFile(file));
    Chaintable loaded(5);
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.get("alpha") == "1");
    REQUIRE(loaded.get("beta") == "2");
    removeFile(file);
}

TEST_CASE("Chaintable binary serialization", "[chaintable][serialization]") {
    Chaintable table(5);
    table.insert("x", "10"); table.insert("y", "20");
    string file = "test_chain.bin";
    REQUIRE(table.saveBinary(file));
    Chaintable loaded(5);
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.get("x") == "10");
    REQUIRE(loaded.get("y") == "20");
    removeFile(file);
}

TEST_CASE("Chaintable print and swap", "[chaintable]") {
    Chaintable a(5), b(5);
    a.insert("a", "1"); b.insert("b", "2");
    a.print();
    a.swap(b);
    REQUIRE(a.get("b") == "2");
    REQUIRE(b.get("a") == "1");
}

TEST_CASE("Chaintable load missing file", "[chaintable][serialization]") {
    Chaintable table(5);
    REQUIRE_FALSE(table.loadFromFile("nonexistent_chain.txt"));
    REQUIRE_FALSE(table.loadBinary("nonexistent_chain.bin"));
}

// ==================== Cuckootable ====================
TEST_CASE("Cuckootable insert/get/remove", "[cuckoo]") {
    Cuckootable table(11);
    table.insert("k1", "v1"); table.insert("k2", "v2");
    REQUIRE(table.get("k1") == "v1");
    REQUIRE(table.get("k2") == "v2");
    table.remove("k1");
    REQUIRE(table.get("k1") == "NOT_FOUND");
}

TEST_CASE("Cuckootable update existing key", "[cuckoo]") {
    Cuckootable table(11);
    table.insert("k", "v1"); table.insert("k", "v2");
    REQUIRE(table.get("k") == "v2");
}

TEST_CASE("Cuckootable text serialization", "[cuckoo][serialization]") {
    Cuckootable table(11);
    table.insert("alpha", "1"); table.insert("beta", "2");
    string file = "test_cuckoo.txt";
    REQUIRE(table.saveToFile(file));
    Cuckootable loaded(11);
    REQUIRE(loaded.loadFromFile(file));
    REQUIRE(loaded.get("alpha") == "1");
    REQUIRE(loaded.get("beta") == "2");
    removeFile(file);
}

TEST_CASE("Cuckootable binary serialization", "[cuckoo][serialization]") {
    Cuckootable table(11);
    table.insert("x", "10"); table.insert("y", "20");
    string file = "test_cuckoo.bin";
    REQUIRE(table.saveBinary(file));
    Cuckootable loaded(11);
    REQUIRE(loaded.loadBinary(file));
    REQUIRE(loaded.get("x") == "10");
    REQUIRE(loaded.get("y") == "20");
    removeFile(file);
}

TEST_CASE("Cuckootable rehash on overflow", "[cuckoo]") {
    Cuckootable table(8);
    for (int i = 0; i < 100; ++i)
        table.insert("key" + to_string(i), "val" + to_string(i));
    for (int i = 0; i < 100; ++i)
        REQUIRE(table.get("key" + to_string(i)) == "val" + to_string(i));
}

TEST_CASE("Cuckootable print", "[cuckoo]") {
    Cuckootable table(8);
    table.insert("a", "1"); table.insert("b", "2");
    table.print();
    REQUIRE(true);
}

TEST_CASE("Cuckootable swap", "[cuckoo]") {
    Cuckootable a(8), b(8);
    a.insert("k1", "v1"); b.insert("k2", "v2");
    a.swap(b);
    REQUIRE(a.get("k2") == "v2");
    REQUIRE(b.get("k1") == "v1");
}

TEST_CASE("Cuckootable load missing file", "[cuckoo][serialization]") {
    Cuckootable table(8);
    REQUIRE_FALSE(table.loadFromFile("nonexistent_cuckoo.txt"));
    REQUIRE_FALSE(table.loadBinary("nonexistent_cuckoo.bin"));
}
