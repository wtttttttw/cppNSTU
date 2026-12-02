use data_structures::{
    Chaintable, Cuckootable, DoubleList, ForwardList, MyArray, MyQueue, MyStack, RBTree,
};
use std::fs;

fn remove_file(name: &str) {
    let _ = fs::remove_file(name);
}

// ============================================================================
// MyArray
// ============================================================================
mod array_tests {
    use super::*;

    #[test]
    fn create_push_get() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("a".into());
        a.push_back("b".into());
        assert_eq!(a.length(), 2);
        assert_eq!(a.get(0), "a");
        assert_eq!(a.get(1), "b");
    }

    #[test]
    fn insert_remove_at() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("a".into());
        a.push_back("c".into());
        a.insert_at(1, "b".into());
        assert_eq!(a.get(1), "b");
        a.remove_at(1);
        assert_eq!(a.get(1), "c");
    }

    #[test]
    fn out_of_bounds() {
        let mut a = MyArray::new();
        a.create();
        assert_eq!(a.get(0), "ERROR: Index out of bounds");
        assert_eq!(a.get(-1), "ERROR: Index out of bounds");
    }

    #[test]
    fn grow_and_set() {
        let mut a = MyArray::new();
        a.create();
        for i in 0..100 {
            a.push_back(format!("v{i}"));
        }
        assert_eq!(a.length(), 100);
        a.set(50, "changed".into());
        assert_eq!(a.get(50), "changed");
        assert_eq!(a.get(99), "v99");
    }

    #[test]
    fn text_serialization() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("one".into());
        a.push_back("two words".into());
        a.push_back("three".into());
        let file = "test_array.txt";
        assert!(a.save_to_file(file));
        let mut loaded = MyArray::new();
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.length(), 3);
        assert_eq!(loaded.get(0), "one");
        assert_eq!(loaded.get(1), "two words");
        assert_eq!(loaded.get(2), "three");
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("alpha".into());
        a.push_back("beta gamma".into());
        let file = "test_array.bin";
        assert!(a.save_binary(file));
        let mut loaded = MyArray::new();
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.length(), 2);
        assert_eq!(loaded.get(0), "alpha");
        assert_eq!(loaded.get(1), "beta gamma");
        remove_file(file);
    }

    #[test]
    fn load_wrong_type() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("x".into());
        let file = "test_array_wrong.txt";
        assert!(a.save_to_file(file));
        let mut list = ForwardList::new();
        assert!(!list.load_from_file(file));
        remove_file(file);
    }

    #[test]
    fn swap() {
        let mut a = MyArray::new();
        let mut b = MyArray::new();
        a.create();
        b.create();
        a.push_back("x".into());
        b.push_back("y".into());
        a.swap(&mut b);
        assert_eq!(a.get(0), "y");
        assert_eq!(b.get(0), "x");
    }

    #[test]
    fn load_missing_file() {
        let mut a = MyArray::new();
        a.create();
        assert!(!a.load_from_file("nonexistent_array.txt"));
        assert!(!a.load_binary("nonexistent_array.bin"));
    }

    #[test]
    fn insert_at_boundary() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("a".into());
        a.insert_at(0, "first".into());
        assert_eq!(a.get(0), "first");
        assert_eq!(a.get(1), "a");
        a.insert_at(2, "last".into());
        assert_eq!(a.get(2), "last");
    }

    #[test]
    fn remove_at_invalid_index() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("a".into());
        a.remove_at(5);
        assert_eq!(a.length(), 1);
    }
}

// ============================================================================
// ForwardList
// ============================================================================
mod forward_list_tests {
    use super::*;

