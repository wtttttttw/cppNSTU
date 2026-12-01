#include <gtest/gtest.h>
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
TEST(ArrayTest, CreateAndPushBack) {
    MyArray arr; arr.create();
    arr.push_back("a"); arr.push_back("b");
    EXPECT_EQ(arr.length(), 2);
    EXPECT_EQ(arr.get(0), "a");
    EXPECT_EQ(arr.get(1), "b");
}

TEST(ArrayTest, InsertAndRemoveAt) {
    MyArray arr; arr.create();
    arr.push_back("a"); arr.push_back("c");
    arr.insert_at(1, "b");
    EXPECT_EQ(arr.get(1), "b");
    arr.remove_at(1);
    EXPECT_EQ(arr.get(1), "c");
}

TEST(ArrayTest, OutOfBoundsGet) {
    MyArray arr; arr.create();
    EXPECT_EQ(arr.get(0), "ERROR: Index out of bounds");
    EXPECT_EQ(arr.get(-1), "ERROR: Index out of bounds");
}

TEST(ArrayTest, SetAndGrow) {
    MyArray arr; arr.create();
    for (int i = 0; i < 100; ++i) arr.push_back("v" + to_string(i));
    EXPECT_EQ(arr.length(), 100);
    arr.set(50, "changed");
    EXPECT_EQ(arr.get(50), "changed");
    EXPECT_EQ(arr.get(99), "v99");
}

TEST(ArrayTest, TextSerialization) {
    MyArray arr; arr.create();
    arr.push_back("one"); arr.push_back("two words"); arr.push_back("three");
    string file = "test_array.txt";
    EXPECT_TRUE(arr.saveToFile(file));
    MyArray loaded;
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_EQ(loaded.length(), 3);
    EXPECT_EQ(loaded.get(0), "one");
    EXPECT_EQ(loaded.get(1), "two words");
    EXPECT_EQ(loaded.get(2), "three");
    removeFile(file);
}

TEST(ArrayTest, BinarySerialization) {
    MyArray arr; arr.create();
    arr.push_back("alpha"); arr.push_back("beta gamma");
    string file = "test_array.bin";
    EXPECT_TRUE(arr.saveBinary(file));
    MyArray loaded;
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_EQ(loaded.length(), 2);
    EXPECT_EQ(loaded.get(0), "alpha");
    EXPECT_EQ(loaded.get(1), "beta gamma");
    removeFile(file);
}

TEST(ArrayTest, LoadWrongTypeFails) {
    MyArray arr; arr.create(); arr.push_back("x");
    string file = "test_array_wrong.txt";
    EXPECT_TRUE(arr.saveToFile(file));
    ForwardList list;
    EXPECT_FALSE(list.loadFromFile(file));
    removeFile(file);
}

TEST(ArrayTest, SwapAndPrint) {
    MyArray a, b; a.create(); b.create();
    a.push_back("x"); b.push_back("y");
    a.swap(b);
    EXPECT_EQ(a.get(0), "y");
    EXPECT_EQ(b.get(0), "x");
}

TEST(ArrayTest, LoadMissingFile) {
    MyArray arr; arr.create();
    EXPECT_FALSE(arr.loadFromFile("nonexistent_array.txt"));
    EXPECT_FALSE(arr.loadBinary("nonexistent_array.bin"));
}

// ==================== ForwardList ====================
TEST(ForwardListTest, PushAndFind) {
    ForwardList list;
    list.push_back("a"); list.push_back("b"); list.push_front("z");
    EXPECT_EQ(list.get_first(), "z");
    EXPECT_EQ(list.get_last(), "b");
    EXPECT_TRUE(list.find("a"));
    EXPECT_FALSE(list.find("missing"));
}

TEST(ForwardListTest, RemoveAndPop) {
    ForwardList list;
    list.push_back("a"); list.push_back("b"); list.push_back("c");
    list.remove("b");
    EXPECT_FALSE(list.find("b"));
    list.pop_front();
    EXPECT_EQ(list.get_first(), "c");
    list.pop_back();
    EXPECT_EQ(list.get_first(), "EMPTY");
}

