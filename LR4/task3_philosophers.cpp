#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <chrono>
#include <random>
#include <atomic>
#include <string>

constexpr int N = 5;                    // количество философов
constexpr int MAX_MEALS = 5;            // сколько раз каждый философ поест

std::mutex forks[N];                    // вилки
std::mutex print_mutex;                 // для красивого вывода
std::atomic<bool> running{true};

std::string state_name[] = {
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
    std::mt19937 gen(std::random_device{}() + id);
    std::uniform_int_distribution<int> think_time(200, 800);
    std::uniform_int_distribution<int> eat_time(300, 700);

    int left  = id;
    int right = (id + 1) % N;

    // Чтобы избежать deadlock — всегда берём вилки в порядке возрастания номеров
    int first  = std::min(left, right);
    int second = std::max(left, right);

    int meals = 0;

    while (meals < MAX_MEALS && running)
    {
        // ---------- Размышляет ----------
        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << "Философ " << id << " размышляет...\n";
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(think_time(gen)));

        // ---------- Хочет есть ----------
        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << "Философ " << id << " голоден и пытается взять вилки "
                      << first << " и " << second << "\n";
        }

        // Захват вилок в фиксированном порядке (решение проблемы deadlock)
        std::unique_lock<std::mutex> lock1(forks[first]);
        std::unique_lock<std::mutex> lock2(forks[second]);

        // ---------- Ест ----------
        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << ">>> Философ " << id << " ЕСТ (вилки "
                      << first << " и " << second << ")\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(eat_time(gen)));
        ++meals;

        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << "Философ " << id << " закончил есть ("
                      << meals << "/" << MAX_MEALS << ")\n";
        }

        // Вилки автоматически освобождаются при выходе из области видимости unique_lock
    }

    {
        std::lock_guard<std::mutex> lock(print_mutex);
        std::cout << "=== Философ " << id << " наелся и ушёл ===\n";
    }
}

// ============================================================
//  main
// ============================================================
int main()
{
    std::cout << "=== Задача обедающих философов ===\n";
    std::cout << "Философов: " << N << "\n";
    std::cout << "Каждый поет " << MAX_MEALS << " раз\n\n";

    std::vector<std::thread> philosophers;

    for (int i = 0; i < N; ++i) {
        philosophers.emplace_back(philosopher, i);
    }

    for (auto& t : philosophers) {
        t.join();
    }

    std::cout << "\nВсе философы закончили обед. Deadlock не возник.\n";
    return 0;
}
