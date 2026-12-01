#include <benchmark/benchmark.h>
#include "array.h"
#include "linkedList.h"
#include "doublyList.h"
#include "stack.h"
#include "Queue.h"
#include "Rbtree.h"
#include "Chaintable.h"
#include "Cuckootable.h"
#include <string>
#include <vector>
using namespace std;

// ---------- MyArray ----------
static void ArrayRead(benchmark::State& state) {
    MyArray arr; arr.create();
    int n = state.range(0);
    for (int i = 0; i < n; ++i) arr.push_back("value");
    for (auto _ : state) benchmark::DoNotOptimize(arr.get(n / 2));
}
BENCHMARK(ArrayRead)->Arg(100)->Arg(1000)->Arg(10000);

// ---------- ForwardList ----------
static void ForwardRead(benchmark::State& state) {
    ForwardList list;
    int n = state.range(0);
    for (int i = 0; i < n; ++i) list.push_back("value");
    for (auto _ : state) benchmark::DoNotOptimize(list.get_first());
}
BENCHMARK(ForwardRead)->Arg(100)->Arg(1000)->Arg(10000);

static void ForwardFind(benchmark::State& state) {
    ForwardList list;
    int n = state.range(0);
    for (int i = 0; i < n; ++i) list.push_back("v" + to_string(i));
    string target = "v" + to_string(n / 2);
    for (auto _ : state) benchmark::DoNotOptimize(list.find(target));
}
BENCHMARK(ForwardFind)->Arg(100)->Arg(1000)->Arg(10000);

// ---------- DoubleList ----------
static void DoublyRead(benchmark::State& state) {
    DoubleList list;
    int n = state.range(0);
    for (int i = 0; i < n; ++i) list.push_back("value");
    for (auto _ : state) benchmark::DoNotOptimize(list.get_first());
}
BENCHMARK(DoublyRead)->Arg(100)->Arg(1000)->Arg(10000);

// ---------- MyStack ----------
static void StackPushPop(benchmark::State& state) {
    MyStack stack; stack.create();
    string value = "value";
    for (int i = 0; i < state.range(0); ++i) stack.push(value);
    for (auto _ : state) { stack.push(value); stack.pop(); benchmark::ClobberMemory(); }
}
BENCHMARK(StackPushPop)->Arg(100)->Arg(1000)->Arg(10000);

// ---------- MyQueue ----------
static void QueuePushPop(benchmark::State& state) {
    MyQueue queue; queue.create();
    string value = "value";
    for (int i = 0; i < state.range(0); ++i) queue.push(value);
    for (auto _ : state) { queue.push(value); queue.pop(); benchmark::ClobberMemory(); }
}
BENCHMARK(QueuePushPop)->Arg(100)->Arg(1000)->Arg(10000);

// ---------- RBTree ----------
static void TreeFind(benchmark::State& state) {
    RBTree tree;
    int n = state.range(0);
    for (int i = 0; i < n; ++i) tree.insert(to_string(i));
    int key = 0;
    for (auto _ : state) { benchmark::DoNotOptimize(tree.find(to_string(key))); key = (key + 1) % n; }
}
BENCHMARK(TreeFind)->Arg(100)->Arg(1000)->Arg(10000);

// ---------- Chaintable ----------
static void ChainFind(benchmark::State& state) {
    int n = state.range(0);
    Chaintable table(n * 2);
    vector<string> keys;
    for (int i = 0; i < n; ++i) { keys.push_back("key" + to_string(i)); table.insert(keys.back(), "value"); }
    int idx = 0;
    for (auto _ : state) { benchmark::DoNotOptimize(table.get(keys[idx])); idx = (idx + 1) % n; }
}
BENCHMARK(ChainFind)->Arg(100)->Arg(1000)->Arg(10000);

// ---------- Cuckootable ----------
static void CuckooFind(benchmark::State& state) {
    int n = state.range(0);
    Cuckootable table(n * 2);
    vector<string> keys;
    for (int i = 0; i < n; ++i) { keys.push_back("key" + to_string(i)); table.insert(keys.back(), "value"); }
    int idx = 0;
    for (auto _ : state) { benchmark::DoNotOptimize(table.get(keys[idx])); idx = (idx + 1) % n; }
}
BENCHMARK(CuckooFind)->Arg(100)->Arg(1000)->Arg(10000);

BENCHMARK_MAIN();
