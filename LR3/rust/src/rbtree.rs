use serde::{Deserialize, Serialize};
use std::fs::File;
use std::io::{self, BufRead, BufReader, Write};

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
enum Color {
    Red,
    Black,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
struct Node {
    key: String,
    num_key: i64,
    color: Color,
    left: Option<Box<Node>>,
    right: Option<Box<Node>>,
    parent: Option<*mut Node>,
}

impl Node {
    fn new(key: String, color: Color) -> Self {
        let num_key = key.parse::<i64>().unwrap_or(0);
        Self {
            key,
            num_key,
            color,
            left: None,
            right: None,
            parent: None,
        }
    }
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct RBTree {
    root: Option<Box<Node>>,
}

impl RBTree {
    pub fn new() -> Self {
        Self { root: None }
    }

    fn get_num_key(node: &Node) -> i64 {
        node.num_key
    }

    pub fn insert(&mut self, key: String) {
        let num_key = match key.parse::<i64>() {
            Ok(n) => n,
            Err(_) => return,
        };
        let mut z = Box::new(Node::new(key, Color::Red));
        let mut y: Option<*mut Node> = None;
        let mut x = self.root.as_deref_mut();

        while let Some(node) = x {
            y = Some(node as *mut Node);
            if num_key < node.num_key {
                x = node.left.as_deref_mut();
            } else if num_key > node.num_key {
                x = node.right.as_deref_mut();
            } else {
                return;
            }
        }
        z.parent = y;

        let z_ptr = &*z as *const Node as *mut Node;
        if let Some(y_ptr) = y {
            unsafe {
                if num_key < (*y_ptr).num_key {
                    (*y_ptr).left = Some(z);
                } else {
                    (*y_ptr).right = Some(z);
                }
            }
        } else {
            self.root = Some(z);
        }
        self.fix_insert(z_ptr);
    }

    fn rotate_left(&mut self, x: *mut Node) {
        unsafe {
            let y = (*x).right.take().expect("rotate_left: right child must exist");
            let y_ptr = &*y as *const Node as *mut Node;
            (*x).right = y.left.take();
            if let Some(ref mut rl) = (*x).right {
                rl.parent = Some(x);
            }
            let x_parent = (*x).parent;
            (*y).parent = x_parent;
            if x_parent.is_none() {
                // x is root — need to replace root
                let old_root = self.root.take().unwrap();
                let mut new_root = y;
                new_root.left = Some(old_root);
                if let Some(ref mut nl) = new_root.left {
                    nl.parent = Some(&*new_root as *const Node as *mut Node);
                }
                self.root = Some(new_root);
                return;
            }
            let y_parent = (*y).parent.unwrap();
            if x == (*y_parent).left.as_ref().map(|n| &**n as *const Node as *mut Node).unwrap_or(std::ptr::null_mut()) {
                (*y_parent).left = Some(y);
            } else {
                (*y_parent).right = Some(y);
            }
            (*y).left = Some(Box::from_raw(x));
            if let Some(ref mut yl) = (*y).left {
                yl.parent = Some(y_ptr);
            }
        }
    }

    fn rotate_right(&mut self, x: *mut Node) {
        unsafe {
            let y = (*x).left.take().expect("rotate_right: left child must exist");
            let y_ptr = &*y as *const Node as *mut Node;
            (*x).left = y.right.take();
            if let Some(ref mut lr) = (*x).left {
                lr.parent = Some(x);
            }
            let x_parent = (*x).parent;
            (*y).parent = x_parent;
            if x_parent.is_none() {
                let old_root = self.root.take().unwrap();
                let mut new_root = y;
                new_root.right = Some(old_root);
                if let Some(ref mut nr) = new_root.right {
                    nr.parent = Some(&*new_root as *const Node as *mut Node);
                }
                self.root = Some(new_root);
                return;
            }
            let y_parent = (*y).parent.unwrap();
            if x == (*y_parent).right.as_ref().map(|n| &**n as *const Node as *mut Node).unwrap_or(std::ptr::null_mut()) {
                (*y_parent).right = Some(y);
            } else {
                (*y_parent).left = Some(y);
            }
            (*y).right = Some(Box::from_raw(x));
            if let Some(ref mut yr) = (*y).right {
                yr.parent = Some(y_ptr);
            }
        }
    }

    fn fix_insert(&mut self, mut z: *mut Node) {
        unsafe {
            while let Some(p) = (*z).parent {
                if (*p).color == Color::Black {
                    break;
                }
                let gp = (*p).parent.unwrap();
                if p == (*gp).left.as_ref().map(|n| &**n as *const Node as *mut Node).unwrap_or(std::ptr::null_mut()) {
                    let mut y = (*gp).right.as_ref().map(|n| &**n as *const Node as *mut Node).unwrap_or(std::ptr::null_mut());
                    if !y.is_null() && (*y).color == Color::Red {
                        (*p).color = Color::Black;
                        (*y).color = Color::Black;
                        (*gp).color = Color::Red;
                        z = gp;
                    } else {
                        if z == (*p).right.as_ref().map(|n| &**n as *const Node as *mut Node).unwrap_or(std::ptr::null_mut()) {
                            z = p;
                            self.rotate_left(z);
                        }
                        let p_new = (*z).parent.unwrap();
                        let gp_new = (*p_new).parent.unwrap();
                        (*p_new).color = Color::Black;
                        (*gp_new).color = Color::Red;
                        self.rotate_right(gp_new);
                    }
                } else {
                    let mut y = (*gp).left.as_ref().map(|n| &**n as *const Node as *mut Node).unwrap_or(std::ptr::null_mut());
                    if !y.is_null() && (*y).color == Color::Red {
                        (*p).color = Color::Black;
                        (*y).color = Color::Black;
                        (*gp).color = Color::Red;
                        z = gp;
                    } else {
                        if z == (*p).left.as_ref().map(|n| &**n as *const Node as *mut Node).unwrap_or(std::ptr::null_mut()) {
                            z = p;
                            self.rotate_right(z);
                        }
                        let p_new = (*z).parent.unwrap();
                        let gp_new = (*p_new).parent.unwrap();
                        (*p_new).color = Color::Black;
                        (*gp_new).color = Color::Red;
                        self.rotate_left(gp_new);
                    }
                }
            }
            if let Some(ref mut r) = self.root {
                r.color = Color::Black;
            }
        }
    }

