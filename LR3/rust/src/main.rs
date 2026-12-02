use data_structures::{Chaintable, Cuckootable, DoubleList, ForwardList, MyArray, MyQueue, MyStack, RBTree};
use std::collections::HashMap;
use std::env;
use std::fs;
use std::io::{self, Write};

struct Options {
    file: String,
    binary: bool,
    query: String,
}

fn parse_args() -> Option<Options> {
    let args: Vec<String> = env::args().collect();
    let mut opt = Options {
        file: String::from("data.txt"),
        binary: false,
        query: String::new(),
    };
    let mut i = 1;
    while i < args.len() {
        match args[i].as_str() {
            "--file" => {
                i += 1;
                if i < args.len() {
                    opt.file = args[i].clone();
                }
            }
            "--format" => {
                i += 1;
                if i < args.len() {
                    opt.binary = args[i] == "binary";
                }
            }
            "--query" => {
                i += 1;
                if i < args.len() {
                    opt.query = args[i].clone();
                }
            }
            _ => {
                eprintln!("Unknown argument: {}", args[i]);
                return None;
            }
        }
        i += 1;
    }
    if opt.query.is_empty() {
        None
    } else {
        Some(opt)
    }
}

struct Storage {
    stacks: HashMap<String, MyStack>,
    queues: HashMap<String, MyQueue>,
    arrays: HashMap<String, MyArray>,
    trees: HashMap<String, RBTree>,
    chaintables: HashMap<String, Chaintable>,
    cuckootables: HashMap<String, Cuckootable>,
}

impl Storage {
    fn new() -> Self {
        Self {
            stacks: HashMap::new(),
            queues: HashMap::new(),
            arrays: HashMap::new(),
            trees: HashMap::new(),
            chaintables: HashMap::new(),
            cuckootables: HashMap::new(),
        }
    }
}

fn struct_file(base: &str, t: &str, name: &str) -> String {
    format!("{base}.{t}.{name}")
}

fn save_struct<T, F>(f_name: &str, binary: bool, s: &T, save_txt: F, save_bin: F) -> bool
where
    F: Fn(&T, &str) -> bool,
{
    if binary {
        save_bin(s, f_name)
    } else {
        save_txt(s, f_name)
    }
}

