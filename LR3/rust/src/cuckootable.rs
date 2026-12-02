use serde::{Deserialize, Serialize};
use std::fs::File;
use std::io::{self, Write};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Cuckootable {
    table1: Vec<Option<(String, String)>>,
    table2: Vec<Option<(String, String)>>,
    capacity: usize,
    max_kicks: usize,
}

impl Cuckootable {
    pub fn new(cap: usize) -> Self {
        let capacity = if cap < 8 { 8 } else { cap };
        Self {
            table1: vec![None; capacity],
            table2: vec![None; capacity],
            capacity,
            max_kicks: 500,
        }
    }

    fn hash1(&self, key: &str) -> usize {
        let mut h: u64 = 5381;
        for c in key.bytes() {
            h = h.wrapping_mul(33).wrapping_add(u64::from(c));
        }
        (h % self.capacity as u64) as usize
    }

    fn hash2(&self, key: &str) -> usize {
        let mut h: u64 = 0;
        for c in key.bytes() {
            h = h.wrapping_mul(131).wrapping_add(u64::from(c)) ^ (h >> 3);
        }
        (h % self.capacity as u64) as usize
    }

    fn insert_internal(&mut self, key: &str, value: &str) -> bool {
        let kv = (key.to_string(), value.to_string());
        let h1 = self.hash1(key);
        let h2 = self.hash2(key);
        if let Some(ref e) = self.table1[h1] {
            if e.0 == key {
                self.table1[h1] = Some(kv);
                return true;
            }
        }
        if let Some(ref e) = self.table2[h2] {
            if e.0 == key {
                self.table2[h2] = Some(kv);
                return true;
            }
        }

        let mut cur_key = key.to_string();
        let mut cur_kv = kv;
        for _ in 0..self.max_kicks {
            let pos1 = self.hash1(&cur_key);
            if self.table1[pos1].is_none() {
                self.table1[pos1] = Some(cur_kv);
                return true;
            }
            let old = self.table1[pos1].take().unwrap();
            self.table1[pos1] = Some(cur_kv);
            cur_key = old.0;
            cur_kv = old;

            let pos2 = self.hash2(&cur_key);
            if self.table2[pos2].is_none() {
                self.table2[pos2] = Some(cur_kv);
                return true;
            }
            let old = self.table2[pos2].take().unwrap();
            self.table2[pos2] = Some(cur_kv);
            cur_key = old.0;
            cur_kv = old;
        }
        false
    }

    fn rehash(&mut self) {
        let mut all_items: Vec<(String, String)> = Vec::new();
        for slot in &self.table1 {
            if let Some(ref e) = slot {
                all_items.push(e.clone());
            }
        }
        for slot in &self.table2 {
            if let Some(ref e) = slot {
                all_items.push(e.clone());
            }
        }
        let mut success = false;
        let mut new_capacity = self.capacity;
        while !success {
            new_capacity *= 2;
            let mut temp = Self::new(new_capacity);
            success = true;
            for (k, v) in &all_items {
                if !temp.insert_internal(k, v) {
                    success = false;
                    break;
                }
            }
            if success {
                self.table1 = temp.table1;
                self.table2 = temp.table2;
                self.capacity = temp.capacity;
            }
        }
    }

    pub fn insert(&mut self, key: String, value: String) {
        for _ in 0..10 {
            if self.insert_internal(&key, &value) {
                return;
            }
            self.rehash();
        }
        eprintln!("Error: Cuckoo hash cycle detected! Could not insert {key}");
    }

    pub fn get(&self, key: &str) -> String {
        let h1 = self.hash1(key);
        if let Some(ref e) = self.table1[h1] {
            if e.0 == key {
                return e.1.clone();
            }
        }
        let h2 = self.hash2(key);
        if let Some(ref e) = self.table2[h2] {
            if e.0 == key {
                return e.1.clone();
            }
        }
        String::from("NOT_FOUND")
    }

    pub fn remove(&mut self, key: &str) {
        let h1 = self.hash1(key);
        if let Some(ref e) = self.table1[h1] {
            if e.0 == key {
                self.table1[h1] = None;
                return;
            }
        }
        let h2 = self.hash2(key);
        if let Some(ref e) = self.table2[h2] {
            if e.0 == key {
                self.table2[h2] = None;
            }
        }
    }

    pub fn swap(&mut self, other: &mut Self) {
        std::mem::swap(&mut self.table1, &mut other.table1);
        std::mem::swap(&mut self.table2, &mut other.table2);
        std::mem::swap(&mut self.capacity, &mut other.capacity);
        std::mem::swap(&mut self.max_kicks, &mut other.max_kicks);
    }

