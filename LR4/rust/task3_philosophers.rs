use std::sync::{Arc, Mutex};
use std::thread;
use std::time::Duration;
use rand::Rng;

const N: usize = 5;
const MAX_MEALS: usize = 5;

fn philosopher(id: usize, forks: Arc<Vec<Mutex<()>>>) {
    let mut rng = rand::thread_rng();
    let left = id;
    let right = (id + 1) % N;

    // Всегда берём вилки в порядке возрастания номеров → нет deadlock
    let (first, second) = if left < right {
        (left, right)
    } else {
        (right, left)
    };

    let mut meals = 0;

    while meals < MAX_MEALS {
        // Размышляет
        {
            println!("Философ {} размышляет...", id);
        }
        thread::sleep(Duration::from_millis(rng.gen_range(200..800)));

        // Хочет есть
        {
            println!("Философ {} голоден и пытается взять вилки {} и {}", id, first, second);
        }

        // Захват вилок
        let _lock1 = forks[first].lock().unwrap();
        let _lock2 = forks[second].lock().unwrap();

        // Ест
        {
            println!(">>> Философ {} ЕСТ (вилки {} и {})", id, first, second);
        }
        thread::sleep(Duration::from_millis(rng.gen_range(300..700)));
        meals += 1;

        {
            println!("Философ {} закончил есть ({}/{})", id, meals, MAX_MEALS);
        }
        // Вилки освобождаются автоматически при выходе из области видимости
    }

    println!("=== Философ {} наелся и ушёл ===", id);
}

fn main() {
    println!("=== Задача обедающих философов (Rust) ===");
    println!("Философов: {}", N);
    println!("Каждый поест {} раз\n", MAX_MEALS);

    let forks: Arc<Vec<Mutex<()>>> = Arc::new(
        (0..N).map(|_| Mutex::new(())).collect()
    );

    let mut handles = vec![];

    for id in 0..N {
        let forks = Arc::clone(&forks);
        handles.push(thread::spawn(move || {
            philosopher(id, forks);
        }));
    }

    for h in handles {
        h.join().unwrap();
    }

    println!("\nВсе философы закончили обед. Deadlock не возник.");
}