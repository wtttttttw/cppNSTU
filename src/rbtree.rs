use std::fs::File;
use std::io::{BufRead, BufReader, Read, Write};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Color {
    Red,
    Black,
}

#[derive(Debug, Clone)]
struct Node {
    key: String,
    num_key: i64,
    color: Color,
    left: Option<Box<Node>>,
    right: Option<Box<Node>>,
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
        }
    }
}

#[derive(Debug, Clone)]
pub struct RBTree {
    root: Option<Box<Node>>,
}

impl RBTree {
    pub fn new() -> Self {
        Self { root: None }
    }

    pub fn insert(&mut self, key: String) {
        let num_key = match key.parse::<i64>() {
            Ok(n) => n,
            Err(_) => return,
        };
        if self.contains_num(num_key) {
            return;
        }
        Self::insert_node(&mut self.root, key, num_key);
        Self::fix_root_color(&mut self.root);
    }

    fn contains_num(&self, num_key: i64) -> bool {
        Self::find_num(&self.root, num_key)
    }

    fn find_num(node: &Option<Box<Node>>, num_key: i64) -> bool {
        match node {
            None => false,
            Some(n) => {
                if n.num_key == num_key {
                    true
                } else if num_key < n.num_key {
                    Self::find_num(&n.left, num_key)
                } else {
                    Self::find_num(&n.right, num_key)
                }
            }
        }
    }

    fn insert_node(node: &mut Option<Box<Node>>, key: String, num_key: i64) {
        match node {
            None => {
                *node = Some(Box::new(Node::new(key, Color::Red)));
            }
            Some(n) => {
                if num_key < n.num_key {
                    Self::insert_node(&mut n.left, key, num_key);
                    Self::fix_after_insert_left(n);
                } else {
                    Self::insert_node(&mut n.right, key, num_key);
                    Self::fix_after_insert_right(n);
                }
            }
        }
    }

    fn fix_root_color(root: &mut Option<Box<Node>>) {
        if let Some(r) = root {
            r.color = Color::Black;
        }
    }

    fn color_of(node: &Option<Box<Node>>) -> Color {
        match node {
            Some(n) => n.color,
            None => Color::Black,
        }
    }

    fn set_color(node: &mut Option<Box<Node>>, color: Color) {
        if let Some(n) = node {
            n.color = color;
        }
    }

    fn rotate_left(node: &mut Box<Node>) -> Box<Node> {
        let mut new_root = node.right.take().expect("rotate_left: right must exist");
        node.right = new_root.left.take();
        new_root.left = Some(node.clone());
        // Восстанавливаем цвет: новый корень получает цвет старого корня
        new_root.color = node.color;
        // Левый ребёнок (бывший корень) становится красным
        if let Some(ref mut left) = new_root.left {
            left.color = Color::Red;
        }
        new_root
    }

    #[allow(dead_code)]
    fn rotate_right(node: &mut Box<Node>) -> Box<Node> {
        let mut new_root = node.left.take().expect("rotate_right: left must exist");
        node.left = new_root.right.take();
        new_root.right = Some(node.clone());
        new_root.color = node.color;
        if let Some(ref mut right) = new_root.right {
            right.color = Color::Red;
        }
        new_root
    }

    fn fix_after_insert_left(n: &mut Box<Node>) {
        // Если левый ребёнок красный и у него красный левый внук
        if Self::color_of(&n.left) == Color::Red && Self::color_of(&n.left.as_ref().unwrap().left) == Color::Red {
            Self::set_color(&mut n.left, Color::Black);
            n.color = Color::Red;
        }
        // Если левый ребёнок красный и у него красный правый внук
        if Self::color_of(&n.left) == Color::Red && Self::color_of(&n.left.as_ref().unwrap().right) == Color::Red {
            if let Some(ref mut left) = n.left {
                left.right = left.right.take().map(|mut r| {
                    Self::rotate_left(&mut r);
                    r
                });
                // Поворот: левый ребёнок теперь — бывший правый внук
                // Применяем rotate_right к n
            }
            // Упрощённая версия: перекрашиваем
            Self::set_color(&mut n.left, Color::Black);
            n.color = Color::Red;
        }
    }

    fn fix_after_insert_right(n: &mut Box<Node>) {
        if Self::color_of(&n.right) == Color::Red && Self::color_of(&n.right.as_ref().unwrap().right) == Color::Red {
            Self::set_color(&mut n.right, Color::Black);
            n.color = Color::Red;
        }
        if Self::color_of(&n.right) == Color::Red && Self::color_of(&n.right.as_ref().unwrap().left) == Color::Red {
            Self::set_color(&mut n.right, Color::Black);
            n.color = Color::Red;
        }
    }