    #[test]
    fn push_and_find() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_front("z".into());
        assert_eq!(list.get_first(), "z");
        assert_eq!(list.get_last(), "b");
        assert!(list.find("a"));
        assert!(!list.find("missing"));
    }

    #[test]
    fn remove_and_pop() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove("b");
        assert!(!list.find("b"));
        list.pop_front();
        assert_eq!(list.get_first(), "c");
        list.pop_back();
        assert_eq!(list.get_first(), "EMPTY");
    }

    #[test]
    fn insert_before_after() {
        let mut list = ForwardList::new();
        list.push_back("b".into());
        list.insert_before("b", "a".into());
        list.insert_after("b", "c".into());
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
    }

    #[test]
    fn text_serialization() {
        let mut list = ForwardList::new();
        list.push_back("one".into());
        list.push_back("two".into());
        list.push_back("three".into());
        let file = "test_forward.txt";
        assert!(list.save_to_file(file));
        let mut loaded = ForwardList::new();
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.get_first(), "one");
        assert_eq!(loaded.get_last(), "three");
        assert!(loaded.find("two"));
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut list = ForwardList::new();
        list.push_back("x".into());
        list.push_back("y z".into());
        let file = "test_forward.bin";
        assert!(list.save_binary(file));
        let mut loaded = ForwardList::new();
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.get_first(), "x");
        assert_eq!(loaded.get_last(), "y z");
        remove_file(file);
    }

    #[test]
    fn swap() {
        let mut a = ForwardList::new();
        let mut b = ForwardList::new();
        a.push_back("x".into());
        b.push_back("y".into());
        a.swap(&mut b);
        assert_eq!(a.get_first(), "y");
        assert_eq!(b.get_first(), "x");
    }

    #[test]
    fn load_missing_file() {
        let mut list = ForwardList::new();
        assert!(!list.load_from_file("nonexistent_fwd.txt"));
        assert!(!list.load_binary("nonexistent_fwd.bin"));
    }

    #[test]
    fn empty_list_operations() {
        let mut list = ForwardList::new();
        assert_eq!(list.get_first(), "EMPTY");
        assert_eq!(list.get_last(), "EMPTY");
        assert_eq!(list.pop_front(), "EMPTY");
        assert_eq!(list.pop_back(), "EMPTY");
        assert!(!list.find("anything"));
    }

    #[test]
    fn insert_before_head() {
        let mut list = ForwardList::new();
        list.push_back("b".into());
        list.insert_before("b", "a".into());
        assert_eq!(list.get_first(), "a");
    }

    #[test]
    fn remove_head_element() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove("a");
        assert_eq!(list.get_first(), "b");
        assert_eq!(list.get_last(), "c");
        assert!(!list.find("a"));
    }


    #[test]
    fn remove_nonexistent_element() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove("missing");
        // Список не должен измениться
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_single_element() {
        let mut list = ForwardList::new();
        list.push_back("only".into());
        list.remove("only");
        assert_eq!(list.get_first(), "EMPTY");
        assert_eq!(list.get_last(), "EMPTY");
    }

    #[test]
    fn insert_before_nonexistent() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.insert_before("missing", "x".into());
        // Список не должен измениться
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "a");
    }

    #[test]
    fn insert_after_nonexistent() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.insert_after("missing", "x".into());
        // Список не должен измениться
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "a");
    }

    #[test]
    fn pop_back_single_element() {
        let mut list = ForwardList::new();
        list.push_back("only".into());
        assert_eq!(list.pop_back(), "only");
        assert_eq!(list.get_first(), "EMPTY");
    }

    #[test]
    fn pop_back_multiple_elements() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        assert_eq!(list.pop_back(), "c");
        assert_eq!(list.pop_back(), "b");
        assert_eq!(list.pop_back(), "a");
        assert_eq!(list.pop_back(), "EMPTY");
    }

    #[test]
    fn get_first_empty() {
        let list = ForwardList::new();
        assert_eq!(list.get_first(), "EMPTY");
    }

    #[test]
    fn get_last_empty() {
        let list = ForwardList::new();
        assert_eq!(list.get_last(), "EMPTY");
    }

    #[test]
    fn find_empty_list() {
        let list = ForwardList::new();
        assert!(!list.find("anything"));
    }

    #[test]
    fn find_in_middle() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        assert!(list.find("b"));
    }

    #[test]
    fn binary_serialization_multiple_elements() {
        let mut list = ForwardList::new();
        list.push_back("first".into());
        list.push_back("middle".into());
        list.push_back("last".into());
        let file = "test_forward_multi.bin";
        assert!(list.save_binary(file));

        let mut loaded = ForwardList::new();
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.get_first(), "first");
        assert_eq!(loaded.get_last(), "last");
        assert!(loaded.find("middle"));
        remove_file(file);
    }

    #[test]
    fn text_serialization_empty() {
        let list = ForwardList::new();
        let file = "test_forward_empty.txt";
        assert!(list.save_to_file(file));

        let mut loaded = ForwardList::new();
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.get_first(), "EMPTY");
        remove_file(file);
    }

    #[test]
    fn load_wrong_type_forward() {
        let mut arr = data_structures::MyArray::new();
        arr.create();
        arr.push_back("x".into());
        let file = "test_wrong_fwd.txt";
        assert!(arr.save_to_file(file));
        let mut list = ForwardList::new();
        assert!(!list.load_from_file(file));
        remove_file(file);
    }

    #[test]
    fn many_pushes_and_pops() {
        let mut list = ForwardList::new();
        for i in 0..50 {
            list.push_back(format!("v{i}"));
        }
        assert_eq!(list.get_first(), "v0");
        assert_eq!(list.get_last(), "v49");
        for _ in 0..50 {
            list.pop_front();
        }
        assert_eq!(list.get_first(), "EMPTY");
    }
    
        #[test]
    fn print_empty_and_nonempty() {
        // Печать пустого списка
        let list = ForwardList::new();
        list.print();

        // Печать непустого списка
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.print();
    }

    #[test]
    fn insert_before_second_element() {
        // Покрывает found = true в цикле insert_before
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("c".into());
        list.insert_before("c", "b".into());
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        // Проверка порядка: a -> b -> c
        list.pop_front();
        assert_eq!(list.pop_front(), "b");
    }

    #[test]
    fn insert_after_middle_element() {
        // Покрывает cur = &mut node.next и успешную вставку
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("c".into());
        list.insert_after("a", "b".into());
        list.pop_front();
        assert_eq!(list.pop_front(), "b");
        assert_eq!(list.pop_front(), "c");
    }

    #[test]
    fn default_constructor() {
        // Покрывает Default::default()
        let list: ForwardList = Default::default();
        assert_eq!(list.get_first(), "EMPTY");
    }
    
        #[test]
    fn remove_after_middle() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove_after("a");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        assert!(!list.find("b"));
    }

    #[test]
    fn remove_after_head() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_after("a");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "a");
    }

    #[test]
    fn remove_after_last() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_after("b");
        // Ничего не должно удалиться (нет next)
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_after_nonexistent() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_after("missing");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_before_middle() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove_before("c");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        assert!(!list.find("b"));
    }

    #[test]
    fn remove_before_head() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_before("a");
        // Ничего не должно удалиться (нет элемента перед head)
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_before_last() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove_before("c");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        assert!(!list.find("b"));
    }

    #[test]
    fn remove_before_nonexistent() {
        let mut list = ForwardList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_before("missing");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_before_single_element() {
        let mut list = ForwardList::new();
        list.push_back("only".into());
        list.remove_before("only");
        assert_eq!(list.get_first(), "only");
    }

}

