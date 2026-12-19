// Rust std on the translation: threads, channels, panics caught by
// unwinding, HashMap, formatting, Box<dyn Fn>.
use std::collections::HashMap;
use std::sync::{mpsc, Arc, Mutex};
use std::thread;
use std::time::Instant;

fn fib(n: u64) -> u64 {
    if n < 2 { n } else { fib(n - 1) + fib(n - 2) }
}

fn main() {
    let t = Instant::now();
    let scale: u64 = std::env::args().nth(1).and_then(|s| s.parse().ok()).unwrap_or(1);
    let mut m: HashMap<String, u64> = HashMap::new();
    for i in 0..200_000 * scale {
        *m.entry(format!("k{}", i % 5000)).or_insert(0) += i;
    }
    let mut keys: Vec<_> = m.iter().map(|(k, v)| (v.wrapping_mul(31), k.clone())).collect();
    keys.sort();
    let caught = (0..100)
        .filter(|&i| std::panic::catch_unwind(|| if i % 3 == 0 { panic!("boom {}", i) } else { i }).is_err())
        .count();
    let counter = Arc::new(Mutex::new(0u64));
    let (tx, rx) = mpsc::channel();
    let hs: Vec<_> = (0..4)
        .map(|k| {
            let c = Arc::clone(&counter);
            let tx = tx.clone();
            thread::spawn(move || {
                for _ in 0..10000 {
                    *c.lock().unwrap() += 1;
                }
                tx.send(fib(20 + k)).unwrap();
            })
        })
        .collect();
    for h in hs {
        h.join().unwrap();
    }
    drop(tx);
    let fibs: u64 = rx.iter().sum();
    let ops: Vec<Box<dyn Fn(u64) -> u64>> = vec![Box::new(|x| x + 1), Box::new(|x| x * 3), Box::new(|x| x ^ 0x55)];
    let mut v = 1u64;
    for i in 0..3_000_000 * scale {
        v = ops[(i % 3) as usize](v);
    }
    println!("{} {:?} caught {} counter {} fibs {} v {}", m.len(), keys.first(), caught, *counter.lock().unwrap(), fibs, v);
    eprintln!("rust {:.3}s", t.elapsed().as_secs_f64());
}