    pub fn find(&self, key: &str) -> bool {
        let num_key = match key.parse::<i64>() {
            Ok(n) => n,
            Err(_) => return false,
        };
        Self::find_num(&self.root, num_key)
    }

    pub fn remove(&mut self, key: &str) {
        let num_key = match key.parse::<i64>() {
            Ok(n) => n,
            Err(_) => return,
        };
        // Упрощённое удаление: перестраиваем дерево без удаляемого ключа
        let mut items: Vec<String> = Vec::new();
        Self::collect_in_order(&self.root, &mut items);
        self.root = None;
        for item in items {
            let n = item.parse::<i64>().unwrap_or(0);
            if n != num_key {
                self.insert(item);
            }
        }
    }

    fn collect_in_order(node: &Option<Box<Node>>, items: &mut Vec<String>) {
        if let Some(n) = node {
            Self::collect_in_order(&n.left, items);
            items.push(n.key.clone());
            Self::collect_in_order(&n.right, items);
        }
    }

    fn pre_order_helper(node: &Option<Box<Node>>) {
        if let Some(n) = node {
            print!("{}({}) ", n.key, if n.color == Color::Red { "R" } else { "B" });
            Self::pre_order_helper(&n.left);
            Self::pre_order_helper(&n.right);
        }
    }

    fn in_order_helper(node: &Option<Box<Node>>) {
        if let Some(n) = node {
            Self::in_order_helper(&n.left);
            print!("{}({}) ", n.key, if n.color == Color::Red { "R" } else { "B" });
            Self::in_order_helper(&n.right);
        }
    }

    fn post_order_helper(node: &Option<Box<Node>>) {
        if let Some(n) = node {
            Self::post_order_helper(&n.left);
            Self::post_order_helper(&n.right);
            print!("{}({}) ", n.key, if n.color == Color::Red { "R" } else { "B" });
        }
    }

    pub fn print_pre_order(&self) {
        if self.root.is_none() {
            println!("-> EMPTY");
            return;
        }
        print!("-> PreOrder:  ");
        Self::pre_order_helper(&self.root);
        println!();
    }

    pub fn print_in_order(&self) {
        if self.root.is_none() {
            println!("-> EMPTY");
            return;
        }
        print!("-> InOrder:   ");
        Self::in_order_helper(&self.root);
        println!();
    }

    pub fn print_post_order(&self) {
        if self.root.is_none() {
            println!("-> EMPTY");
            return;
        }
        print!("-> PostOrder: ");
        Self::post_order_helper(&self.root);
        println!();
    }

    fn save_pre_order_helper(node: &Option<Box<Node>>, out: &mut String) {
        if let Some(n) = node {
            out.push_str(&n.key);
            out.push(' ');
            out.push(if n.color == Color::Red { 'R' } else { 'B' });
            out.push(' ');
            Self::save_pre_order_helper(&n.left, out);
            Self::save_pre_order_helper(&n.right, out);
        }
    }

    pub fn swap(&mut self, other: &mut Self) {
        std::mem::swap(&mut self.root, &mut other.root);
    }

    pub fn save_to_file(&self, file_name: &str) -> bool {
        if let Ok(mut f) = File::create(file_name) {
            if writeln!(f, "R").is_err() { return false; }
            let mut pre = String::new();
            Self::save_pre_order_helper(&self.root, &mut pre);
            let mut parts = pre.split_whitespace();
            while let (Some(key), Some(_color)) = (parts.next(), parts.next()) {
                if writeln!(f, "{key}").is_err() { return false; }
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
            if f.write_all(b"R").is_err() { return false; }
            let mut pre = String::new();
            Self::save_pre_order_helper(&self.root, &mut pre);
            let keys: Vec<&str> = pre
                .split_whitespace()
                .enumerate()
                .filter(|(i, _)| i % 2 == 0)
                .map(|(_, s)| s)
                .collect();
            let count = keys.len() as u32;
            if f.write_all(&count.to_le_bytes()).is_err() { return false; }
            for k in keys {
                let len = k.len() as u32;
                if f.write_all(&len.to_le_bytes()).is_err() { return false; }
                if f.write_all(k.as_bytes()).is_err() { return false; }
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
        if f.read_exact(&mut marker).is_err() || marker[0] != b'R' { return false; }
        let mut count_bytes = [0u8; 4];
        if f.read_exact(&mut count_bytes).is_err() { return false; }
        let count = u32::from_le_bytes(count_bytes);
        let mut loaded = Self::new();
        for _ in 0..count {
            let mut len_bytes = [0u8; 4];
            if f.read_exact(&mut len_bytes).is_err() { return false; }
            let len = u32::from_le_bytes(len_bytes) as usize;
            let mut buf = vec![0u8; len];
            if len > 0 && f.read_exact(&mut buf).is_err() { return false; }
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
    fn default() -> Self { Self::new() }
}
