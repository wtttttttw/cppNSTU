#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <chrono>
#include <random>
#include <iomanip>
#include <algorithm>

// ============================================================
//  Структура студента
// ============================================================
struct Student {
    std::string fio;
    int course;
    int debts;
};

// ============================================================
//  Генерация тестовых данных
// ============================================================
std::vector<Student> generate_students(size_t count)
{
    std::vector<Student> students;
    students.reserve(count);

    static const std::vector<std::string> last_names = {
        "Иванов", "Петров", "Сидоров", "Козлов", "Смирнов",
        "Попов", "Лебедев", "Новиков", "Морозов", "Волков",
        "Алексеев", "Кузнецов", "Соколов", "Михайлов", "Фёдоров"
    };

    static const std::vector<std::string> first_names = {
        "Алексей", "Дмитрий", "Иван", "Сергей", "Андрей",
        "Максим", "Артём", "Никита", "Кирилл", "Егор"
    };

    static const std::vector<std::string> patronymics = {
        "Александрович", "Дмитриевич", "Иванович", "Сергеевич",
        "Андреевич", "Максимович", "Артёмович", "Никитич"
    };

    std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<int> course_dist(1, 6);
    std::uniform_int_distribution<int> debts_dist(0, 12);
    std::uniform_int_distribution<size_t> ln_dist(0, last_names.size() - 1);
    std::uniform_int_distribution<size_t> fn_dist(0, first_names.size() - 1);
    std::uniform_int_distribution<size_t> pt_dist(0, patronymics.size() - 1);

    for (size_t i = 0; i < count; ++i) {
        std::string fio = last_names[ln_dist(gen)] + " " +
                          first_names[fn_dist(gen)] + " " +
                          patronymics[pt_dist(gen)];

        students.push_back({fio, course_dist(gen), debts_dist(gen)});
    }
    return students;
}

// ============================================================
//  Последовательная обработка
// ============================================================
std::vector<std::string> process_sequential(const std::vector<Student>& students,
                                            int Z, int K)
{
    std::vector<std::string> result;
    result.reserve(students.size() / 10); // примерная оценка

    for (const auto& s : students) {
        if (s.debts > Z && s.course > K) {
            result.push_back(s.fio);
        }
    }
    return result;
}

// ============================================================
//  Многопоточная обработка
// ============================================================
std::vector<std::string> process_parallel(const std::vector<Student>& students,
                                          int Z, int K, int thread_count)
{
    if (thread_count <= 1 || students.empty()) {
        return process_sequential(students, Z, K);
    }

    std::vector<std::string> result;
    std::mutex result_mutex;
    std::vector<std::thread> threads;

    const size_t total = students.size();
    const size_t chunk = (total + thread_count - 1) / thread_count; // округление вверх

    auto worker = [&](size_t start, size_t end) {
        std::vector<std::string> local;
        local.reserve((end - start) / 8);

        for (size_t i = start; i < end; ++i) {
            const auto& s = students[i];
            if (s.debts > Z && s.course > K) {
                local.push_back(s.fio);
            }
        }

        // Добавляем локальный результат в общий
        if (!local.empty()) {
            std::lock_guard<std::mutex> lock(result_mutex);
            result.insert(result.end(),
                          std::make_move_iterator(local.begin()),
                          std::make_move_iterator(local.end()));
        }
    };

    for (int t = 0; t < thread_count; ++t) {
        size_t start = t * chunk;
        size_t end   = std::min(start + chunk, total);
        if (start >= total) break;
        threads.emplace_back(worker, start, end);
    }

    for (auto& th : threads) {
        th.join();
    }

    return result;
}

// ============================================================
//  Измерение времени
// ============================================================
template<typename Func>
double measure_ms(Func&& f)
{
    auto start = std::chrono::high_resolution_clock::now();
    f();
    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

// ============================================================
//  main
// ============================================================
int main()
{
    // -------------------- Ввод параметров --------------------
    size_t array_size;
    int thread_count;
    int Z, K;

    std::cout << "=== Многопоточная обработка студентов (вариант 2) ===\n\n";

    std::cout << "Размер массива студентов: ";
    std::cin >> array_size;

    std::cout << "Количество потоков: ";
    std::cin >> thread_count;

    std::cout << "Порог задолженностей Z (найти > Z): ";
    std::cin >> Z;

    std::cout << "Минимальный курс K (найти > K): ";
    std::cin >> K;

    if (array_size == 0) {
        std::cout << "Размер массива должен быть > 0\n";
        return 1;
    }
    if (thread_count < 1) thread_count = 1;

    // -------------------- Генерация данных --------------------
    std::cout << "\nГенерация " << array_size << " студентов...\n";
    auto students = generate_students(array_size);

    // -------------------- Последовательная обработка --------------------
    std::vector<std::string> seq_result;
    double seq_time = measure_ms([&] {
        seq_result = process_sequential(students, Z, K);
    });

    // -------------------- Многопоточная обработка --------------------
    std::vector<std::string> par_result;
    double par_time = measure_ms([&] {
        par_result = process_parallel(students, Z, K, thread_count);
    });

    // -------------------- Вывод результатов --------------------
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\n========== РЕЗУЛЬТАТЫ ==========\n";
    std::cout << "Время без многопоточности : " << seq_time << " мс\n";
    std::cout << "Время с многопоточностью  : " << par_time << " мс\n";

    if (par_time > 0.0) {
        double speedup = seq_time / par_time;
        std::cout << "Ускорение                 : " << std::setprecision(2)
                  << speedup << "x\n";
    }

    std::cout << "\nНайдено студентов на отчисление: " << par_result.size() << "\n";

    // Проверка корректности
    if (seq_result.size() != par_result.size()) {
        std::cout << "ВНИМАНИЕ: количество результатов не совпадает!\n";
    }

    // Вывод списка (ограничим, если слишком много)
    const size_t max_print = 30;
    std::cout << "\nСписок студентов (первые " << std::min(par_result.size(), max_print) << "):\n";
    for (size_t i = 0; i < std::min(par_result.size(), max_print); ++i) {
        std::cout << "  " << (i + 1) << ". " << par_result[i] << "\n";
    }
    if (par_result.size() > max_print) {
        std::cout << "  ... и ещё " << (par_result.size() - max_print) << " студентов\n";
    }

    // -------------------- Дополнительная статистика --------------------
    std::cout << "\n--- Параметры поиска ---\n";
    std::cout << "Задолженностей > " << Z << "\n";
    std::cout << "Курс > " << K << "\n";
    std::cout << "Всего студентов: " << students.size() << "\n";

    return 0;
}
