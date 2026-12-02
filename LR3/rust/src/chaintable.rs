use serde::{Deserialize, Serialize};
use std::fs::File;
use std::io::{self, Write};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Chaintable {
    buckets: Vec<Vec<(String, String)>>,
    capacity: usize,
}

impl Chaintable {
    pub fn new(cap: usize) -> Self {
        let capacity = if cap < 4 { 4 } else { cap };
        Self {
            buckets: vec![Vec::new(); capacity],
            capacity,
        }
    }

    fn hash_func(&self, key: &str) -> usize {
        let mut hash: i64 = 0;
        for c in key.bytes() {
            hash = (hash.wrapping_mul(31).wrapping_add(i64::from(c))).rem_euclid(self.capacity as i64);
        }
        hash as usize
    }

    pub fn insert(&mut self, key: String, value: String) {
        let idx = self.hash_func(&key);
        for entry in &mut self.buckets[idx] {
            if entry.0 == key {
                entry.1 = value;
                return;
            }
        }
        self.buckets[idx].push((key, value));
    }

    pub fn get(&self, key: &str) -> String {
        let idx = self.hash_func(key);
        for entry in &self.buckets[idx] {
            if entry.0 == key {
                return entry.1.clone();
            }
        }
        String::from("NOT_FOUND")
    }

    pub fn remove(&mut self, key: &str) {
        let idx = self.hash_func(key);
        self.buckets[idx].retain(|e| e.0 != key);
    }

    pub fn get_size(&self) -> usize {
        self.buckets.iter().map(|b| b.len()).sum()
    }

    pub fn swap(&mut self, other: &mut Self) {
        std::mem::swap(&mut self.buckets, &mut other.buckets);
        std::mem::swap(&mut self.capacity, &mut other.capacity);
    }

    pub fn print(&self) {
        println!("--- Hash Table (Chaining) ---");
        for (i, bucket) in self.buckets.iter().enumerate() {
            print!("Bucket_{i}: ");
            if bucket.is_empty() {
                println!("-> EMPTY");
            } else {
                for (k, v) in bucket {
                    print!("-> {k}:{v} ");
                }
                println!();
            }
        }
    }

    pub fn save_to_file(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if writeln!(f, "H").is_err() {
                return false;
            }
            for bucket in &self.buckets {
                for (k, v) in bucket {
                    if writeln!(f, "{k} {v}").is_err() {
                        return false;
                    }
                }
            }
            return true;
        }
        false
    }

    pub fn load_from_file(&mut self, file_name: &str) -> bool {
        let file = match File::open(file_name) {
            Ok(f) => f,
            Err(_) => return false,
        };
        let mut reader = std::io::BufReader::new(file);
        let mut marker = String::new();
        if reader.read_line(&mut marker).is_err() || marker.trim() != "H" {
            return false;
        }
        let mut loaded = Self::new(self.capacity);
        for line in std::io::BufRead::lines(reader) {
            match line {
                Ok(l) => {
                    let parts: Vec<&str> = l.splitn(2, ' ').collect();
                    if parts.len() == 2 {
                        loaded.insert(parts[0].to_string(), parts[1].to_string());
                    }
                }
                Err(_) => return false,
            }
        }
        self.swap(&mut loaded);
        true
    }

    pub fn save_binary(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if f.write_all(b"H").is_err() {
                return false;
            }
            let mut items: Vec<(&str, &str)> = Vec::new();
            for bucket in &self.buckets {
                for (k, v) in bucket {
                    items.push((k.as_str(), v.as_str()));
                }
            }
            let count = items.len() as u32;
            if f.write_all(&count.to_le_bytes()).is_err() {
                return false;
            }
            for (k, v) in items {
                for s in [k, v] {
                    let len = s.len() as u32;
                    if f.write_all(&len.to_le_bytes()).is_err() {
                        return false;
                    }
                    if f.write_all(s.as_bytes()).is_err() {
                        return false;
                    }
                }
            }
            return true;
        }
        false
    }

    pub fn load_binary(&mut self, file_name: &str) -> bool {
        let mut f = match File::open(file_name) {
            Ok(f) => f,
            Err(_) => return false,
        };
        let mut marker = [0u8; 1];
        if f.read_exact(&mut marker).is_err() || marker[0] != b'H' {
            return false;
        }
        let mut count_bytes = [0u8; 4];
        if f.read_exact(&mut count_bytes).is_err() {
            return false;
        }
        let count = u32::from_le_bytes(count_bytes);
        let mut loaded = Self::new(self.capacity);
        for _ in 0..count {
            let mut k = String::new();
            let mut v = String::new();
            for s in [&mut k, &mut v] {
                let mut len_bytes = [0u8; 4];
                if f.read_exact(&mut len_bytes).is_err() {
                    return false;
                }
                let len = u32::from_le_bytes(len_bytes) as usize;
                let mut buf = vec![0u8; len];
                if len > 0 && f.read_exact(&mut buf).is_err() {
                    return false;
                }
                match String::from_utf8(buf) {
                    Ok(st) => *s = st,
                    Err(_) => return false,
                }
            }
            loaded.insert(k, v);
        }
        self.swap(&mut loaded);
        true
    }
}