// SPDX-License-Identifier: GPL-3.0-only
// Rustudio contributors. Extracted from crates/rustudio-core/src/mech.rs
// at a00f0eb849499ad604bdab700d1cd259e004e2df, lines 517–519.
pub const SIM_HZ: f64 = 60.0; // fixed simulation (UseFixedSimulation, AuthorityMode Server): simulation frames per second. Roblox's docs, Enum.StepFrequency: "the Roblox simulation pipeline runs at 60 Hz"; Studio 0.749: 1/60 s frames, time() = frame / 60
pub const SIM_MAX_FRAMES_PER_TICK: u32 = 4; // fixed simulation: most simulation frames one rendered frame runs; the time past them is dropped, not owed (measured, Studio 0.749: frames of 0.9-1.0 s ran 4 on the server; equals MAX_FRAME_DT of 1/15 s)
pub const SIM_STEP_FRAMES: [u32; 6] = [1, 2, 4, 6, 12, 60]; // Enum.StepFrequency Hz60, Hz30, Hz15, Hz10, Hz5, Hz1: simulation frames between BindToSimulation / BindToAnimation calls, due when the frame number is a multiple (Roblox's docs: each "divides that base rate"; Studio 0.749: deltaTime = this / 60, Hz30 at frames 0, 2, 4…)
