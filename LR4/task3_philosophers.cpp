#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <chrono>
#include <random>
#include <atomic>
#include <string>

using namespace std;

constexpr int N = 5;                    // количество философов
constexpr int MAX_MEALS = 5;            // сколько раз каждый философ поест

mutex forks[N];                         // вилки
mutex print_mutex;                      // для красивого вывода
atomic<bool> running{true};

string state_name[] = {
    "размышляет",
    "голоден",
    "ест"
};

enum class State { Thinking, Hungry, Eating };

// ============================================================
//  Философ
// ============================================================
void philosopher(int id)
{
    mt19937 gen(random_device{}() + id);
    uniform_int_distribution<int> think_time(200, 800);
    uniform_int_distribution<int> eat_time(300, 700);

    int left  = id;
    int right = (id + 1) % N;

    // Чтобы избежать deadlock — всегда берём вилки в порядке возрастания номеров
    int first  = min(left, right);
    int second = max(left, right);

    int meals = 0;

    while (meals < MAX_MEALS && running)
    {
        // ---------- Размышляет ----------
        {
            lock_guard<mutex> lock(print_mutex);
            cout << "Философ " << id << " размышляет...\n";
        }
        this_thread::sleep_for(chrono::milliseconds(think_time(gen)));

        // ---------- Хочет есть ----------
        {
            lock_guard<mutex> lock(print_mutex);
            cout << "Философ " << id << " голоден и пытается взять вилки "
                 << first << " и " << second << "\n";
        }

        // Захват вилок в фиксированном порядке (решение проблемы deadlock)
        unique_lock<mutex> lock1(forks[first]);
        unique_lock<mutex> lock2(forks[second]);

        // ---------- Ест ----------
        {
            lock_guard<mutex> lock(print_mutex);
            cout << ">>> Философ " << id << " ЕСТ (вилки "
                 << first << " и " << second << ")\n";
        }
        this_thread::sleep_for(chrono::milliseconds(eat_time(gen)));
        ++meals;

        {
            lock_guard<mutex> lock(print_mutex);
            cout << "Философ " << id << " закончил есть ("
                 << meals << "/" << MAX_MEALS << ")\n";
        }
        // Вилки автоматически освобождаются при выходе из области видимости unique_lock
    }

    {
        lock_guard<mutex> lock(print_mutex);
        cout << "=== Философ " << id << " наелся и ушёл ===\n";
    }
}

// ============================================================
//  main
// ============================================================
int main()
{
    cout << "=== Задача обедающих философов ===\n";
    cout << "Философов: " << N << "\n";
    cout << "Каждый поест " << MAX_MEALS << " раз\n";

    vector<thread> philosophers;
    for (int i = 0; i < N; ++i) {
        philosophers.emplace_back(philosopher, i);
    }

    for (auto& t : philosophers) {
        t.join();
    }

    cout << "\nВсе философы закончили обед. Deadlock не возник.\n";
    return 0;
}