    pub fn find(&self, key: &str) -> bool {
        let num_key = match key.parse::<i64>() {
            Ok(n) => n,
            Err(_) => return false,
        };
        let mut cur = self.root.as_deref();
        while let Some(node) = cur {
            if node.num_key == num_key {
                return true;
            } else if num_key < node.num_key {
                cur = node.left.as_deref();
            } else {
                cur = node.right.as_deref();
            }
        }
        false
    }

    pub fn remove(&mut self, key: &str) {
        let num_key = match key.parse::<i64>() {
            Ok(n) => n,
            Err(_) => return,
        };
        // Упрощённое удаление: перестраиваем дерево без удаляемого ключа
        let mut items: Vec<String> = Vec::new();
        self.collect_in_order(self.root.as_deref(), &mut items);
        self.root = None;
        for item in items {
            let n = item.parse::<i64>().unwrap_or(0);
            if n != num_key {
                self.insert(item);
            }
        }
    }

    fn collect_in_order(&self, node: Option<&Node>, items: &mut Vec<String>) {
        if let Some(n) = node {
            self.collect_in_order(n.left.as_deref(), items);
            items.push(n.key.clone());
            self.collect_in_order(n.right.as_deref(), items);
        }
    }

    fn save_pre_order_helper(&self, node: Option<&Node>, out: &mut String) {
        if let Some(n) = node {
            out.push_str(&n.key);
            out.push(' ');
            out.push(if n.color == Color::Red { 'R' } else { 'B' });
            out.push(' ');
            self.save_pre_order_helper(n.left.as_deref(), out);
            self.save_pre_order_helper(n.right.as_deref(), out);
        }
    }

    fn pre_order_helper(&self, node: Option<&Node>) {
        if let Some(n) = node {
            print!("{}({}) ", n.key, if n.color == Color::Red { "R" } else { "B" });
            self.pre_order_helper(n.left.as_deref());
            self.pre_order_helper(n.right.as_deref());
        }
    }

    fn in_order_helper(&self, node: Option<&Node>) {
        if let Some(n) = node {
            self.in_order_helper(n.left.as_deref());
            print!("{}({}) ", n.key, if n.color == Color::Red { "R" } else { "B" });
            self.in_order_helper(n.right.as_deref());
        }
    }

    fn post_order_helper(&self, node: Option<&Node>) {
        if let Some(n) = node {
            self.post_order_helper(n.left.as_deref());
            self.post_order_helper(n.right.as_deref());
            print!("{}({}) ", n.key, if n.color == Color::Red { "R" } else { "B" });
        }
    }

    pub fn print_pre_order(&self) {
        if self.root.is_none() {
            println!("-> EMPTY");
            return;
        }
        print!("-> PreOrder:  ");
        self.pre_order_helper(self.root.as_deref());
        println!();
    }

    pub fn print_in_order(&self) {
        if self.root.is_none() {
            println!("-> EMPTY");
            return;
        }
        print!("-> InOrder:   ");
        self.in_order_helper(self.root.as_deref());
        println!();
    }

    pub fn print_post_order(&self) {
        if self.root.is_none() {
            println!("-> EMPTY");
            return;
        }
        print!("-> PostOrder: ");
        self.post_order_helper(self.root.as_deref());
        println!();
    }

    pub fn swap(&mut self, other: &mut Self) {
        std::mem::swap(&mut self.root, &mut other.root);
    }

    pub fn save_to_file(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if writeln!(f, "R").is_err() {
                return false;
            }
            let mut pre = String::new();
            self.save_pre_order_helper(self.root.as_deref(), &mut pre);
            let mut items: Vec<(&str, &str)> = Vec::new();
            let mut parts = pre.split_whitespace();
            while let (Some(key), Some(color)) = (parts.next(), parts.next()) {
                items.push((key, color));
            }
            for (key, _) in items {
                if writeln!(f, "{key}").is_err() {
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
        if reader.read_line(&mut marker).is_err() || marker.trim() != "R" {
            return false;
        }
        let mut loaded = Self::new();
        for line in reader.lines() {
            match line {
                Ok(l) => {
                    if !l.is_empty() {
                        loaded.insert(l);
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
            if f.write_all(b"R").is_err() {
                return false;
            }
            let mut pre = String::new();
            self.save_pre_order_helper(self.root.as_deref(), &mut pre);
            let keys: Vec<&str> = pre
                .split_whitespace()
                .enumerate()
                .filter(|(i, _)| i % 2 == 0)
                .map(|(_, s)| s)
                .collect();
            let count = keys.len() as u32;
            if f.write_all(&count.to_le_bytes()).is_err() {
                return false;
            }
            for k in keys {
                let len = k.len() as u32;
                if f.write_all(&len.to_le_bytes()).is_err() {
                    return false;
                }
                if f.write_all(k.as_bytes()).is_err() {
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
        if f.read_exact(&mut marker).is_err() || marker[0] != b'R' {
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
                Ok(s) => loaded.insert(s),
                Err(_) => return false,
            }
        }
        self.swap(&mut loaded);
        true
    }
}

impl Default for RBTree {
    fn default() -> Self {
        Self::new()
    }
}