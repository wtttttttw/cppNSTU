#define BOOST_TEST_MODULE DataStructuresTests
#include <boost/test/included/unit_test.hpp>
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
#include <vector>
using namespace std;

static void removeFile(const string& name) {
    std::remove(name.c_str());
}

// ==================== MyArray ====================
BOOST_AUTO_TEST_SUITE(ArraySuite)

BOOST_AUTO_TEST_CASE(CreateAndPushBack) {
    MyArray arr;
    arr.create();
    arr.push_back("a");
    arr.push_back("b");
    BOOST_TEST(arr.length() == 2);
    BOOST_TEST(arr.get(0) == "a");
    BOOST_TEST(arr.get(1) == "b");
}

BOOST_AUTO_TEST_CASE(InsertAndRemoveAt) {
    MyArray arr;
    arr.create();
    arr.push_back("a");
    arr.push_back("c");
    arr.insert_at(1, "b");
    BOOST_TEST(arr.get(1) == "b");
    arr.remove_at(1);
    BOOST_TEST(arr.get(1) == "c");
}

BOOST_AUTO_TEST_CASE(OutOfBoundsGet) {
    MyArray arr;
    arr.create();
    BOOST_TEST(arr.get(0) == "ERROR: Index out of bounds");
    BOOST_TEST(arr.get(-1) == "ERROR: Index out of bounds");
}

