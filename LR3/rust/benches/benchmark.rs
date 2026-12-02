use criterion::{black_box, criterion_group, criterion_main, Criterion};
use data_structures::*;

fn bench_array_read(c: &mut Criterion) {
    let mut arr = MyArray::new();
    arr.create();
    for i in 0..1000 {
        arr.push_back(format!("value{i}"));
    }
    c.bench_function("array_read_1000", |b| {
        b.iter(|| black_box(arr.get(500)))
    });
}

fn bench_forward_find(c: &mut Criterion) {
    let mut list = ForwardList::new();
    for i in 0..1000 {
        list.push_back(format!("v{i}"));
    }
    c.bench_function("forward_find_1000", |b| {
        b.iter(|| black_box(list.find("v500")))
    });
}

fn bench_stack_push_pop(c: &mut Criterion) {
    c.bench_function("stack_push_pop", |b| {
        b.iter(|| {
            let mut s = MyStack::new();
            s.create();
            for i in 0..1000 {
                s.push(format!("v{i}"));
            }
            for _ in 0..1000 {
                black_box(s.pop());
            }
        })
    });
}

fn bench_queue_push_pop(c: &mut Criterion) {
    c.bench_function("queue_push_pop", |b| {
        b.iter(|| {
            let mut q = MyQueue::new();
            q.create();
            for i in 0..1000 {
                q.push(format!("v{i}"));
            }
            for _ in 0..1000 {
                black_box(q.pop());
            }
        })
    });
}

fn bench_rbtree_find(c: &mut Criterion) {
    let mut tree = RBTree::new();
    for i in 0..1000 {
        tree.insert(i.to_string());
    }
    c.bench_function("rbtree_find_1000", |b| {
        let mut key = 0;
        b.iter(|| {
            black_box(tree.find(&key.to_string()));
            key = (key + 1) % 1000;
        })
    });
}

fn bench_chain_find(c: &mut Criterion) {
    let mut t = Chaintable::new(250);
    for i in 0..1000 {
        t.insert(format!("key{i}"), "value".into());
    }
    c.bench_function("chain_find_1000", |b| {
        let mut idx = 0;
        b.iter(|| {
            black_box(t.get(&format!("key{idx}")));
            idx = (idx + 1) % 1000;
        })
    });
}

fn bench_cuckoo_find(c: &mut Criterion) {
    let mut t = Cuckootable::new(2000);
    for i in 0..1000 {
        t.insert(format!("key{i}"), "value".into());
    }
    c.bench_function("cuckoo_find_1000", |b| {
        let mut idx = 0;
        b.iter(|| {
            black_box(t.get(&format!("key{idx}")));
            idx = (idx + 1) % 1000;
        })
    });
}

criterion_group!(
    benches,
    bench_array_read,
    bench_forward_find,
    bench_stack_push_pop,
    bench_queue_push_pop,
    bench_rbtree_find,
    bench_chain_find,
    bench_cuckoo_find,
);
criterion_main!(benches);