TEST(ForwardListTest, InsertBeforeAfter) {
    ForwardList list;
    list.push_back("b");
    list.insert_before("b", "a");
    list.insert_after("b", "c");
    EXPECT_EQ(list.get_first(), "a");
    EXPECT_EQ(list.get_last(), "c");
}

TEST(ForwardListTest, TextSerialization) {
    ForwardList list;
    list.push_back("one"); list.push_back("two"); list.push_back("three");
    string file = "test_forward.txt";
    EXPECT_TRUE(list.saveToFile(file));
    ForwardList loaded;
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_EQ(loaded.get_first(), "one");
    EXPECT_EQ(loaded.get_last(), "three");
    EXPECT_TRUE(loaded.find("two"));
    removeFile(file);
}

TEST(ForwardListTest, BinarySerialization) {
    ForwardList list;
    list.push_back("x"); list.push_back("y z");
    string file = "test_forward.bin";
    EXPECT_TRUE(list.saveBinary(file));
    ForwardList loaded;
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_EQ(loaded.get_first(), "x");
    EXPECT_EQ(loaded.get_last(), "y z");
    removeFile(file);
}

TEST(ForwardListTest, SwapAndPrint) {
    ForwardList a, b;
    a.push_back("x"); b.push_back("y");
    a.print();
    a.swap(b);
    EXPECT_EQ(a.get_first(), "y");
    EXPECT_EQ(b.get_first(), "x");
}

TEST(ForwardListTest, LoadMissingFile) {
    ForwardList list;
    EXPECT_FALSE(list.loadFromFile("nonexistent_fwd.txt"));
    EXPECT_FALSE(list.loadBinary("nonexistent_fwd.bin"));
}

// ==================== DoubleList ====================
TEST(DoubleListTest, PushFrontBack) {
    DoubleList list;
    list.push_back("b"); list.push_front("a");
    EXPECT_EQ(list.get_first(), "a");
    EXPECT_EQ(list.get_last(), "b");
}

TEST(DoubleListTest, InsertAndRemove) {
    DoubleList list;
    list.push_back("b");
    list.insert_before("b", "a");
    list.insert_after("b", "c");
    EXPECT_EQ(list.get_first(), "a");
    EXPECT_EQ(list.get_last(), "c");
    list.remove("b");
    EXPECT_FALSE(list.find("b"));
}

TEST(DoubleListTest, TextSerialization) {
    DoubleList list;
    list.push_back("first"); list.push_back("second");
    string file = "test_double.txt";
    EXPECT_TRUE(list.saveToFile(file));
    DoubleList loaded;
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_EQ(loaded.get_first(), "first");
    EXPECT_EQ(loaded.get_last(), "second");
    removeFile(file);
}

TEST(DoubleListTest, BinarySerialization) {
    DoubleList list;
    list.push_back("p"); list.push_back("q r");
    string file = "test_double.bin";
    EXPECT_TRUE(list.saveBinary(file));
    DoubleList loaded;
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_EQ(loaded.get_first(), "p");
    EXPECT_EQ(loaded.get_last(), "q r");
    removeFile(file);
}

TEST(DoubleListTest, SwapAndPrint) {
    DoubleList a, b;
    a.push_back("x"); b.push_back("y");
    a.print();
    a.swap(b);
    EXPECT_EQ(a.get_first(), "y");
    EXPECT_EQ(b.get_first(), "x");
}

TEST(DoubleListTest, LoadMissingFile) {
    DoubleList list;
    EXPECT_FALSE(list.loadFromFile("nonexistent_dbl.txt"));
    EXPECT_FALSE(list.loadBinary("nonexistent_dbl.bin"));
}

// ==================== MyStack (НЕ ШАБЛОННЫЙ, только string) ====================
TEST(StackTest, PushPopPeek) {
    MyStack s; s.create();
    s.push("hello"); s.push("world");
    EXPECT_EQ(s.peek(), "world");
    EXPECT_EQ(s.pop(), "world");
    EXPECT_EQ(s.pop(), "hello");
    EXPECT_TRUE(s.empty());
}

