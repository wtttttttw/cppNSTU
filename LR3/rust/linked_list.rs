use serde::{Deserialize, Serialize};
use std::fs::File;
use std::io::{BufRead, BufReader, Read, Write};

#[derive(Debug, Clone, Serialize, Deserialize)]
struct Node {
    value: String,
    next: Option<Box<Node>>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ForwardList {
    head: Option<Box<Node>>,
}

impl ForwardList {
    pub fn new() -> Self {
        Self { head: None }
    }

    pub fn push_front(&mut self, val: String) {
        let new_node = Box::new(Node {
            value: val,
            next: self.head.take(),
        });
        self.head = Some(new_node);
    }

    pub fn push_back(&mut self, val: String) {
        let new_node = Box::new(Node {
            value: val,
            next: None,
        });
        if self.head.is_none() {
            self.head = Some(new_node);
            return;
        }
        let mut cur = &mut self.head;
        while let Some(node) = cur {
            if node.next.is_none() {
                node.next = Some(new_node);
                return;
            }
            cur = &mut node.next;
        }
    }

    pub fn pop_front(&mut self) -> String {
        if let Some(node) = self.head.take() {
            self.head = node.next;
            return node.value;
        }
        String::from("EMPTY")
    }

    pub fn pop_back(&mut self) -> String {
        if self.head.is_none() {
            return String::from("EMPTY");
        }
        if self.head.as_ref().unwrap().next.is_none() {
            let node = self.head.take().unwrap();
            return node.value;
        }
        let mut cur = &mut self.head;
        loop {
            let next = cur.as_ref().unwrap().next.as_ref().unwrap().next.is_none();
            if next {
                let removed = cur.as_mut().unwrap().next.take().unwrap();
                return removed.value;
            }
            cur = &mut cur.as_mut().unwrap().next;
        }
    }

    pub fn get_first(&self) -> String {
        match &self.head {
            Some(node) => node.value.clone(),
            None => String::from("EMPTY"),
        }
    }

    pub fn get_last(&self) -> String {
        if self.head.is_none() {
            return String::from("EMPTY");
        }
        let mut cur = &self.head;
        while let Some(node) = cur {
            if node.next.is_none() {
                return node.value.clone();
            }
            cur = &node.next;
        }
        String::from("EMPTY")
    }

    pub fn find(&self, target: &str) -> bool {
        let mut cur = &self.head;
        while let Some(node) = cur {
            if node.value == target {
                return true;
            }
            cur = &node.next;
        }
        false
    }

    pub fn remove(&mut self, target: &str) {
        if self.head.as_ref().is_some_and(|n| n.value == target) {
            let node = self.head.take().unwrap();
            self.head = node.next;
            return;
        }
        let mut cur = &mut self.head;
        loop {
            let should_remove = cur
                .as_ref()
                .and_then(|n| n.next.as_ref())
                .is_some_and(|n| n.value == target);
            if should_remove {
                let removed = cur.as_mut().unwrap().next.take().unwrap();
                cur.as_mut().unwrap().next = removed.next;
                return;
            }
            if cur.as_ref().unwrap().next.is_none() {
                return;
            }
            cur = &mut cur.as_mut().unwrap().next;
        }
    }

    pub fn insert_before(&mut self, target: &str, val: String) {
        if self.head.as_ref().is_some_and(|n| n.value == target) {
            let new_node = Box::new(Node {
                value: val,
                next: self.head.take(),
            });
            self.head = Some(new_node);
            return;
        }
        let mut cur = &mut self.head;
        loop {
            let found = cur
                .as_ref()
                .and_then(|n| n.next.as_ref())
                .is_some_and(|n| n.value == target);
            if found {
                let new_node = Box::new(Node {
                    value: val,
                    next: cur.as_mut().unwrap().next.take(),
                });
                cur.as_mut().unwrap().next = Some(new_node);
                return;
            }
            if cur.as_ref().unwrap().next.is_none() {
                return;
            }
            cur = &mut cur.as_mut().unwrap().next;
        }
    }

    pub fn insert_after(&mut self, target: &str, val: String) {
        let mut cur = &mut self.head;
        while let Some(node) = cur {
            if node.value == target {
                let new_node = Box::new(Node {
                    value: val,
                    next: node.next.take(),
                });
                node.next = Some(new_node);
                return;
            }
            cur = &mut node.next;
        }
    }
    
        pub fn remove_after(&mut self, target: &str) {
        let mut cur = &mut self.head;
        while let Some(node) = cur {
            if node.value == target {
                if let Some(removed) = node.next.take() {
                    node.next = removed.next;
                }
                return;
            }
            cur = &mut node.next;
        }
    }

    pub fn remove_before(&mut self, target: &str) {
        if self.head.is_none() || self.head.as_ref().unwrap().next.is_none() {
            return;
        }
        if self.head.as_ref().unwrap().next.as_ref().unwrap().value == target {
            self.pop_front();
            return;
        }
        let mut cur = &mut self.head;
        loop {
            let next_next_is_target = cur
                .as_ref()
                .and_then(|n| n.next.as_ref())
                .and_then(|n| n.next.as_ref())
                .map_or(false, |n| n.value == target);
            
            if next_next_is_target {
                if let Some(removed) = cur.as_mut().unwrap().next.take() {
                    cur.as_mut().unwrap().next = removed.next;
                }
                return;
            }
            
            if cur.as_ref().unwrap().next.is_none() || cur.as_ref().unwrap().next.as_ref().unwrap().next.is_none() {
                return;
            }
            
            cur = &mut cur.as_mut().unwrap().next;
        }
    }

    pub fn swap(&mut self, other: &mut Self) {
        std::mem::swap(&mut self.head, &mut other.head);
    }

    pub fn print(&self) {
        let mut cur = &self.head;
        while let Some(node) = cur {
            print!("-> {} ", node.value);
            cur = &node.next;
        }
        println!();
    }

    // ---------- Текстовая сериализация ----------
    pub fn save_to_file(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if writeln!(f, "L").is_err() {
                return false;
            }
            let mut cur = &self.head;
            while let Some(node) = cur {
                if writeln!(f, "{}", node.value).is_err() {
                    return false;
                }
                cur = &node.next;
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
        if reader.read_line(&mut marker).is_err() || marker.trim() != "L" {
            return false;
        }
        let mut loaded = Self::new();
        for line in reader.lines() {
            match line {
                Ok(l) => loaded.push_back(l),
                Err(_) => return false,
            }
        }
        self.swap(&mut loaded);
        true
    }

    // ---------- Бинарная сериализация ----------
    pub fn save_binary(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if f.write_all(b"L").is_err() {
                return false;
            }
            let mut items: Vec<&str> = Vec::new();
            let mut cur = &self.head;
            while let Some(node) = cur {
                items.push(&node.value);
                cur = &node.next;
            }
            let count = items.len() as u32;
            if f.write_all(&count.to_le_bytes()).is_err() {
                return false;
            }
            for item in items {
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
        if f.read_exact(&mut marker).is_err() || marker[0] != b'L' {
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
                Ok(s) => loaded.push_back(s),
                Err(_) => return false,
            }
        }
        self.swap(&mut loaded);
        true
    }
}

impl Default for ForwardList {
    fn default() -> Self {
        Self::new()
    }
}