// ============================================================================
// DoubleList
// ============================================================================
mod double_list_tests {
    use super::*;

    #[test]
    fn push_front_back() {
        let mut list = DoubleList::new();
        list.push_back("b".into());
        list.push_front("a".into());
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn insert_and_remove() {
        let mut list = DoubleList::new();
        list.push_back("b".into());
        list.insert_before("b", "a".into());
        list.insert_after("b", "c".into());
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        list.remove("b");
        assert!(!list.find("b"));
    }

    #[test]
    fn pop_front_back() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        assert_eq!(list.pop_front(), "a");
        assert_eq!(list.pop_back(), "c");
        assert_eq!(list.get_first(), "b");
    }

    #[test]
    fn text_serialization() {
        let mut list = DoubleList::new();
        list.push_back("first".into());
        list.push_back("second".into());
        let file = "test_double.txt";
        assert!(list.save_to_file(file));
        let mut loaded = DoubleList::new();
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.get_first(), "first");
        assert_eq!(loaded.get_last(), "second");
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut list = DoubleList::new();
        list.push_back("p".into());
        list.push_back("q r".into());
        let file = "test_double.bin";
        assert!(list.save_binary(file));
        let mut loaded = DoubleList::new();
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.get_first(), "p");
        assert_eq!(loaded.get_last(), "q r");
        remove_file(file);
    }

    #[test]
    fn swap() {
        let mut a = DoubleList::new();
        let mut b = DoubleList::new();
        a.push_back("x".into());
        b.push_back("y".into());
        a.swap(&mut b);
        assert_eq!(a.get_first(), "y");
        assert_eq!(b.get_first(), "x");
    }

    #[test]
    fn load_missing_file() {
        let mut list = DoubleList::new();
        assert!(!list.load_from_file("nonexistent_dbl.txt"));
        assert!(!list.load_binary("nonexistent_dbl.bin"));
    }

    #[test]
    fn empty_list_operations() {
        let mut list = DoubleList::new();
        assert_eq!(list.get_first(), "EMPTY");
        assert_eq!(list.get_last(), "EMPTY");
        assert_eq!(list.pop_front(), "EMPTY");
        assert_eq!(list.pop_back(), "EMPTY");
    }
    
        #[test]
    fn remove_after_middle() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove_after("a");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        assert!(!list.find("b"));
    }

    #[test]
    fn remove_after_head() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_after("a");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "a");
    }

    #[test]
    fn remove_after_last() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_after("b");
        // Ничего не должно удалиться
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_after_nonexistent() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_after("missing");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_before_middle() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove_before("c");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        assert!(!list.find("b"));
    }

    #[test]
    fn remove_before_head() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_before("a");
        // Ничего не должно удалиться
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_before_last() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.push_back("c".into());
        list.remove_before("c");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "c");
        assert!(!list.find("b"));
    }

    #[test]
    fn remove_before_nonexistent() {
        let mut list = DoubleList::new();
        list.push_back("a".into());
        list.push_back("b".into());
        list.remove_before("missing");
        assert_eq!(list.get_first(), "a");
        assert_eq!(list.get_last(), "b");
    }

    #[test]
    fn remove_before_single_element() {
        let mut list = DoubleList::new();
        list.push_back("only".into());
        list.remove_before("only");
        assert_eq!(list.get_first(), "only");
    }
}

