use std::sync::{Arc, Mutex, Barrier, atomic::{AtomicBool, Ordering}};
use std::thread;
use std::time::{Duration, Instant};
use std::sync::mpsc;
use rand::Rng;

const THREAD_COUNT: usize = 8;
const ITERATIONS: usize = 50_000;
const RUNS: usize = 5;

fn random_ascii(rng: &mut impl Rng) -> char {
    (rng.gen_range(32u8..=126) as char)
}

// ---------- 1. Mutex ----------
fn race_mutex(iterations: usize) -> String {
    let shared = Arc::new(Mutex::new(String::with_capacity(THREAD_COUNT * iterations)));
    let mut handles = vec![];

    for id in 0..THREAD_COUNT {
        let shared = Arc::clone(&shared);
        handles.push(thread::spawn(move || {
            let mut rng = rand::thread_rng();
            for _ in 0..iterations {
                let c = random_ascii(&mut rng);
                let mut s = shared.lock().unwrap();
                s.push(c);
            }
        }));
    }
    for h in handles { h.join().unwrap(); }
    Arc::try_unwrap(shared).unwrap().into_inner().unwrap()
}

// ---------- 2. Semaphore (через counting semaphore из parking_lot или std) ----------
// В стандартной библиотеке Rust нет Semaphore до недавнего времени,
// поэтому используем простой счётчик + Condvar (или parking_lot::Semaphore)
use std::sync::{Condvar, Mutex as StdMutex};

struct Semaphore {
    count: StdMutex<isize>,
    cv: Condvar,
}

impl Semaphore {
    fn new(n: isize) -> Self {
        Self { count: StdMutex::new(n), cv: Condvar::new() }
    }
    fn acquire(&self) {
        let mut count = self.count.lock().unwrap();
        while *count <= 0 {
            count = self.cv.wait(count).unwrap();
        }
        *count -= 1;
    }
    fn release(&self) {
        let mut count = self.count.lock().unwrap();
        *count += 1;
        self.cv.notify_one();
    }
}

fn race_semaphore(iterations: usize) -> String {
    let shared = Arc::new(StdMutex::new(String::with_capacity(THREAD_COUNT * iterations)));
    let sem = Arc::new(Semaphore::new(1));
    let mut handles = vec![];

    for id in 0..THREAD_COUNT {
        let shared = Arc::clone(&shared);
        let sem = Arc::clone(&sem);
        handles.push(thread::spawn(move || {
            let mut rng = rand::thread_rng();
            for _ in 0..iterations {
                let c = random_ascii(&mut rng);
                sem.acquire();
                {
                    let mut s = shared.lock().unwrap();
                    s.push(c);
                }
                sem.release();
            }
        }));
    }
    for h in handles { h.join().unwrap(); }
    Arc::try_unwrap(shared).unwrap().into_inner().unwrap()
}

// ---------- 3. Barrier ----------
fn race_barrier(iterations: usize) -> String {
    let shared = Arc::new(Mutex::new(String::with_capacity(THREAD_COUNT * iterations)));
    let barrier = Arc::new(Barrier::new(THREAD_COUNT));
    let mut handles = vec![];

    for id in 0..THREAD_COUNT {
        let shared = Arc::clone(&shared);
        let barrier = Arc::clone(&barrier);
        handles.push(thread::spawn(move || {
            let mut rng = rand::thread_rng();
            for _ in 0..iterations {
                let c = random_ascii(&mut rng);
                {
                    let mut s = shared.lock().unwrap();
                    s.push(c);
                }
                barrier.wait();
            }
        }));
    }
    for h in handles { h.join().unwrap(); }
    Arc::try_unwrap(shared).unwrap().into_inner().unwrap()
}

// ---------- 4. SpinLock ----------
struct SpinLock {
    locked: AtomicBool,
}

impl SpinLock {
    fn new() -> Self {
        Self { locked: AtomicBool::new(false) }
    }
    fn lock(&self) {
        while self.locked.swap(true, Ordering::Acquire) {
            std::hint::spin_loop();
        }
    }
    fn unlock(&self) {
        self.locked.store(false, Ordering::Release);
    }
}

