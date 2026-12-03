#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <chrono>
#include <random>
#include <iomanip>
#include <algorithm>

using namespace std;

// ============================================================
//  Структура студента
// ============================================================
struct Student {
    string fio;
    int course;
    int debts;
};

// ============================================================
//  Генерация тестовых данных
// ============================================================
vector<Student> generate_students(size_t count)
{
    vector<Student> students;
    students.reserve(count);

    static const vector<string> last_names = {
        "Иванов", "Петров", "Сидоров", "Козлов", "Смирнов",
        "Попов", "Лебедев", "Новиков", "Морозов", "Волков",
        "Алексеев", "Кузнецов", "Соколов", "Михайлов", "Фёдоров"
    };
    static const vector<string> first_names = {
        "Алексей", "Дмитрий", "Иван", "Сергей", "Андрей",
        "Максим", "Артём", "Никита", "Кирилл", "Егор"
    };
    static const vector<string> patronymics = {
        "Александрович", "Дмитриевич", "Иванович", "Сергеевич",
        "Андреевич", "Максимович", "Артёмович", "Никитич"
    };

    mt19937 gen(random_device{}());
    uniform_int_distribution<int> course_dist(1, 6);
    uniform_int_distribution<int> debts_dist(0, 12);
    uniform_int_distribution<size_t> ln_dist(0, last_names.size() - 1);
    uniform_int_distribution<size_t> fn_dist(0, first_names.size() - 1);
    uniform_int_distribution<size_t> pt_dist(0, patronymics.size() - 1);

    for (size_t i = 0; i < count; ++i) {
        string fio = last_names[ln_dist(gen)] + " " +
                     first_names[fn_dist(gen)] + " " +
                     patronymics[pt_dist(gen)];
        students.push_back({fio, course_dist(gen), debts_dist(gen)});
    }
    return students;
}

// ============================================================
//  Последовательная обработка
// ============================================================
vector<string> process_sequential(const vector<Student>& students,
                                  int Z, int K)
{
    vector<string> result;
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
vector<string> process_parallel(const vector<Student>& students,
                                int Z, int K, int thread_count)
{
    if (thread_count <= 1 || students.empty()) {
        return process_sequential(students, Z, K);
    }

    vector<string> result;
    mutex result_mutex;
    vector<thread> threads;

    const size_t total = students.size();
    const size_t chunk = (total + thread_count - 1) / thread_count; // округление вверх

    auto worker = [&](size_t start, size_t end) {
        vector<string> local;
        local.reserve((end - start) / 8);
        for (size_t i = start; i < end; ++i) {
            const auto& s = students[i];
            if (s.debts > Z && s.course > K) {
                local.push_back(s.fio);
            }
        }
        // Добавляем локальный результат в общий
        if (!local.empty()) {
            lock_guard<mutex> lock(result_mutex);
            result.insert(result.end(),
                          make_move_iterator(local.begin()),
                          make_move_iterator(local.end()));
        }
    };

    for (int t = 0; t < thread_count; ++t) {
        size_t start = t * chunk;
        size_t end   = min(start + chunk, total);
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
    auto start = chrono::high_resolution_clock::now();
    f();
    auto end = chrono::high_resolution_clock::now();
    return chrono::duration<double, milli>(end - start).count();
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

    cout << "=== Многопоточная обработка студентов (вариант 2) ===\n";
    cout << "Размер массива студентов: ";
    cin >> array_size;
    cout << "Количество потоков: ";
    cin >> thread_count;
    cout << "Порог задолженностей Z (найти > Z): ";
    cin >> Z;
    cout << "Минимальный курс K (найти > K): ";
    cin >> K;

    if (array_size == 0) {
        cout << "Размер массива должен быть > 0\n";
        return 1;
    }
    if (thread_count < 1) thread_count = 1;

    // -------------------- Генерация данных --------------------
    cout << "\nГенерация " << array_size << " студентов...\n";
    auto students = generate_students(array_size);

    // -------------------- Последовательная обработка --------------------
    vector<string> seq_result;
    double seq_time = measure_ms([&] {
        seq_result = process_sequential(students, Z, K);
    });

    // -------------------- Многопоточная обработка --------------------
    vector<string> par_result;
    double par_time = measure_ms([&] {
        par_result = process_parallel(students, Z, K, thread_count);
    });

    // -------------------- Вывод результатов --------------------
    cout << fixed << setprecision(3);
    cout << "\n========== РЕЗУЛЬТАТЫ ==========\n";
    cout << "Время без многопоточности : " << seq_time << " мс\n";
    cout << "Время с многопоточностью  : " << par_time << " мс\n";

    if (par_time > 0.0) {
        double speedup = seq_time / par_time;
        cout << "Ускорение                 : " << setprecision(2)
             << speedup << "x\n";
    }

    cout << "\nНайдено студентов на отчисление: " << par_result.size() << "\n";

    // Проверка корректности
    if (seq_result.size() != par_result.size()) {
        cout << "ВНИМАНИЕ: количество результатов не совпадает!\n";
    }

    // Вывод списка (ограничим, если слишком много)
    const size_t max_print = 30;
    cout << "\nСписок студентов (первые " << min(par_result.size(), max_print) << "):\n";
    for (size_t i = 0; i < min(par_result.size(), max_print); ++i) {
        cout << "  " << (i + 1) << ". " << par_result[i] << "\n";
    }
    if (par_result.size() > max_print) {
        cout << "  ... и ещё " << (par_result.size() - max_print) << " студентов\n";
    }

    // -------------------- Дополнительная статистика --------------------
    cout << "\n--- Параметры поиска ---\n";
    cout << "Задолженностей > " << Z << "\n";
    cout << "Курс > " << K << "\n";
    cout << "Всего студентов: " << students.size() << "\n";

    return 0;
}
