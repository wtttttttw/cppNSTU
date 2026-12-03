#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <semaphore>
#include <barrier>
#include <atomic>
#include <chrono>
#include <random>
#include <string>
#include <iomanip>
#include <condition_variable>
#include <algorithm>

using namespace std;

// ============================================================
//  Вспомогательные типы
// ============================================================
using Clock = chrono::high_resolution_clock;
using Ms    = chrono::duration<double, milli>;
struct BenchmarkResult {
    string name;
    double      avg_ms;
    double      min_ms;
    double      max_ms;
};

// ============================================================
//  1. mutex
// ============================================================
void race_mutex(int thread_count, int iterations_per_thread, string& shared)
{
    mutex mtx;
    vector<thread> threads;
    auto worker = [&](int id) {
        mt19937 gen(random_device{}() + id);
        uniform_int_distribution<int> dist(32, 126); // printable ASCII
        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            lock_guard<mutex> lock(mtx);
            shared.push_back(c);
        }
    };
    for (int i = 0; i < thread_count; ++i)
        threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
}

// ============================================================
//  2. counting_semaphore (аналог Semaphore)
// ============================================================
void race_semaphore(int thread_count, int iterations_per_thread, string& shared)
{
    // Семафор со значением 1 == мьютекс
    counting_semaphore<1> sem(1);
    vector<thread> threads;
    auto worker = [&](int id) {
        mt19937 gen(random_device{}() + id);
        uniform_int_distribution<int> dist(32, 126);
        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            sem.acquire();
            shared.push_back(c);
            sem.release();
        }
    };
    for (int i = 0; i < thread_count; ++i)
        threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
}

// ============================================================
//  3. barrier
// ============================================================
void race_barrier(int thread_count, int iterations_per_thread, string& shared)
{
    // Barrier используется не для защиты данных, а для синхронизации фаз.
    // Здесь мы защищаем shared с помощью mutex + barrier для демонстрации.
    mutex mtx;
    barrier bar(thread_count);
    vector<thread> threads;
    auto worker = [&](int id) {
        mt19937 gen(random_device{}() + id);
        uniform_int_distribution<int> dist(32, 126);
        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            {
                lock_guard<mutex> lock(mtx);
                shared.push_back(c);
            }
            bar.arrive_and_wait(); // все потоки ждут друг друга
        }
    };
    for (int i = 0; i < thread_count; ++i)
        threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
}

// ============================================================
//  4. SpinLock (простая реализация на atomic_flag)
// ============================================================
class SpinLock {
    atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() {
        while (flag.test_and_set(memory_order_acquire)) {
            // busy-wait
        }
    }
    void unlock() {
        flag.clear(memory_order_release);
    }
};

void race_spinlock(int thread_count, int iterations_per_thread, string& shared)
{
    SpinLock spin;
    vector<thread> threads;
    auto worker = [&](int id) {
        mt19937 gen(random_device{}() + id);
        uniform_int_distribution<int> dist(32, 126);
        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            spin.lock();
            shared.push_back(c);
            spin.unlock();
        }
    };
    for (int i = 0; i < thread_count; ++i)
        threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
}

// ============================================================
//  5. SpinWait-подобная реализация (с exponential backoff)
// ============================================================
class SpinWaitLock {
    atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() {
        int spin_count = 0;
        while (flag.test_and_set(memory_order_acquire)) {
            if (++spin_count < 100) {
                // короткий spin
                continue;
            } else if (spin_count < 1000) {
                this_thread::yield();
            } else {
                // более длинная пауза
                this_thread::sleep_for(chrono::microseconds(1));
            }
        }
    }
    void unlock() {
        flag.clear(memory_order_release);
    }
};

void race_spinwait(int thread_count, int iterations_per_thread, string& shared)
{
    SpinWaitLock sw;
    vector<thread> threads;
    auto worker = [&](int id) {
        mt19937 gen(random_device{}() + id);
        uniform_int_distribution<int> dist(32, 126);
        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            sw.lock();
            shared.push_back(c);
            sw.unlock();
        }
    };
    for (int i = 0; i < thread_count; ++i)
        threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
}

// ============================================================
//  6. Monitor-подобная реализация (mutex + condition_variable)
// ============================================================
class Monitor {
    mutex              mtx;
    condition_variable cv;
    bool                    locked = false;
public:
    void enter() {
        unique_lock lock(mtx);
        cv.wait(lock, [this] { return !locked; });
        locked = true;
    }
    void exit() {
        {
            lock_guard lock(mtx);
            locked = false;
        }
        cv.notify_one();
    }
};

void race_monitor(int thread_count, int iterations_per_thread, string& shared)
{
    Monitor mon;
    vector<thread> threads;
    auto worker = [&](int id) {
        mt19937 gen(random_device{}() + id);
        uniform_int_distribution<int> dist(32, 126);
        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            mon.enter();
            shared.push_back(c);
            mon.exit();
        }
    };
    for (int i = 0; i < thread_count; ++i)
        threads.emplace_back(worker, i);
    for (auto& t : threads) t.join();
}

// ============================================================
//  Benchmark-функция
// ============================================================
template<typename Func>
BenchmarkResult benchmark(const string& name, Func&& f,
                          int thread_count, int iterations,
                          int runs = 7)
{
    vector<double> times;
    times.reserve(runs);
    for (int r = 0; r < runs; ++r) {
        string shared;
        shared.reserve(thread_count * iterations);
        auto start = Clock::now();
        f(thread_count, iterations, shared);
        auto end = Clock::now();
        double ms = Ms(end - start).count();
        times.push_back(ms);
        
        // Проверка корректности (размер должен совпадать)
        if (shared.size() != static_cast<size_t>(thread_count * iterations)) {
            cerr << "ERROR in " << name << ": size mismatch!\n";
        }
    }
    double sum = 0;
    for (double t : times) sum += t;
    double avg = sum / times.size();
    double min = *min_element(times.begin(), times.end());
    double max = *max_element(times.begin(), times.end());
    return {name, avg, min, max};
}

// ============================================================
//  main
// ============================================================
int main()
{
    const int THREAD_COUNT = 8;
    const int ITERATIONS   = 50'000;   // на поток
    const int RUNS         = 5;
    
    cout << "=== Race of threads with different synchronization primitives ===\n";
    cout << "Threads: " << THREAD_COUNT
         << " | Iterations per thread: " << ITERATIONS
         << " | Total operations: " << THREAD_COUNT * ITERATIONS << "\n";
    
    vector<BenchmarkResult> results;
    results.push_back(benchmark("mutex",           race_mutex,     THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("semaphore",       race_semaphore, THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("barrier + mutex", race_barrier,   THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("SpinLock (atomic_flag)", race_spinlock, THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("SpinWait-like",        race_spinwait,  THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("Monitor-like",         race_monitor,   THREAD_COUNT, ITERATIONS, RUNS));
    
    // Вывод результатов
    cout << left
         << setw(28) << "Primitive"
         << setw(12) << "Avg (ms)"
         << setw(12) << "Min (ms)"
         << setw(12) << "Max (ms)" << "\n";
    cout << string(64, '-') << "\n";
    for (const auto& r : results) {
        cout << left
             << setw(28) << r.name
             << setw(12) << fixed << setprecision(2) << r.avg_ms
             << setw(12) << r.min_ms
             << setw(12) << r.max_ms << "\n";
    }
    
    return 0;
}