fn race_spinlock(iterations: usize) -> String {
    let shared = Arc::new(StdMutex::new(String::with_capacity(THREAD_COUNT * iterations)));
    let spin = Arc::new(SpinLock::new());
    let mut handles = vec![];

    for id in 0..THREAD_COUNT {
        let shared = Arc::clone(&shared);
        let spin = Arc::clone(&spin);
        handles.push(thread::spawn(move || {
            let mut rng = rand::thread_rng();
            for _ in 0..iterations {
                let c = random_ascii(&mut rng);
                spin.lock();
                {
                    let mut s = shared.lock().unwrap();
                    s.push(c);
                }
                spin.unlock();
            }
        }));
    }
    for h in handles { h.join().unwrap(); }
    Arc::try_unwrap(shared).unwrap().into_inner().unwrap()
}

// ---------- 5. SpinWait-like (с backoff) ----------
struct SpinWaitLock {
    locked: AtomicBool,
}

impl SpinWaitLock {
    fn new() -> Self {
        Self { locked: AtomicBool::new(false) }
    }
    fn lock(&self) {
        let mut spin_count = 0;
        while self.locked.swap(true, Ordering::Acquire) {
            spin_count += 1;
            if spin_count < 100 {
                std::hint::spin_loop();
            } else if spin_count < 1000 {
                thread::yield_now();
            } else {
                thread::sleep(Duration::from_micros(1));
            }
        }
    }
    fn unlock(&self) {
        self.locked.store(false, Ordering::Release);
    }
}

fn race_spinwait(iterations: usize) -> String {
    let shared = Arc::new(StdMutex::new(String::with_capacity(THREAD_COUNT * iterations)));
    let sw = Arc::new(SpinWaitLock::new());
    let mut handles = vec![];

    for id in 0..THREAD_COUNT {
        let shared = Arc::clone(&shared);
        let sw = Arc::clone(&sw);
        handles.push(thread::spawn(move || {
            let mut rng = rand::thread_rng();
            for _ in 0..iterations {
                let c = random_ascii(&mut rng);
                sw.lock();
                {
                    let mut s = shared.lock().unwrap();
                    s.push(c);
                }
                sw.unlock();
            }
        }));
    }
    for h in handles { h.join().unwrap(); }
    Arc::try_unwrap(shared).unwrap().into_inner().unwrap()
}

// ---------- Benchmark ----------
fn benchmark<F>(name: &str, f: F) -> (f64, f64, f64)
where
    F: Fn(usize) -> String,
{
    let mut times = Vec::with_capacity(RUNS);
    for _ in 0..RUNS {
        let start = Instant::now();
        let result = f(ITERATIONS);
        let elapsed = start.elapsed().as_secs_f64() * 1000.0;
        times.push(elapsed);
        assert_eq!(result.len(), THREAD_COUNT * ITERATIONS);
    }
    let avg = times.iter().sum::<f64>() / times.len() as f64;
    let min = times.iter().cloned().fold(f64::INFINITY, f64::min);
    let max = times.iter().cloned().fold(f64::NEG_INFINITY, f64::max);
    (avg, min, max)
}

fn main() {
    println!("=== Race of threads with different synchronization primitives (Rust) ===");
    println!("Threads: {} | Iterations per thread: {} | Total ops: {}\n",
             THREAD_COUNT, ITERATIONS, THREAD_COUNT * ITERATIONS);

    let results = vec![
        ("std::Mutex", benchmark("Mutex", race_mutex)),
        ("Semaphore", benchmark("Semaphore", race_semaphore)),
        ("Barrier + Mutex", benchmark("Barrier", race_barrier)),
        ("SpinLock", benchmark("SpinLock", race_spinlock)),
        ("SpinWait-like", benchmark("SpinWait", race_spinwait)),
    ];

    println!("{:<22} {:>10} {:>10} {:>10}", "Primitive", "Avg (ms)", "Min (ms)", "Max (ms)");
    println!("{}", "-".repeat(55));
    for (name, (avg, min, max)) in results {
        println!("{:<22} {:>10.2} {:>10.2} {:>10.2}", name, avg, min, max);
    }

    println!("\n=== Comparative Analysis ===");
    println!(r#"
1. Mutex          — сбалансированный, уходит в sleep при конкуренции.
2. Semaphore      — более общий примитив (N одновременных входов).
3. Barrier        — синхронизация фаз, сильно замедляет.
4. SpinLock       — быстр при низкой конкуренции, жрёт CPU при высокой.
5. SpinWait-like  — улучшенный spin с backoff (yield → sleep).
"#);
}