TEST(StackTest, EmptyPopReturnsEmptyString) {
    MyStack s; s.create();
    EXPECT_EQ(s.pop(), "");
    EXPECT_EQ(s.peek(), "");
}

TEST(StackTest, TextSerialization) {
    MyStack s; s.create();
    s.push("a"); s.push("b c");
    string file = "test_stack.txt";
    EXPECT_TRUE(s.saveToFile(file));
    MyStack loaded;
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_EQ(loaded.getSize(), 2);
    EXPECT_EQ(loaded.pop(), "b c");
    EXPECT_EQ(loaded.pop(), "a");
    removeFile(file);
}

TEST(StackTest, BinarySerialization) {
    MyStack s; s.create();
    s.push("x"); s.push("y z");
    string file = "test_stack.bin";
    EXPECT_TRUE(s.saveBinary(file));
    MyStack loaded;
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_EQ(loaded.pop(), "y z");
    EXPECT_EQ(loaded.pop(), "x");
    removeFile(file);
}

TEST(StackTest, SwapAndPrint) {
    MyStack a, b; a.create(); b.create();
    a.push("x"); b.push("y");
    a.print();
    a.swap(b);
    EXPECT_EQ(a.pop(), "y");
    EXPECT_EQ(b.pop(), "x");
}

TEST(StackTest, LoadMissingFile) {
    MyStack s; s.create();
    EXPECT_FALSE(s.loadFromFile("nonexistent_stack.txt"));
    EXPECT_FALSE(s.loadBinary("nonexistent_stack.bin"));
}

TEST(StackTest, GrowAndMultipleOperations) {
    MyStack s; s.create();
    for (int i = 0; i < 50; ++i) s.push("v" + to_string(i));
    EXPECT_EQ(s.getSize(), 50);
    EXPECT_EQ(s.pop(), "v49");
    EXPECT_EQ(s.getSize(), 49);
}

// ==================== MyQueue ====================
TEST(QueueTest, PushPopPeek) {
    MyQueue q; q.create();
    q.push("1"); q.push("2");
    EXPECT_EQ(q.peek(), "1");
    EXPECT_EQ(q.pop(), "1");
    EXPECT_EQ(q.pop(), "2");
    EXPECT_EQ(q.pop(), "EMPTY");
}

TEST(QueueTest, GrowAndPreserveOrder) {
    MyQueue q; q.create();
    for (int i = 0; i < 50; ++i) q.push(to_string(i));
    for (int i = 0; i < 50; ++i) EXPECT_EQ(q.pop(), to_string(i));
}

TEST(QueueTest, TextSerialization) {
    MyQueue q; q.create();
    q.push("first"); q.push("second word");
    string file = "test_queue.txt";
    EXPECT_TRUE(q.saveToFile(file));
    MyQueue loaded;
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_EQ(loaded.pop(), "first");
    EXPECT_EQ(loaded.pop(), "second word");
    removeFile(file);
}

TEST(QueueTest, BinarySerialization) {
    MyQueue q; q.create();
    q.push("a"); q.push("b c");
    string file = "test_queue.bin";
    EXPECT_TRUE(q.saveBinary(file));
    MyQueue loaded;
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_EQ(loaded.pop(), "a");
    EXPECT_EQ(loaded.pop(), "b c");
    removeFile(file);
}

TEST(QueueTest, SwapAndPrint) {
    MyQueue a, b; a.create(); b.create();
    a.push("x"); b.push("y");
    a.print();
    a.swap(b);
    EXPECT_EQ(a.pop(), "y");
    EXPECT_EQ(b.pop(), "x");
}

TEST(QueueTest, LoadMissingFile) {
    MyQueue q; q.create();
    EXPECT_FALSE(q.loadFromFile("nonexistent_queue.txt"));
    EXPECT_FALSE(q.loadBinary("nonexistent_queue.bin"));
}

