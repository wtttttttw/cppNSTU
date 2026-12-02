use serde::{Deserialize, Serialize};
use std::collections::VecDeque;
use std::fs::File;
use std::io::{self, BufRead, BufReader, Write};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct MyQueue {
    data: VecDeque<String>,
}

impl MyQueue {
    pub fn new() -> Self {
        Self {
            data: VecDeque::new(),
        }
    }

    pub fn create(&mut self) {
        self.data.clear();
        self.data.reserve(4);
    }

    pub fn push(&mut self, val: String) {
        self.data.push_back(val);
    }

    pub fn pop(&mut self) -> String {
        self.data.pop_front().unwrap_or_else(|| String::from("EMPTY"))
    }

    pub fn peek(&self) -> String {
        self.data.front().cloned().unwrap_or_else(|| String::from("EMPTY"))
    }

    pub fn swap(&mut self, other: &mut Self) {
        std::mem::swap(&mut self.data, &mut other.data);
    }

    pub fn print(&self) {
        print!("-> ");
        for item in &self.data {
            print!("{item} ");
        }
        println!();
    }

    pub fn save_to_file(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if writeln!(f, "Q").is_err() {
                return false;
            }
            for item in &self.data {
                if writeln!(f, "{item}").is_err() {
                    return false;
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
        let mut reader = BufReader::new(file);
        let mut marker = String::new();
        if reader.read_line(&mut marker).is_err() || marker.trim() != "Q" {
            return false;
        }
        let mut loaded = Self::new();
        for line in reader.lines() {
            match line {
                Ok(l) => loaded.push(l),
                Err(_) => return false,
            }
        }
        self.swap(&mut loaded);
        true
    }

    pub fn save_binary(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if f.write_all(b"Q").is_err() {
                return false;
            }
            let count = self.data.len() as u32;
            if f.write_all(&count.to_le_bytes()).is_err() {
                return false;
            }
            for item in &self.data {
                let len = item.len() as u32;
                if f.write_all(&len.to_le_bytes()).is_err() {
                    return false;
                }
                if f.write_all(item.as_bytes()).is_err() {
                    return false;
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
        if f.read_exact(&mut marker).is_err() || marker[0] != b'Q' {
            return false;
        }
        let mut count_bytes = [0u8; 4];
        if f.read_exact(&mut count_bytes).is_err() {
            return false;
        }
        let count = u32::from_le_bytes(count_bytes);
        let mut loaded = Self::new();
        for _ in 0..count {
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
                Ok(s) => loaded.push(s),
                Err(_) => return false,
            }
        }
        self.swap(&mut loaded);
        true
    }
}

impl Default for MyQueue {
    fn default() -> Self {
        Self::new()
    }
}