// ============================================================================
// MyStack
// ============================================================================
mod stack_tests {
    use super::*;

    #[test]
    fn push_pop_peek() {
        let mut s = MyStack::new();
        s.create();
        s.push("hello".into());
        s.push("world".into());
        assert_eq!(s.peek(), "world");
        assert_eq!(s.pop(), "world");
        assert_eq!(s.pop(), "hello");
        assert!(s.empty());
    }

    #[test]
    fn empty_pop_returns_empty_string() {
        let mut s = MyStack::new();
        s.create();
        assert_eq!(s.pop(), "");
        assert_eq!(s.peek(), "");
    }

    #[test]
    fn text_serialization() {
        let mut s = MyStack::new();
        s.create();
        s.push("a".into());
        s.push("b c".into());
        let file = "test_stack.txt";
        assert!(s.save_to_file(file));
        let mut loaded = MyStack::new();
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.get_size(), 2);
        assert_eq!(loaded.pop(), "b c");
        assert_eq!(loaded.pop(), "a");
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut s = MyStack::new();
        s.create();
        s.push("x".into());
        s.push("y z".into());
        let file = "test_stack.bin";
        assert!(s.save_binary(file));
        let mut loaded = MyStack::new();
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.pop(), "y z");
        assert_eq!(loaded.pop(), "x");
        remove_file(file);
    }

    #[test]
    fn swap() {
        let mut a = MyStack::new();
        let mut b = MyStack::new();
        a.create();
        b.create();
        a.push("x".into());
        b.push("y".into());
        a.swap(&mut b);
        assert_eq!(a.pop(), "y");
        assert_eq!(b.pop(), "x");
    }

    #[test]
    fn load_missing_file() {
        let mut s = MyStack::new();
        s.create();
        assert!(!s.load_from_file("nonexistent_stack.txt"));
        assert!(!s.load_binary("nonexistent_stack.bin"));
    }

    #[test]
    fn grow_and_multiple_operations() {
        let mut s = MyStack::new();
        s.create();
        for i in 0..50 {
            s.push(format!("v{i}"));
        }
        assert_eq!(s.get_size(), 50);
        assert_eq!(s.pop(), "v49");
        assert_eq!(s.get_size(), 49);
    }

    #[test]
    fn lifo_order() {
        let mut s = MyStack::new();
        s.create();
        for i in 0..5 {
            s.push(format!("{i}"));
        }
        for i in (0..5).rev() {
            assert_eq!(s.pop(), format!("{i}"));
        }
    }
}

// ============================================================================
// MyQueue
// ============================================================================
mod queue_tests {
    use super::*;

    #[test]
    fn push_pop_peek() {
        let mut q = MyQueue::new();
        q.create();
        q.push("1".into());
        q.push("2".into());
        assert_eq!(q.peek(), "1");
        assert_eq!(q.pop(), "1");
        assert_eq!(q.pop(), "2");
        assert_eq!(q.pop(), "EMPTY");
    }