// ==================== RBTree ====================
TEST(RBTreeTest, InsertAndFind) {
    RBTree tree;
    tree.insert("10"); tree.insert("20"); tree.insert("5");
    EXPECT_TRUE(tree.find("10"));
    EXPECT_TRUE(tree.find("20"));
    EXPECT_TRUE(tree.find("5"));
    EXPECT_FALSE(tree.find("99"));
}

TEST(RBTreeTest, DuplicateInsertIgnored) {
    RBTree tree;
    tree.insert("10"); tree.insert("10");
    EXPECT_TRUE(tree.find("10"));
}

TEST(RBTreeTest, RemoveLeafAndRoot) {
    RBTree tree;
    tree.insert("10"); tree.insert("5"); tree.insert("15");
    tree.remove("5");
    EXPECT_FALSE(tree.find("5"));
    EXPECT_TRUE(tree.find("10"));
    tree.remove("10");
    EXPECT_FALSE(tree.find("10"));
    EXPECT_TRUE(tree.find("15"));
}

TEST(RBTreeTest, InvalidKeyIgnored) {
    RBTree tree;
    tree.insert("abc");
    EXPECT_FALSE(tree.find("abc"));
}

TEST(RBTreeTest, TextSerialization) {
    RBTree tree;
    tree.insert("10"); tree.insert("5"); tree.insert("15"); tree.insert("3");
    string file = "test_rbtree.txt";
    EXPECT_TRUE(tree.saveToFile(file));
    RBTree loaded;
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_TRUE(loaded.find("10"));
    EXPECT_TRUE(loaded.find("5"));
    EXPECT_TRUE(loaded.find("15"));
    EXPECT_TRUE(loaded.find("3"));
    EXPECT_FALSE(loaded.find("99"));
    removeFile(file);
}

TEST(RBTreeTest, BinarySerialization) {
    RBTree tree;
    tree.insert("100"); tree.insert("50"); tree.insert("150");
    string file = "test_rbtree.bin";
    EXPECT_TRUE(tree.saveBinary(file));
    RBTree loaded;
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_TRUE(loaded.find("100"));
    EXPECT_TRUE(loaded.find("50"));
    EXPECT_TRUE(loaded.find("150"));
    removeFile(file);
}

TEST(RBTreeTest, ComplexRemove) {
    RBTree tree;
    for (int i = 1; i <= 15; ++i) tree.insert(to_string(i));
    tree.remove("8"); tree.remove("4"); tree.remove("12");
    EXPECT_FALSE(tree.find("8"));
    EXPECT_FALSE(tree.find("4"));
    EXPECT_FALSE(tree.find("12"));
    EXPECT_TRUE(tree.find("1"));
    EXPECT_TRUE(tree.find("15"));
    EXPECT_TRUE(tree.find("7"));
}

TEST(RBTreeTest, Print) {
    RBTree tree;
    tree.insert("10"); tree.insert("5");
    tree.printPreOrder();
    tree.printInOrder();
    tree.printPostOrder();
    EXPECT_TRUE(true);
}

TEST(RBTreeTest, LoadMissingFile) {
    RBTree tree;
    EXPECT_FALSE(tree.loadFromFile("nonexistent_rb.txt"));
    EXPECT_FALSE(tree.loadBinary("nonexistent_rb.bin"));
}

// ==================== Chaintable ====================
TEST(ChaintableTest, InsertGetRemove) {
    Chaintable table(5);
    table.insert("key1", "val1"); table.insert("key2", "val2");
    EXPECT_EQ(table.get("key1"), "val1");
    EXPECT_EQ(table.get("key2"), "val2");
    table.remove("key1");
    EXPECT_EQ(table.get("key1"), "NOT_FOUND");
}

TEST(ChaintableTest, GetSizeCountsAllEntries) {
    Chaintable table(4);
    table.insert("a", "1"); table.insert("b", "2"); table.insert("c", "3");
    EXPECT_GE(table.getSize(), 3);
}