    pub fn print(&self) {
        println!("--- Cuckoo Hash Table (cap={}) ---", self.capacity);
        println!("Table1:");
        for (i, slot) in self.table1.iter().enumerate() {
            if let Some(ref e) = slot {
                println!("  [{i}] {}:{}", e.0, e.1);
            }
        }
        println!("Table2:");
        for (i, slot) in self.table2.iter().enumerate() {
            if let Some(ref e) = slot {
                println!("  [{i}] {}:{}", e.0, e.1);
            }
        }
    }

    pub fn save_to_file(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if writeln!(f, "C").is_err() {
                return false;
            }
            if writeln!(f, "{}", self.capacity).is_err() {
                return false;
            }
            for slot in &self.table1 {
                if let Some(ref e) = slot {
                    if writeln!(f, "1 {}:{}", e.0, e.1).is_err() {
                        return false;
                    }
                }
            }
            for slot in &self.table2 {
                if let Some(ref e) = slot {
                    if writeln!(f, "2 {}:{}", e.0, e.1).is_err() {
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
        if reader.read_line(&mut marker).is_err() || marker.trim() != "C" {
            return false;
        }
        let mut cap_str = String::new();
        if reader.read_line(&mut cap_str).is_err() {
            return false;
        }
        let cap: usize = match cap_str.trim().parse() {
            Ok(c) => c,
            Err(_) => return false,
        };
        let mut loaded = Self::new(cap);
        for line in std::io::BufRead::lines(reader) {
            match line {
                Ok(l) => {
                    let parts: Vec<&str> = l.splitn(2, ' ').collect();
                    if parts.len() == 2 {
                        let kv: Vec<&str> = parts[1].splitn(2, ':').collect();
                        if kv.len() == 2 {
                            loaded.insert(kv[0].to_string(), kv[1].to_string());
                        }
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
            if f.write_all(b"C").is_err() {
                return false;
            }
            let cap = self.capacity as u32;
            if f.write_all(&cap.to_le_bytes()).is_err() {
                return false;
            }
            let mut count = 0u32;
            for slot in self.table1.iter().chain(self.table2.iter()) {
                if slot.is_some() {
                    count += 1;
                }
            }
            if f.write_all(&count.to_le_bytes()).is_err() {
                return false;
            }
            for slot in &self.table1 {
                if let Some(ref e) = slot {
                    if f.write_all(&[1u8]).is_err() {
                        return false;
                    }
                    let combined = format!("{}:{}", e.0, e.1);
                    let len = combined.len() as u32;
                    if f.write_all(&len.to_le_bytes()).is_err() {
                        return false;
                    }
                    if f.write_all(combined.as_bytes()).is_err() {
                        return false;
                    }
                }
            }
            for slot in &self.table2 {
                if let Some(ref e) = slot {
                    if f.write_all(&[2u8]).is_err() {
                        return false;
                    }
                    let combined = format!("{}:{}", e.0, e.1);
                    let len = combined.len() as u32;
                    if f.write_all(&len.to_le_bytes()).is_err() {
                        return false;
                    }
                    if f.write_all(combined.as_bytes()).is_err() {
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
        if f.read_exact(&mut marker).is_err() || marker[0] != b'C' {
            return false;
        }
        let mut cap_bytes = [0u8; 4];
        if f.read_exact(&mut cap_bytes).is_err() {
            return false;
        }
        let cap = u32::from_le_bytes(cap_bytes) as usize;
        let mut count_bytes = [0u8; 4];
        if f.read_exact(&mut count_bytes).is_err() {
            return false;
        }
        let count = u32::from_le_bytes(count_bytes);
        let mut loaded = Self::new(cap);
        for _ in 0..count {
            let mut t = [0u8; 1];
            if f.read_exact(&mut t).is_err() {
                return false;
            }
            let mut len_bytes = [0u8; 4];
            if f.read_exact(&mut len_bytes).is_err() {
                return false;
            }
            let len = u32::from_le_bytes(len_bytes) as usize;
            let mut buf = vec![0u8; len];
            if len > 0 && f.read_exact(&mut buf).is_err() {
                return false;
            }
            let s = match String::from_utf8(buf) {
                Ok(s) => s,
                Err(_) => return false,
            };
            let parts: Vec<&str> = s.splitn(2, ':').collect();
            if parts.len() == 2 {
                loaded.insert(parts[0].to_string(), parts[1].to_string());
            }
        }
        self.swap(&mut loaded);
        true
    }
}