    #[test]
    fn grow_and_preserve_order() {
        let mut q = MyQueue::new();
        q.create();
        for i in 0..50 {
            q.push(i.to_string());
        }
        for i in 0..50 {
            assert_eq!(q.pop(), i.to_string());
        }
    }

    #[test]
    fn text_serialization() {
        let mut q = MyQueue::new();
        q.create();
        q.push("first".into());
        q.push("second word".into());
        let file = "test_queue.txt";
        assert!(q.save_to_file(file));
        let mut loaded = MyQueue::new();
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.pop(), "first");
        assert_eq!(loaded.pop(), "second word");
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut q = MyQueue::new();
        q.create();
        q.push("a".into());
        q.push("b c".into());
        let file = "test_queue.bin";
        assert!(q.save_binary(file));
        let mut loaded = MyQueue::new();
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.pop(), "a");
        assert_eq!(loaded.pop(), "b c");
        remove_file(file);
    }

    #[test]
    fn swap() {
        let mut a = MyQueue::new();
        let mut b = MyQueue::new();
        a.create();
        b.create();
        a.push("x".into());
        b.push("y".into());
        a.swap(&mut b);
        assert_eq!(a.pop(), "y");
        assert_eq!(b.pop(), "x");
    }

    #[test]
    fn load_missing_file() {
        let mut q = MyQueue::new();
        q.create();
        assert!(!q.load_from_file("nonexistent_queue.txt"));
        assert!(!q.load_binary("nonexistent_queue.bin"));
    }

    #[test]
    fn fifo_order() {
        let mut q = MyQueue::new();
        q.create();
        for i in 0..10 {
            q.push(format!("{i}"));
        }
        for i in 0..10 {
            assert_eq!(q.pop(), format!("{i}"));
        }
    }
}

// ============================================================================
// RBTree
// ============================================================================
mod rbtree_tests {
    use super::*;

    #[test]
    fn insert_and_find() {
        let mut tree = RBTree::new();
        tree.insert("10".into());
        tree.insert("20".into());
        tree.insert("5".into());
        assert!(tree.find("10"));
        assert!(tree.find("20"));
        assert!(tree.find("5"));
        assert!(!tree.find("99"));
    }

    #[test]
    fn duplicate_insert_ignored() {
        let mut tree = RBTree::new();
        tree.insert("10".into());
        tree.insert("10".into());
        assert!(tree.find("10"));
    }

    #[test]
    fn remove_leaf_and_root() {
        let mut tree = RBTree::new();
        tree.insert("10".into());
        tree.insert("5".into());
        tree.insert("15".into());
        tree.remove("5");
        assert!(!tree.find("5"));
        assert!(tree.find("10"));
        tree.remove("10");
        assert!(!tree.find("10"));
        assert!(tree.find("15"));
    }

    #[test]
    fn invalid_key_ignored() {
        let mut tree = RBTree::new();
        tree.insert("abc".into());
        assert!(!tree.find("abc"));
    }

    #[test]
    fn text_serialization() {
        let mut tree = RBTree::new();
        tree.insert("10".into());
        tree.insert("5".into());
        tree.insert("15".into());
        tree.insert("3".into());
        let file = "test_rbtree.txt";
        assert!(tree.save_to_file(file));
        let mut loaded = RBTree::new();
        assert!(loaded.load_from_file(file));
        assert!(loaded.find("10"));
        assert!(loaded.find("5"));
        assert!(loaded.find("15"));
        assert!(loaded.find("3"));
        assert!(!loaded.find("99"));
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut tree = RBTree::new();
        tree.insert("100".into());
        tree.insert("50".into());
        tree.insert("150".into());
        let file = "test_rbtree.bin";
        assert!(tree.save_binary(file));
        let mut loaded = RBTree::new();
        assert!(loaded.load_binary(file));
        assert!(loaded.find("100"));
        assert!(loaded.find("50"));
        assert!(loaded.find("150"));
        remove_file(file);
    }

    #[test]
    fn complex_remove() {
        let mut tree = RBTree::new();
        for i in 1..=15 {
            tree.insert(i.to_string());
        }
        tree.remove("8");
        tree.remove("4");
        tree.remove("12");
        assert!(!tree.find("8"));
        assert!(!tree.find("4"));
        assert!(!tree.find("12"));
        assert!(tree.find("1"));
        assert!(tree.find("15"));
        assert!(tree.find("7"));
    }