TEST(ChaintableTest, TextSerialization) {
    Chaintable table(5);
    table.insert("alpha", "1"); table.insert("beta", "2");
    string file = "test_chain.txt";
    EXPECT_TRUE(table.saveToFile(file));
    Chaintable loaded(5);
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_EQ(loaded.get("alpha"), "1");
    EXPECT_EQ(loaded.get("beta"), "2");
    removeFile(file);
}

TEST(ChaintableTest, BinarySerialization) {
    Chaintable table(5);
    table.insert("x", "10"); table.insert("y", "20");
    string file = "test_chain.bin";
    EXPECT_TRUE(table.saveBinary(file));
    Chaintable loaded(5);
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_EQ(loaded.get("x"), "10");
    EXPECT_EQ(loaded.get("y"), "20");
    removeFile(file);
}

TEST(ChaintableTest, PrintAndSwap) {
    Chaintable a(5), b(5);
    a.insert("a", "1"); b.insert("b", "2");
    a.print();
    a.swap(b);
    EXPECT_EQ(a.get("b"), "2");
    EXPECT_EQ(b.get("a"), "1");
}

TEST(ChaintableTest, LoadMissingFile) {
    Chaintable table(5);
    EXPECT_FALSE(table.loadFromFile("nonexistent_chain.txt"));
    EXPECT_FALSE(table.loadBinary("nonexistent_chain.bin"));
}

// ==================== Cuckootable ====================
TEST(CuckootableTest, InsertGetRemove) {
    Cuckootable table(11);
    table.insert("k1", "v1"); table.insert("k2", "v2");
    EXPECT_EQ(table.get("k1"), "v1");
    EXPECT_EQ(table.get("k2"), "v2");
    table.remove("k1");
    EXPECT_EQ(table.get("k1"), "NOT_FOUND");
}

TEST(CuckootableTest, UpdateExistingKey) {
    Cuckootable table(11);
    table.insert("k", "v1"); table.insert("k", "v2");
    EXPECT_EQ(table.get("k"), "v2");
}

TEST(CuckootableTest, TextSerialization) {
    Cuckootable table(11);
    table.insert("alpha", "1"); table.insert("beta", "2");
    string file = "test_cuckoo.txt";
    EXPECT_TRUE(table.saveToFile(file));
    Cuckootable loaded(11);
    EXPECT_TRUE(loaded.loadFromFile(file));
    EXPECT_EQ(loaded.get("alpha"), "1");
    EXPECT_EQ(loaded.get("beta"), "2");
    removeFile(file);
}

TEST(CuckootableTest, BinarySerialization) {
    Cuckootable table(11);
    table.insert("x", "10"); table.insert("y", "20");
    string file = "test_cuckoo.bin";
    EXPECT_TRUE(table.saveBinary(file));
    Cuckootable loaded(11);
    EXPECT_TRUE(loaded.loadBinary(file));
    EXPECT_EQ(loaded.get("x"), "10");
    EXPECT_EQ(loaded.get("y"), "20");
    removeFile(file);
}

TEST(CuckootableTest, RehashOnOverflow) {
    Cuckootable table(8);
    for (int i = 0; i < 100; ++i)
        table.insert("key" + to_string(i), "val" + to_string(i));
    for (int i = 0; i < 100; ++i)
        EXPECT_EQ(table.get("key" + to_string(i)), "val" + to_string(i));
}

TEST(CuckootableTest, Print) {
    Cuckootable table(8);
    table.insert("a", "1"); table.insert("b", "2");
    table.print();
    EXPECT_TRUE(true);
}

TEST(CuckootableTest, Swap) {
    Cuckootable a(8), b(8);
    a.insert("k1", "v1"); b.insert("k2", "v2");
    a.swap(b);
    EXPECT_EQ(a.get("k2"), "v2");
    EXPECT_EQ(b.get("k1"), "v1");
}

TEST(CuckootableTest, LoadMissingFile) {
    Cuckootable table(8);
    EXPECT_FALSE(table.loadFromFile("nonexistent_cuckoo.txt"));
    EXPECT_FALSE(table.loadBinary("nonexistent_cuckoo.bin"));
}