BOOST_AUTO_TEST_CASE(SetAndGrow) {
    MyArray arr;
    arr.create();
    for (int i = 0; i < 100; ++i) arr.push_back("v" + to_string(i));
    BOOST_TEST(arr.length() == 100);
    arr.set(50, "changed");
    BOOST_TEST(arr.get(50) == "changed");
    BOOST_TEST(arr.get(99) == "v99");
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    MyArray arr;
    arr.create();
    arr.push_back("one");
    arr.push_back("two words");
    arr.push_back("three");
    string file = "test_array.txt";
    BOOST_TEST(arr.saveToFile(file));
    MyArray loaded;
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.length() == 3);
    BOOST_TEST(loaded.get(0) == "one");
    BOOST_TEST(loaded.get(1) == "two words");
    BOOST_TEST(loaded.get(2) == "three");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    MyArray arr;
    arr.create();
    arr.push_back("alpha");
    arr.push_back("beta gamma");
    string file = "test_array.bin";
    BOOST_TEST(arr.saveBinary(file));
    MyArray loaded;
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.length() == 2);
    BOOST_TEST(loaded.get(0) == "alpha");
    BOOST_TEST(loaded.get(1) == "beta gamma");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(LoadWrongTypeFails) {
    MyArray arr;
    arr.create();
    arr.push_back("x");
    string file = "test_array_wrong.txt";
    BOOST_TEST(arr.saveToFile(file));
    ForwardList list;
    BOOST_TEST(!list.loadFromFile(file));
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(SwapAndPrint) {
    MyArray a, b;
    a.create(); b.create();
    a.push_back("x");
    b.push_back("y");
    a.swap(b);
    BOOST_TEST(a.get(0) == "y");
    BOOST_TEST(b.get(0) == "x");
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    MyArray arr;
    arr.create();
    BOOST_TEST(!arr.loadFromFile("nonexistent_array.txt"));
    BOOST_TEST(!arr.loadBinary("nonexistent_array.bin"));
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== ForwardList ====================
BOOST_AUTO_TEST_SUITE(ForwardListSuite)

BOOST_AUTO_TEST_CASE(PushAndFind) {
    ForwardList list;
    list.push_back("a");
    list.push_back("b");
    list.push_front("z");
    BOOST_TEST(list.get_first() == "z");
    BOOST_TEST(list.get_last() == "b");
    BOOST_TEST(list.find("a"));
    BOOST_TEST(!list.find("missing"));
}

BOOST_AUTO_TEST_CASE(RemoveAndPop) {
    ForwardList list;
    list.push_back("a");
    list.push_back("b");
    list.push_back("c");
    list.remove("b");
    BOOST_TEST(!list.find("b"));
    list.pop_front();
    BOOST_TEST(list.get_first() == "c");
    list.pop_back();
    BOOST_TEST(list.get_first() == "EMPTY");
}

BOOST_AUTO_TEST_CASE(InsertBeforeAfter) {
    ForwardList list;
    list.push_back("b");
    list.insert_before("b", "a");
    list.insert_after("b", "c");
    BOOST_TEST(list.get_first() == "a");
    BOOST_TEST(list.get_last() == "c");
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    ForwardList list;
    list.push_back("one");
    list.push_back("two");
    list.push_back("three");
    string file = "test_forward.txt";
    BOOST_TEST(list.saveToFile(file));
    ForwardList loaded;
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.get_first() == "one");
    BOOST_TEST(loaded.get_last() == "three");
    BOOST_TEST(loaded.find("two"));
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    ForwardList list;
    list.push_back("x");
    list.push_back("y z");
    string file = "test_forward.bin";
    BOOST_TEST(list.saveBinary(file));
    ForwardList loaded;
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.get_first() == "x");
    BOOST_TEST(loaded.get_last() == "y z");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(SwapAndPrint) {
    ForwardList a, b;
    a.push_back("x");
    b.push_back("y");
    a.print();
    a.swap(b);
    BOOST_TEST(a.get_first() == "y");
    BOOST_TEST(b.get_first() == "x");
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    ForwardList list;
    BOOST_TEST(!list.loadFromFile("nonexistent_fwd.txt"));
    BOOST_TEST(!list.loadBinary("nonexistent_fwd.bin"));
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== DoubleList ====================
BOOST_AUTO_TEST_SUITE(DoubleListSuite)

BOOST_AUTO_TEST_CASE(PushFrontBack) {
    DoubleList list;
    list.push_back("b");
    list.push_front("a");
    BOOST_TEST(list.get_first() == "a");
    BOOST_TEST(list.get_last() == "b");
}

BOOST_AUTO_TEST_CASE(InsertAndRemove) {
    DoubleList list;
    list.push_back("b");
    list.insert_before("b", "a");
    list.insert_after("b", "c");
    BOOST_TEST(list.get_first() == "a");
    BOOST_TEST(list.get_last() == "c");
    list.remove("b");
    BOOST_TEST(!list.find("b"));
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    DoubleList list;
    list.push_back("first");
    list.push_back("second");
    string file = "test_double.txt";
    BOOST_TEST(list.saveToFile(file));
    DoubleList loaded;
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.get_first() == "first");
    BOOST_TEST(loaded.get_last() == "second");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    DoubleList list;
    list.push_back("p");
    list.push_back("q r");
    string file = "test_double.bin";
    BOOST_TEST(list.saveBinary(file));
    DoubleList loaded;
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.get_first() == "p");
    BOOST_TEST(loaded.get_last() == "q r");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(SwapAndPrint) {
    DoubleList a, b;
    a.push_back("x");
    b.push_back("y");
    a.print();
    a.swap(b);
    BOOST_TEST(a.get_first() == "y");
    BOOST_TEST(b.get_first() == "x");
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    DoubleList list;
    BOOST_TEST(!list.loadFromFile("nonexistent_dbl.txt"));
    BOOST_TEST(!list.loadBinary("nonexistent_dbl.bin"));
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== MyStack (НЕ ШАБЛОННЫЙ, только string) ====================
BOOST_AUTO_TEST_SUITE(StackSuite)

BOOST_AUTO_TEST_CASE(PushPopPeek) {
    MyStack s;
    s.create();
    s.push("hello");
    s.push("world");
    BOOST_TEST(s.peek() == "world");
    BOOST_TEST(s.pop() == "world");
    BOOST_TEST(s.pop() == "hello");
    BOOST_TEST(s.empty());
}

BOOST_AUTO_TEST_CASE(EmptyPopReturnsEmptyString) {
    MyStack s;
    s.create();
    BOOST_TEST(s.pop() == "");
    BOOST_TEST(s.peek() == "");
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    MyStack s;
    s.create();
    s.push("a");
    s.push("b c");
    string file = "test_stack.txt";
    BOOST_TEST(s.saveToFile(file));
    MyStack loaded;
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.getSize() == 2);
    BOOST_TEST(loaded.pop() == "b c");
    BOOST_TEST(loaded.pop() == "a");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    MyStack s;
    s.create();
    s.push("x");
    s.push("y z");
    string file = "test_stack.bin";
    BOOST_TEST(s.saveBinary(file));
    MyStack loaded;
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.pop() == "y z");
    BOOST_TEST(loaded.pop() == "x");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(SwapAndPrint) {
    MyStack a, b;
    a.create(); b.create();
    a.push("x");
    b.push("y");
    a.print();
    a.swap(b);
    BOOST_TEST(a.pop() == "y");
    BOOST_TEST(b.pop() == "x");
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    MyStack s;
    s.create();
    BOOST_TEST(!s.loadFromFile("nonexistent_stack.txt"));
    BOOST_TEST(!s.loadBinary("nonexistent_stack.bin"));
}

BOOST_AUTO_TEST_CASE(GrowAndMultipleOperations) {
    MyStack s;
    s.create();
    for (int i = 0; i < 50; ++i) s.push("v" + to_string(i));
    BOOST_TEST(s.getSize() == 50);
    BOOST_TEST(s.pop() == "v49");
    BOOST_TEST(s.getSize() == 49);
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== MyQueue ====================
BOOST_AUTO_TEST_SUITE(QueueSuite)

BOOST_AUTO_TEST_CASE(PushPopPeek) {
    MyQueue q;
    q.create();
    q.push("1");
    q.push("2");
    BOOST_TEST(q.peek() == "1");
    BOOST_TEST(q.pop() == "1");
    BOOST_TEST(q.pop() == "2");
    BOOST_TEST(q.pop() == "EMPTY");
}

BOOST_AUTO_TEST_CASE(GrowAndPreserveOrder) {
    MyQueue q;
    q.create();
    for (int i = 0; i < 50; ++i) q.push(to_string(i));
    for (int i = 0; i < 50; ++i) BOOST_TEST(q.pop() == to_string(i));
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    MyQueue q;
    q.create();
    q.push("first");
    q.push("second word");
    string file = "test_queue.txt";
    BOOST_TEST(q.saveToFile(file));
    MyQueue loaded;
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.pop() == "first");
    BOOST_TEST(loaded.pop() == "second word");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    MyQueue q;
    q.create();
    q.push("a");
    q.push("b c");
    string file = "test_queue.bin";
    BOOST_TEST(q.saveBinary(file));
    MyQueue loaded;
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.pop() == "a");
    BOOST_TEST(loaded.pop() == "b c");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(SwapAndPrint) {
    MyQueue a, b;
    a.create(); b.create();
    a.push("x");
    b.push("y");
    a.print();
    a.swap(b);
    BOOST_TEST(a.pop() == "y");
    BOOST_TEST(b.pop() == "x");
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    MyQueue q;
    q.create();
    BOOST_TEST(!q.loadFromFile("nonexistent_queue.txt"));
    BOOST_TEST(!q.loadBinary("nonexistent_queue.bin"));
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== RBTree ====================
BOOST_AUTO_TEST_SUITE(RBTreeSuite)

BOOST_AUTO_TEST_CASE(InsertAndFind) {
    RBTree tree;
    tree.insert("10");
    tree.insert("20");
    tree.insert("5");
    BOOST_TEST(tree.find("10"));
    BOOST_TEST(tree.find("20"));
    BOOST_TEST(tree.find("5"));
    BOOST_TEST(!tree.find("99"));
}

BOOST_AUTO_TEST_CASE(DuplicateInsertIgnored) {
    RBTree tree;
    tree.insert("10");
    tree.insert("10");
    BOOST_TEST(tree.find("10"));
}

BOOST_AUTO_TEST_CASE(RemoveLeafAndRoot) {
    RBTree tree;
    tree.insert("10");
    tree.insert("5");
    tree.insert("15");
    tree.remove("5");
    BOOST_TEST(!tree.find("5"));
    BOOST_TEST(tree.find("10"));
    tree.remove("10");
    BOOST_TEST(!tree.find("10"));
    BOOST_TEST(tree.find("15"));
}

BOOST_AUTO_TEST_CASE(InvalidKeyIgnored) {
    RBTree tree;
    tree.insert("abc");
    BOOST_TEST(!tree.find("abc"));
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    RBTree tree;
    tree.insert("10");
    tree.insert("5");
    tree.insert("15");
    tree.insert("3");
    string file = "test_rbtree.txt";
    BOOST_TEST(tree.saveToFile(file));
    RBTree loaded;
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.find("10"));
    BOOST_TEST(loaded.find("5"));
    BOOST_TEST(loaded.find("15"));
    BOOST_TEST(loaded.find("3"));
    BOOST_TEST(!loaded.find("99"));
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    RBTree tree;
    tree.insert("100");
    tree.insert("50");
    tree.insert("150");
    string file = "test_rbtree.bin";
    BOOST_TEST(tree.saveBinary(file));
    RBTree loaded;
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.find("100"));
    BOOST_TEST(loaded.find("50"));
    BOOST_TEST(loaded.find("150"));
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(ComplexRemove) {
    RBTree tree;
    for (int i = 1; i <= 15; ++i) tree.insert(to_string(i));
    tree.remove("8");
    tree.remove("4");
    tree.remove("12");
    BOOST_TEST(!tree.find("8"));
    BOOST_TEST(!tree.find("4"));
    BOOST_TEST(!tree.find("12"));
    BOOST_TEST(tree.find("1"));
    BOOST_TEST(tree.find("15"));
    BOOST_TEST(tree.find("7"));
}

BOOST_AUTO_TEST_CASE(Print) {
    RBTree tree;
    tree.insert("10");
    tree.insert("5");
    tree.printPreOrder();
    tree.printInOrder();
    tree.printPostOrder();
    BOOST_TEST(true);
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    RBTree tree;
    BOOST_TEST(!tree.loadFromFile("nonexistent_rb.txt"));
    BOOST_TEST(!tree.loadBinary("nonexistent_rb.bin"));
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== Chaintable ====================
BOOST_AUTO_TEST_SUITE(ChaintableSuite)

BOOST_AUTO_TEST_CASE(InsertGetRemove) {
    Chaintable table(5);
    table.insert("key1", "val1");
    table.insert("key2", "val2");
    BOOST_TEST(table.get("key1") == "val1");
    BOOST_TEST(table.get("key2") == "val2");
    table.remove("key1");
    BOOST_TEST(table.get("key1") == "NOT_FOUND");
}

BOOST_AUTO_TEST_CASE(GetSizeCountsAllEntries) {
    Chaintable table(4);
    table.insert("a", "1");
    table.insert("b", "2");
    table.insert("c", "3");
    BOOST_TEST(table.getSize() >= 3);
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    Chaintable table(5);
    table.insert("alpha", "1");
    table.insert("beta", "2");
    string file = "test_chain.txt";
    BOOST_TEST(table.saveToFile(file));
    Chaintable loaded(5);
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.get("alpha") == "1");
    BOOST_TEST(loaded.get("beta") == "2");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    Chaintable table(5);
    table.insert("x", "10");
    table.insert("y", "20");
    string file = "test_chain.bin";
    BOOST_TEST(table.saveBinary(file));
    Chaintable loaded(5);
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.get("x") == "10");
    BOOST_TEST(loaded.get("y") == "20");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(PrintAndSwap) {
    Chaintable a(5), b(5);
    a.insert("a", "1");
    b.insert("b", "2");
    a.print();
    a.swap(b);
    BOOST_TEST(a.get("b") == "2");
    BOOST_TEST(b.get("a") == "1");
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    Chaintable table(5);
    BOOST_TEST(!table.loadFromFile("nonexistent_chain.txt"));
    BOOST_TEST(!table.loadBinary("nonexistent_chain.bin"));
}

BOOST_AUTO_TEST_SUITE_END()

// ==================== Cuckootable ====================
BOOST_AUTO_TEST_SUITE(CuckootableSuite)

BOOST_AUTO_TEST_CASE(InsertGetRemove) {
    Cuckootable table(11);
    table.insert("k1", "v1");
    table.insert("k2", "v2");
    BOOST_TEST(table.get("k1") == "v1");
    BOOST_TEST(table.get("k2") == "v2");
    table.remove("k1");
    BOOST_TEST(table.get("k1") == "NOT_FOUND");
}

BOOST_AUTO_TEST_CASE(UpdateExistingKey) {
    Cuckootable table(11);
    table.insert("k", "v1");
    table.insert("k", "v2");
    BOOST_TEST(table.get("k") == "v2");
}

BOOST_AUTO_TEST_CASE(TextSerialization) {
    Cuckootable table(11);
    table.insert("alpha", "1");
    table.insert("beta", "2");
    string file = "test_cuckoo.txt";
    BOOST_TEST(table.saveToFile(file));
    Cuckootable loaded(11);
    BOOST_TEST(loaded.loadFromFile(file));
    BOOST_TEST(loaded.get("alpha") == "1");
    BOOST_TEST(loaded.get("beta") == "2");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(BinarySerialization) {
    Cuckootable table(11);
    table.insert("x", "10");
    table.insert("y", "20");
    string file = "test_cuckoo.bin";
    BOOST_TEST(table.saveBinary(file));
    Cuckootable loaded(11);
    BOOST_TEST(loaded.loadBinary(file));
    BOOST_TEST(loaded.get("x") == "10");
    BOOST_TEST(loaded.get("y") == "20");
    removeFile(file);
}

BOOST_AUTO_TEST_CASE(RehashOnOverflow) {
    Cuckootable table(8);
    for (int i = 0; i < 100; ++i) {
        table.insert("key" + to_string(i), "val" + to_string(i));
    }
    for (int i = 0; i < 100; ++i) {
        BOOST_TEST(table.get("key" + to_string(i)) == "val" + to_string(i));
    }
}

BOOST_AUTO_TEST_CASE(Print) {
    Cuckootable table(8);
    table.insert("a", "1");
    table.insert("b", "2");
    table.print();
    BOOST_TEST(true);
}

BOOST_AUTO_TEST_CASE(Swap) {
    Cuckootable a(8), b(8);
    a.insert("k1", "v1");
    b.insert("k2", "v2");
    a.swap(b);
    BOOST_TEST(a.get("k2") == "v2");
    BOOST_TEST(b.get("k1") == "v1");
}

BOOST_AUTO_TEST_CASE(LoadMissingFile) {
    Cuckootable table(8);
    BOOST_TEST(!table.loadFromFile("nonexistent_cuckoo.txt"));
    BOOST_TEST(!table.loadBinary("nonexistent_cuckoo.bin"));
}

BOOST_AUTO_TEST_SUITE_END()