    #[test]
    fn print_orders() {
        let mut tree = RBTree::new();
        tree.insert("10".into());
        tree.insert("5".into());
        tree.print_pre_order();
        tree.print_in_order();
        tree.print_post_order();
    }

    #[test]
    fn load_missing_file() {
        let mut tree = RBTree::new();
        assert!(!tree.load_from_file("nonexistent_rb.txt"));
        assert!(!tree.load_binary("nonexistent_rb.bin"));
    }

    #[test]
    fn swap() {
        let mut a = RBTree::new();
        let mut b = RBTree::new();
        a.insert("10".into());
        b.insert("20".into());
        a.swap(&mut b);
        assert!(a.find("20"));
        assert!(b.find("10"));
        assert!(!a.find("10"));
    }

    #[test]
    fn remove_nonexistent_key() {
        let mut tree = RBTree::new();
        tree.insert("10".into());
        tree.remove("99");
        assert!(tree.find("10"));
    }
}

// ============================================================================
// Chaintable
// ============================================================================
mod chaintable_tests {
    use super::*;

    #[test]
    fn insert_get_remove() {
        let mut t = Chaintable::new(5);
        t.insert("key1".into(), "val1".into());
        t.insert("key2".into(), "val2".into());
        assert_eq!(t.get("key1"), "val1");
        assert_eq!(t.get("key2"), "val2");
        t.remove("key1");
        assert_eq!(t.get("key1"), "NOT_FOUND");
    }

    #[test]
    fn get_size_counts_entries() {
        let mut t = Chaintable::new(4);
        t.insert("a".into(), "1".into());
        t.insert("b".into(), "2".into());
        t.insert("c".into(), "3".into());
        assert!(t.get_size() >= 3);
    }

    #[test]
    fn update_existing_key() {
        let mut t = Chaintable::new(5);
        t.insert("k".into(), "v1".into());
        t.insert("k".into(), "v2".into());
        assert_eq!(t.get("k"), "v2");
    }

    #[test]
    fn text_serialization() {
        let mut t = Chaintable::new(5);
        t.insert("alpha".into(), "1".into());
        t.insert("beta".into(), "2".into());
        let file = "test_chain.txt";
        assert!(t.save_to_file(file));
        let mut loaded = Chaintable::new(5);
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.get("alpha"), "1");
        assert_eq!(loaded.get("beta"), "2");
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut t = Chaintable::new(5);
        t.insert("x".into(), "10".into());
        t.insert("y".into(), "20".into());
        let file = "test_chain.bin";
        assert!(t.save_binary(file));
        let mut loaded = Chaintable::new(5);
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.get("x"), "10");
        assert_eq!(loaded.get("y"), "20");
        remove_file(file);
    }

    #[test]
    fn print_and_swap() {
        let mut a = Chaintable::new(5);
        let mut b = Chaintable::new(5);
        a.insert("a".into(), "1".into());
        b.insert("b".into(), "2".into());
        a.print();
        a.swap(&mut b);
        assert_eq!(a.get("b"), "2");
        assert_eq!(b.get("a"), "1");
    }

    #[test]
    fn load_missing_file() {
        let mut t = Chaintable::new(5);
        assert!(!t.load_from_file("nonexistent_chain.txt"));
        assert!(!t.load_binary("nonexistent_chain.bin"));
    }

    #[test]
    fn get_nonexistent_key() {
        let t = Chaintable::new(5);
        assert_eq!(t.get("missing"), "NOT_FOUND");
    }

    #[test]
    fn remove_nonexistent_key() {
        let mut t = Chaintable::new(5);
        t.insert("a".into(), "1".into());
        t.remove("missing");
        assert_eq!(t.get("a"), "1");
    }
}

// ============================================================================
// Cuckootable
// ============================================================================
mod cuckootable_tests {
    use super::*;

    #[test]
    fn insert_get_remove() {
        let mut t = Cuckootable::new(11);
        t.insert("k1".into(), "v1".into());
        t.insert("k2".into(), "v2".into());
        assert_eq!(t.get("k1"), "v1");
        assert_eq!(t.get("k2"), "v2");
        t.remove("k1");
        assert_eq!(t.get("k1"), "NOT_FOUND");
    }

