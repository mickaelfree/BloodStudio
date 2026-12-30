// SPDX-License-Identifier: GPL-3.0-only
// Perspective math adapted from the Rustudio contributors' camera.rs:428-465
// (crates/rustudio-render/src) and crates/rustudio-core/src/mech.rs at
// a00f0eb849499ad604bdab700d1cd259e004e2df. Standalone numerical oracle.
// Input and output use Blood's orbit representation and f32 field precision.
use std::io::{self, BufRead};

fn main() {
    for line in io::stdin().lock().lines() {
        let line = line.unwrap();
        let values: Vec<f32> = line.split_whitespace().map(|x| x.parse().unwrap()).collect();
        let [distance, yaw, pitch, notches, shift, dx, dy]: [f32; 7] = values.try_into().unwrap();
        let d = f64::from(distance).max(0.5);
        let speed = if shift != 0.0 { 0.2_f32 } else { 15.0_f32 };
        let travel = f64::from(notches.abs()) * f64::from(speed);
        let next = (if notches > 0.0 {
            (d - travel.min(d * 0.5)).max(0.5)
        } else {
            (d + travel.min(d * 0.75 + 2.0)).min(100_000.0)
        }) as f32;

        // Rustudio uses positive pitch for looking up, Blood for looking down.
        let (sy, cy) = yaw.sin_cos();
        let (sp, cp) = (-pitch).sin_cos();
        let [fx, fy, fz] = [-sy * cp, sp, -cy * cp];
        let inv = (fx * fx + fz * fz).sqrt().recip();
        let right = [-fz * inv, 0.0, fx * inv];
        let up = [-right[2] * fy, right[2] * fx - right[0] * fz, right[0] * fy];
        let k = f64::from(next.max(1.0)) * f64::from(0.0016_f32);
        let mut target = [13.0_f32, -7.0, 3.0];
        for i in 0..3 {
            let delta = -f64::from(right[i]) * f64::from(dx) + f64::from(up[i]) * f64::from(dy);
            target[i] = (f64::from(target[i]) + k * delta) as f32;
        }
        println!("{} {} {} {} {} {}", next, yaw, pitch, target[0], target[1], target[2]);
    }
}
