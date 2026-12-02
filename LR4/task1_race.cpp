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

// ============================================================
//  Вспомогательные типы
// ============================================================

using Clock = std::chrono::high_resolution_clock;
using Ms    = std::chrono::duration<double, std::milli>;

struct BenchmarkResult {
    std::string name;
    double      avg_ms;
    double      min_ms;
    double      max_ms;
};

// ============================================================
//  1. std::mutex
// ============================================================
void race_mutex(int thread_count, int iterations_per_thread, std::string& shared)
{
    std::mutex mtx;
    std::vector<std::thread> threads;

    auto worker = [&](int id) {
        std::mt19937 gen(std::random_device{}() + id);
        std::uniform_int_distribution<int> dist(32, 126); // printable ASCII

        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            std::lock_guard<std::mutex> lock(mtx);
            shared.push_back(c);
        }
    };

    for (int i = 0; i < thread_count; ++i)
        threads.emplace_back(worker, i);

    for (auto& t : threads) t.join();
}

// ============================================================
//  2. std::counting_semaphore (аналог Semaphore)
// ============================================================
void race_semaphore(int thread_count, int iterations_per_thread, std::string& shared)
{
    // Семафор со значением 1 == мьютекс
    std::counting_semaphore<1> sem(1);
    std::vector<std::thread> threads;

    auto worker = [&](int id) {
        std::mt19937 gen(std::random_device{}() + id);
        std::uniform_int_distribution<int> dist(32, 126);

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
//  3. std::barrier
// ============================================================
void race_barrier(int thread_count, int iterations_per_thread, std::string& shared)
{
    // Barrier используется не для защиты данных, а для синхронизации фаз.
    // Здесь мы защищаем shared с помощью mutex + barrier для демонстрации.
    std::mutex mtx;
    std::barrier bar(thread_count);

    std::vector<std::thread> threads;

    auto worker = [&](int id) {
        std::mt19937 gen(std::random_device{}() + id);
        std::uniform_int_distribution<int> dist(32, 126);

        for (int i = 0; i < iterations_per_thread; ++i) {
            char c = static_cast<char>(dist(gen));
            {
                std::lock_guard<std::mutex> lock(mtx);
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
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() {
        while (flag.test_and_set(std::memory_order_acquire)) {
            // busy-wait
        }
    }
    void unlock() {
        flag.clear(std::memory_order_release);
    }
};

void race_spinlock(int thread_count, int iterations_per_thread, std::string& shared)
{
    SpinLock spin;
    std::vector<std::thread> threads;

    auto worker = [&](int id) {
        std::mt19937 gen(std::random_device{}() + id);
        std::uniform_int_distribution<int> dist(32, 126);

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
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() {
        int spin_count = 0;
        while (flag.test_and_set(std::memory_order_acquire)) {
            if (++spin_count < 100) {
                // короткий spin
                continue;
            } else if (spin_count < 1000) {
                std::this_thread::yield();
            } else {
                // более длинная пауза
                std::this_thread::sleep_for(std::chrono::microseconds(1));
            }
        }
    }
    void unlock() {
        flag.clear(std::memory_order_release);
    }
};

void race_spinwait(int thread_count, int iterations_per_thread, std::string& shared)
{
    SpinWaitLock sw;
    std::vector<std::thread> threads;

    auto worker = [&](int id) {
        std::mt19937 gen(std::random_device{}() + id);
        std::uniform_int_distribution<int> dist(32, 126);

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
    std::mutex              mtx;
    std::condition_variable cv;
    bool                    locked = false;
public:
    void enter() {
        std::unique_lock lock(mtx);
        cv.wait(lock, [this] { return !locked; });
        locked = true;
    }
    void exit() {
        {
            std::lock_guard lock(mtx);
            locked = false;
        }
        cv.notify_one();
    }
};

void race_monitor(int thread_count, int iterations_per_thread, std::string& shared)
{
    Monitor mon;
    std::vector<std::thread> threads;

    auto worker = [&](int id) {
        std::mt19937 gen(std::random_device{}() + id);
        std::uniform_int_distribution<int> dist(32, 126);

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
BenchmarkResult benchmark(const std::string& name, Func&& f,
                          int thread_count, int iterations,
                          int runs = 7)
{
    std::vector<double> times;
    times.reserve(runs);

    for (int r = 0; r < runs; ++r) {
        std::string shared;
        shared.reserve(thread_count * iterations);

        auto start = Clock::now();
        f(thread_count, iterations, shared);
        auto end = Clock::now();

        double ms = Ms(end - start).count();
        times.push_back(ms);

        // Проверка корректности (размер должен совпадать)
        if (shared.size() != static_cast<size_t>(thread_count * iterations)) {
            std::cerr << "ERROR in " << name << ": size mismatch!\n";
        }
    }

    double sum = 0;
    for (double t : times) sum += t;
    double avg = sum / times.size();
    double min = *std::min_element(times.begin(), times.end());
    double max = *std::max_element(times.begin(), times.end());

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

    std::cout << "=== Race of threads with different synchronization primitives ===\n";
    std::cout << "Threads: " << THREAD_COUNT
              << " | Iterations per thread: " << ITERATIONS
              << " | Total operations: " << THREAD_COUNT * ITERATIONS << "\n\n";

    std::vector<BenchmarkResult> results;

    results.push_back(benchmark("std::mutex",           race_mutex,     THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("std::semaphore",       race_semaphore, THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("std::barrier + mutex", race_barrier,   THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("SpinLock (atomic_flag)", race_spinlock, THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("SpinWait-like",        race_spinwait,  THREAD_COUNT, ITERATIONS, RUNS));
    results.push_back(benchmark("Monitor-like",         race_monitor,   THREAD_COUNT, ITERATIONS, RUNS));

    // Вывод результатов
    std::cout << std::left
              << std::setw(28) << "Primitive"
              << std::setw(12) << "Avg (ms)"
              << std::setw(12) << "Min (ms)"
              << std::setw(12) << "Max (ms)" << "\n";
    std::cout << std::string(64, '-') << "\n";

    for (const auto& r : results) {
        std::cout << std::left
                  << std::setw(28) << r.name
                  << std::setw(12) << std::fixed << std::setprecision(2) << r.avg_ms
                  << std::setw(12) << r.min_ms
                  << std::setw(12) << r.max_ms << "\n";
    }

    std::cout << "\n=== Comparative Analysis ===\n\n";

    std::cout << R"(
1. std::mutex
   - Самый распространённый и сбалансированный примитив.
   - При конкуренции поток уходит в sleep (через ОС).
   - Хорош при средней и высокой конкуренции.
   - Низкие накладные расходы в uncontended случае.

2. std::counting_semaphore
   - Более общий примитив (может разрешать N одновременных входов).
   - При N=1 работает почти как mutex, но обычно чуть медленнее.
   - Полезен, когда нужно ограничить количество одновременных доступов.

3. std::barrier
   - Не предназначен для защиты данных — это синхронизация фаз.
   - Все потоки ждут друг друга на барьере.
   - Значительно замедляет выполнение, потому что добавляет лишнюю
     синхронизацию на каждой итерации.
   - Используется, когда нужна строгая поочерёдность фаз.

4. SpinLock (на atomic_flag)
   - Busy-waiting. Поток крутится в цикле, не отдавая процессор.
   - Очень быстр при низкой конкуренции и коротких критических секциях.
   - При высокой конкуренции сильно нагружает CPU и может быть
     значительно медленнее mutex.
   - Нельзя использовать, если критическая секция может быть долгой.

5. SpinWait-подобная реализация
   - Улучшенный spinlock с progressive backoff (yield → sleep).
   - Лучше обычного SpinLock при средней конкуренции.
   - Всё ещё может потреблять больше CPU, чем mutex.

6. Monitor-like (mutex + condition_variable)
   - Аналог Monitor.Enter/Exit из .NET.
   - Самый тяжёлый из представленных примитивов.
   - Дополнительные накладные расходы на condition_variable.
   - Имеет смысл, когда нужна сложная логика ожидания (wait/notify).
)";

    return 0;
}
