// SPDX-License-Identifier: GPL-3.0-only
// Standalone reference driver. The actual clock lives in upstream fixed_sim.rs.
mod fixed_sim;
mod mech;

use fixed_sim::FixedSim;

fn mixed(ticks: u64) {
    let mut clock = FixedSim::default();
    let mut calls = 0u64;
    let mut checksum = 0u64;
    for i in 0..ticks {
        let dt = if i % 8192 == 42 {
            0.4
        } else {
            ((i * 197 + 503) % 40001) as f64 / 1_000_000.0
        };
        let rate = match i % 5 {
            0 => 0.0,
            1 => 0.5,
            2 => 1.5,
            _ => 1.0,
        };
        let n = clock.advance_scaled(dt, rate);
        let frame = clock.frame();
        checksum += frame * (u64::from(n) + 1);
        if FixedSim::due(frame, (i % 7) as u8) {
            calls += 1;
        }
    }
    println!(
        "mixed {ticks} {} {calls} {checksum} {}",
        clock.frame(),
        clock.time().to_bits()
    );
}

fn trace() {
    for fps in [30u64, 60, 90, 120, 144, 240] {
        let mut clock = FixedSim::default();
        for _ in 0..fps {
            clock.advance(1.0 / fps as f64);
        }
        println!("fps {fps} {} {}", clock.frame(), clock.time().to_bits());
    }
    let mut clock = FixedSim::default();
    for (dt, rate) in [
        (0.008, 1.0),
        (0.009, 1.0),
        (0.016, 1.0),
        (0.017, 1.0),
        (-1.0, 1.0),
        (0.5, 0.0),
        (0.5, -1.0),
        (0.5, 1.0),
        (1.0 / 60.0, 1.0),
        (0.04, 2.0),
        (0.01, 0.5),
        (0.01, 0.5),
        (0.008, 1.0),
    ] {
        let n = clock.advance_scaled(dt, rate);
        println!("step {n} {} {}", clock.frame(), clock.time().to_bits());
    }
    clock.set_frame(45);
    println!("reset {} {}", clock.frame(), clock.time().to_bits());
    let n = clock.advance(0.010);
    println!("after-reset {n} {}", clock.frame());
    for hz in [0u8, 1, 2, 3, 4, 5, 6, 255] {
        let calls = (0..60).filter(|frame| FixedSim::due(*frame, hz)).count();
        println!("period {hz} {} {calls}", FixedSim::period_frames(hz));
    }
    mixed(4096);
}

fn main() {
    let args: Vec<_> = std::env::args().skip(1).collect();
    if args.is_empty() {
        trace();
    } else if args.len() == 1 && args[0] == "bench" {
        mixed(10_000_000);
    } else {
        std::process::exit(2);
    }
}