fn run_query(storage: &mut Storage, query: &str, opt: &Options) -> i32 {
    let parts: Vec<&str> = query.split_whitespace().collect();
    if parts.len() < 2 {
        eprintln!("Bad query: {query}");
        return 2;
    }
    let cmd = parts[0];
    let name = parts[1];

    match cmd {
        "SPUSH" => {
            if parts.len() < 3 {
                return 2;
            }
            let value = parts[2];
            let st = storage.stacks.entry(name.to_string()).or_insert_with(MyStack::new);
            st.push(value.to_string());
            let f = struct_file(&opt.file, "stack", name);
            if opt.binary {
                st.save_binary(&f);
            } else {
                st.save_to_file(&f);
            }
            println!("OK");
        }
        "SPOP" => {
            if let Some(st) = storage.stacks.get_mut(name) {
                println!("{}", st.pop());
                let f = struct_file(&opt.file, "stack", name);
                if opt.binary {
                    st.save_binary(&f);
                } else {
                    st.save_to_file(&f);
                }
            } else {
                eprintln!("No stack {name}");
                return 3;
            }
        }
        "SPEEK" => {
            if let Some(st) = storage.stacks.get(name) {
                println!("{}", st.peek());
            } else {
                eprintln!("No stack {name}");
                return 3;
            }
        }
        "QPUSH" => {
            if parts.len() < 3 {
                return 2;
            }
            let value = parts[2];
            let q = storage.queues.entry(name.to_string()).or_insert_with(MyQueue::new);
            q.push(value.to_string());
            let f = struct_file(&opt.file, "queue", name);
            if opt.binary {
                q.save_binary(&f);
            } else {
                q.save_to_file(&f);
            }
            println!("OK");
        }
        "QPOP" => {
            if let Some(q) = storage.queues.get_mut(name) {
                println!("{}", q.pop());
                let f = struct_file(&opt.file, "queue", name);
                if opt.binary {
                    q.save_binary(&f);
                } else {
                    q.save_to_file(&f);
                }
            } else {
                eprintln!("No queue {name}");
                return 3;
            }
        }
        "QPEEK" => {
            if let Some(q) = storage.queues.get(name) {
                println!("{}", q.peek());
            } else {
                eprintln!("No queue {name}");
                return 3;
            }
        }
        "AADD" => {
            if parts.len() < 3 {
                return 2;
            }
            let value = parts[2];
            let a = storage.arrays.entry(name.to_string()).or_insert_with(MyArray::new);
            a.push_back(value.to_string());
            let f = struct_file(&opt.file, "array", name);
            if opt.binary {
                a.save_binary(&f);
            } else {
                a.save_to_file(&f);
            }
            println!("OK");
        }
        "AGET" => {
            if parts.len() < 3 {
                return 2;
            }
            let idx: i64 = match parts[2].parse() {
                Ok(n) => n,
                Err(_) => return 2,
            };
            if let Some(a) = storage.arrays.get(name) {
                println!("{}", a.get(idx));
            } else {
                eprintln!("No array {name}");
                return 3;
            }
        }
        "TADD" => {
            if parts.len() < 3 {
                return 2;
            }
            let key = parts[2];
            let t = storage.trees.entry(name.to_string()).or_insert_with(RBTree::new);
            t.insert(key.to_string());
            let f = struct_file(&opt.file, "tree", name);
            if opt.binary {
                t.save_binary(&f);
            } else {
                t.save_to_file(&f);
            }
            println!("OK");
        }
        "TFIND" => {
            if parts.len() < 3 {
                return 2;
            }
            let key = parts[2];
            if let Some(t) = storage.trees.get(name) {
                println!("{}", if t.find(key) { "FOUND" } else { "NOT_FOUND" });
            } else {
                eprintln!("No tree {name}");
                return 3;
            }
        }
        "TDEL" => {
            if parts.len() < 3 {
                return 2;
            }
            let key = parts[2];
            if let Some(t) = storage.trees.get_mut(name) {
                t.remove(key);
                let f = struct_file(&opt.file, "tree", name);
                if opt.binary {
                    t.save_binary(&f);
                } else {
                    t.save_to_file(&f);
                }
                println!("OK");
            } else {
                eprintln!("No tree {name}");
                return 3;
            }
        }
        "HINS" => {
            if parts.len() < 4 {
                return 2;
            }
            let key = parts[2];
            let value = parts[3];
            let h = storage
                .chaintables
                .entry(name.to_string())
                .or_insert_with(|| Chaintable::new(10));
            h.insert(key.to_string(), value.to_string());
            let f = struct_file(&opt.file, "chain", name);
            if opt.binary {
                h.save_binary(&f);
            } else {
                h.save_to_file(&f);
            }
            println!("OK");
        }
        "HGET" => {
            if parts.len() < 3 {
                return 2;
            }
            let key = parts[2];
            if let Some(h) = storage.chaintables.get(name) {
                println!("{}", h.get(key));
            } else {
                eprintln!("No chaintable {name}");
                return 3;
            }
        }
        "HDEL" => {
            if parts.len() < 3 {
                return 2;
            }
            let key = parts[2];
            if let Some(h) = storage.chaintables.get_mut(name) {
                h.remove(key);
                let f = struct_file(&opt.file, "chain", name);
                if opt.binary {
                    h.save_binary(&f);
                } else {
                    h.save_to_file(&f);
                }
                println!("OK");
            } else {
                eprintln!("No chaintable {name}");
                return 3;
            }
        }
        "CINS" => {
            if parts.len() < 4 {
                return 2;
            }
            let key = parts[2];
            let value = parts[3];
            let h = storage
                .cuckootables
                .entry(name.to_string())
                .or_insert_with(|| Cuckootable::new(10));
            h.insert(key.to_string(), value.to_string());
            let f = struct_file(&opt.file, "cuckoo", name);
            if opt.binary {
                h.save_binary(&f);
            } else {
                h.save_to_file(&f);
            }
            println!("OK");
        }
        "CGET" => {
            if parts.len() < 3 {
                return 2;
            }
            let key = parts[2];
            if let Some(h) = storage.cuckootables.get(name) {
                println!("{}", h.get(key));
            } else {
                eprintln!("No cuckootable {name}");
                return 3;
            }
        }
        _ => {
            eprintln!("Unknown command: {cmd}");
            return 2;
        }
    }
    0
}

fn main() {
    let opt = match parse_args() {
        Some(o) => o,
        None => {
            eprintln!(
                "Usage: {} --file <path> [--format text|binary] --query 'CMD NAME [ARGS]'",
                env::args().next().unwrap_or_default()
            );
            std::process::exit(1);
        }
    };

    let mut storage = Storage::new();
    let rc = run_query(&mut storage, &opt.query, &opt);
    std::process::exit(rc);
}