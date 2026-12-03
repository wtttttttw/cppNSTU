use std::sync::{Arc, Mutex};
use std::thread;
use std::time::Instant;
use std::io::{self, Write};
use rand::Rng;

#[derive(Clone)]
struct Student {
    fio: String,
    course: u8,
    debts: u8,
}

// Вспомогательная функция для чтения числа из консоли
fn read_number<T>(prompt: &str) -> T
where
    T: std::str::FromStr,
    <T as std::str::FromStr>::Err: std::fmt::Debug,
{
    print!("{}", prompt);
    io::stdout().flush().unwrap(); // Чтобы подсказка отобразилась до ввода
    let mut input = String::new();
    io::stdin().read_line(&mut input).expect("Ошибка чтения ввода");
    input.trim().parse().expect("Ошибка: введено не число")
}

fn generate_students(count: usize) -> Vec<Student> {
    let last_names = [
        "Иванов", "Петров", "Сидоров", "Козлов", "Смирнов",
        "Попов", "Лебедев", "Новиков", "Морозов", "Волков",
    ];
    let first_names = [
        "Алексей", "Дмитрий", "Иван", "Сергей", "Андрей",
        "Максим", "Артём", "Никита", "Кирилл", "Егор",
    ];
    let patronymics = [
        "Александрович", "Дмитриевич", "Иванович", "Сергеевич",
        "Андреевич", "Максимович", "Артёмович", "Никитич",
    ];
    let mut rng = rand::thread_rng();
    
    (0..count)
        .map(|_| {
            let fio = format!(
                "{} {} {}",
                last_names[rng.gen_range(0..last_names.len())],
                first_names[rng.gen_range(0..first_names.len())],
                patronymics[rng.gen_range(0..patronymics.len())]
            );
            Student {
                fio,
                course: rng.gen_range(1..=6),
                debts: rng.gen_range(0..=12),
            }
        })
        .collect()
}

fn process_sequential(students: &[Student], z: u8, k: u8) -> Vec<String> {
    students
        .iter()
        .filter(|s| s.debts > z && s.course > k)
        .map(|s| s.fio.clone())
        .collect()
}

fn process_parallel(students: &[Student], z: u8, k: u8, thread_count: usize) -> Vec<String> {
    if thread_count <= 1 || students.is_empty() {
        return process_sequential(students, z, k);
    }
    
    let chunk_size = (students.len() + thread_count - 1) / thread_count;
    let result = Arc::new(Mutex::new(Vec::new()));
    let mut handles = vec![];
    
    for t in 0..thread_count {
        let start = t * chunk_size;
        let end = (start + chunk_size).min(students.len());
        if start >= students.len() {
            break;
        }
        
        // Копируем срез, чтобы передать владение в поток
        let slice: Vec<Student> = students[start..end].to_vec();
        let result = Arc::clone(&result);
        
        handles.push(thread::spawn(move || {
            let local: Vec<String> = slice
                .into_iter()
                .filter(|s| s.debts > z && s.course > k)
                .map(|s| s.fio)
                .collect();
                
            if !local.is_empty() {
                let mut res = result.lock().unwrap();
                res.extend(local);
            }
        }));
    }
    
    for h in handles {
        h.join().unwrap();
    }
    
    Arc::try_unwrap(result).unwrap().into_inner().unwrap()
}

fn main() {
    println!("=== Многопоточная обработка студентов (вариант 2) — Rust ===\n");

    // Динамический ввод параметров
    let array_size: usize = read_number("Размер массива студентов: ");
    let thread_count: usize = read_number("Количество потоков: ");
    let z: u8 = read_number("Порог задолженностей Z (найти > Z): ");
    let k: u8 = read_number("Минимальный курс K (найти > K): ");

    if array_size == 0 {
        println!("Размер массива должен быть > 0");
        return;
    }
    
    let thread_count = if thread_count < 1 { 1 } else { thread_count };

    println!("\nГенерация {} студентов...", array_size);
    let students = generate_students(array_size);

    // Последовательная обработка
    let start = Instant::now();
    let seq_result = process_sequential(&students, z, k);
    let seq_time = start.elapsed().as_secs_f64() * 1000.0;

    // Параллельная обработка
    let start = Instant::now();
    let par_result = process_parallel(&students, z, k, thread_count);
    let par_time = start.elapsed().as_secs_f64() * 1000.0;

    // Вывод результатов
    println!("\n========== РЕЗУЛЬТАТЫ ==========");
    println!("Время без многопоточности : {:.3} мс", seq_time);
    println!("Время с многопоточностью  : {:.3} мс", par_time);
    
    if par_time > 0.0 {
        println!("Ускорение                 : {:.2}x", seq_time / par_time);
    }
    
    println!("\nНайдено студентов на отчисление: {}", par_result.len());
    
    if seq_result.len() != par_result.len() {
        println!("ВНИМАНИЕ: количество результатов не совпадает!");
    }

    let max_print = 20.min(par_result.len());
    println!("\nСписок студентов (первые {}):", max_print);
    for (i, fio) in par_result.iter().take(max_print).enumerate() {
        println!("  {}. {}", i + 1, fio);
    }
    
    if par_result.len() > max_print {
        println!("  ... и ещё {} студентов", par_result.len() - max_print);
    }
}