    #[test]
    fn update_existing_key() {
        let mut t = Cuckootable::new(11);
        t.insert("k".into(), "v1".into());
        t.insert("k".into(), "v2".into());
        assert_eq!(t.get("k"), "v2");
    }

    #[test]
    fn text_serialization() {
        let mut t = Cuckootable::new(11);
        t.insert("alpha".into(), "1".into());
        t.insert("beta".into(), "2".into());
        let file = "test_cuckoo.txt";
        assert!(t.save_to_file(file));
        let mut loaded = Cuckootable::new(11);
        assert!(loaded.load_from_file(file));
        assert_eq!(loaded.get("alpha"), "1");
        assert_eq!(loaded.get("beta"), "2");
        remove_file(file);
    }

    #[test]
    fn binary_serialization() {
        let mut t = Cuckootable::new(11);
        t.insert("x".into(), "10".into());
        t.insert("y".into(), "20".into());
        let file = "test_cuckoo.bin";
        assert!(t.save_binary(file));
        let mut loaded = Cuckootable::new(11);
        assert!(loaded.load_binary(file));
        assert_eq!(loaded.get("x"), "10");
        assert_eq!(loaded.get("y"), "20");
        remove_file(file);
    }

    #[test]
    fn rehash_on_overflow() {
        let mut t = Cuckootable::new(8);
        for i in 0..100 {
            t.insert(format!("key{i}"), format!("val{i}"));
        }
        for i in 0..100 {
            assert_eq!(t.get(&format!("key{i}")), format!("val{i}"));
        }
    }

    #[test]
    fn print_and_swap() {
        let mut a = Cuckootable::new(8);
        let mut b = Cuckootable::new(8);
        a.insert("k1".into(), "v1".into());
        b.insert("k2".into(), "v2".into());
        a.print();
        a.swap(&mut b);
        assert_eq!(a.get("k2"), "v2");
        assert_eq!(b.get("k1"), "v1");
    }

    #[test]
    fn load_missing_file() {
        let mut t = Cuckootable::new(8);
        assert!(!t.load_from_file("nonexistent_cuckoo.txt"));
        assert!(!t.load_binary("nonexistent_cuckoo.bin"));
    }

    #[test]
    fn get_nonexistent_key() {
        let t = Cuckootable::new(8);
        assert_eq!(t.get("missing"), "NOT_FOUND");
    }

    #[test]
    fn remove_nonexistent_key() {
        let mut t = Cuckootable::new(8);
        t.insert("a".into(), "1".into());
        t.remove("missing");
        assert_eq!(t.get("a"), "1");
    }

    #[test]
    fn many_inserts_and_lookups() {
        let mut t = Cuckootable::new(16);
        for i in 0..200 {
            t.insert(format!("key{i}"), format!("value{i}"));
        }
        for i in 0..200 {
            assert_eq!(t.get(&format!("key{i}")), format!("value{i}"));
        }
        for i in (0..200).step_by(2) {
            t.remove(&format!("key{i}"));
        }
        for i in 0..200 {
            if i % 2 == 0 {
                assert_eq!(t.get(&format!("key{i}")), "NOT_FOUND");
            } else {
                assert_eq!(t.get(&format!("key{i}")), format!("value{i}"));
            }
        }
    }
}

// ============================================================================
// Кросс-структурные тесты
// ============================================================================
mod cross_tests {
    use super::*;

    #[test]
    fn load_array_file_as_stack() {
        let mut a = MyArray::new();
        a.create();
        a.push_back("x".into());
        let file = "test_cross.txt";
        assert!(a.save_to_file(file));
        let mut s = MyStack::new();
        s.create();
        assert!(!s.load_from_file(file));
        remove_file(file);
    }

    #[test]
    fn load_stack_file_as_queue() {
        let mut s = MyStack::new();
        s.create();
        s.push("x".into());
        let file = "test_cross2.txt";
        assert!(s.save_to_file(file));
        let mut q = MyQueue::new();
        q.create();
        assert!(!q.load_from_file(file));
        remove_file(file);
    }

    #[test]
    fn load_chain_file_as_cuckoo() {
        let mut c = Chaintable::new(5);
        c.insert("k".into(), "v".into());
        let file = "test_cross3.txt";
        assert!(c.save_to_file(file));
        let mut cu = Cuckootable::new(5);
        assert!(!cu.load_from_file(file));
        remove_file(file);
    }
}
