// SPDX-License-Identifier: GPL-3.0-only
// Harness for rustudio-core's grass_pack kernel.
mod grass_pack;
use grass_pack::emit;

fn fixture() -> Vec<u8> {
    let source = std::fs::read_to_string("quantization.hex").expect("read grass fixture");
    let source = source.trim();
    assert_eq!(source.len(), 128 * 68 * 2);
    (0..source.len())
        .step_by(2)
        .map(|at| u8::from_str_radix(&source[at..at + 2], 16).unwrap())
        .collect()
}

fn decode(data: &[u8]) -> [[f32; 11]; 128] {
    assert_eq!(data.len(), 128 * 68);
    std::array::from_fn(|r| {
        std::array::from_fn(|c| {
            let start = 68 * r + 4 * c;
            f32::from_le_bytes(data[start..start + 4].try_into().unwrap())
        })
    })
}

fn blade(f: &[f32; 11], shift: f32) -> [[f32; 4]; 3] {
    let p = [f[0] + shift, f[1] - shift, f[2] + shift];
    emit(p, [f[3], f[4], f[5]], [f[6], f[7], f[8]], f[9], f[10])
}

fn validate(data: &[u8], samples: &[[f32; 11]; 128]) -> u64 {
    let mut hash = 0u64;
    for (r, sample) in samples.iter().enumerate() {
        let actual = blade(sample, 0.0);
        for (c, x) in actual.iter().flatten().enumerate() {
            let at = r * 68 + 44 + 2 * c;
            let expected = i16::from_le_bytes([data[at], data[at + 1]]) as f32 / 512.0;
            assert_eq!(x.to_bits(), expected.to_bits(), "blade {r}, component {c}");
            hash = hash.wrapping_mul(16777619) ^ u64::from(x.to_bits());
        }
    }
    hash
}

fn benchmark(samples: &[[f32; 11]; 128], count: u64) -> u64 {
    let mut hash = 0u64;
    for i in 0..count {
        let shift = ((i >> 7) & 65535) as f32 / 512.0;
        let actual = blade(&samples[(i & 127) as usize], shift);
        for x in actual.iter().flatten() {
            hash = hash.wrapping_mul(16777619) ^ u64::from(x.to_bits());
        }
    }
    hash
}

fn main() {
    let data = fixture();
    let samples = decode(&data);
    match std::env::args().nth(1).as_deref() {
        None => println!("{}", validate(&data, &samples)),
        Some("bench") => println!("{}", benchmark(&samples, 4194304)),
        _ => std::process::exit(2),
    }
}
