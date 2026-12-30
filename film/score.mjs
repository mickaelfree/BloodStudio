// SPDX-License-Identifier: GPL-3.0-only
// "Registration marks" — an original procedural score for the BloodStudio film.
// node film/score.mjs out.wav     No samples, soundfonts or network services.
import { writeFileSync } from 'node:fs';

const output = process.argv[2];
if (!output) throw new Error('Usage: node film/score.mjs out.wav');

const rate = 48000, bpm = 120, beat = 60 / bpm, seconds = 36;
const length = seconds * rate, tau = 2 * Math.PI;
const { exp, sin, cos, tanh, min, max } = Math;
const frame = t => Math.round(t * rate);
const hz = note => 440 * 2 ** ((note - 69) / 12);
const channel = () => new Float32Array(length);
const stereo = () => [channel(), channel()];
const drums = stereo(), music = stereo(), send = stereo(), duck = channel();

// The same seed gives each impression a distinct, reproducible noise trace.
let seed = 0x4b19251d;
function noise() {
  seed ^= seed << 13;
  seed ^= seed >>> 17;
  seed ^= seed << 5;
  return (seed >>> 0) / 2147483648 - 1;
}

// Pan with equal power, round each event to the nearest sample, and taper
// both ends independently so even very short mechanical sounds stay click-free.
function play(bus, start, duration, level, pan, synthesis, room = 0, attack = .001) {
  const pos = frame(start), frames = frame(duration);
  const a = level * cos((pan + 1) * Math.PI / 4);
  const b = level * sin((pan + 1) * Math.PI / 4);
  const fadeIn = max(1, frame(attack)), fadeOut = min(frames / 3, frame(.025));
  for (let j = 0; j < frames && pos + j < length; j++) {
    const i = pos + j;
    const value = synthesis(j / rate) * min(1, j / fadeIn, (frames - 1 - j) / fadeOut);
    if (i < 0) continue;
    bus[0][i] += a * value;
    bus[1][i] += b * value;
    if (room) {
      send[0][i] += room * a * value;
      send[1][i] += room * b * value;
    }
  }
}

function kick(at, power = 1) {
  // A soft beater and an integrated pitch envelope ending at A1.
  play(drums, at, .39, .46 * power, 0, t => {
    const phase = tau * (55 * t + 2.45 * (1 - exp(-t / .022)));
    return exp(-t * 13.3) * tanh(1.55 * sin(phase)) + .07 * noise() * exp(-490 * t);
  }, 0, .0014);
  for (let j = 0; j < frame(.35) && frame(at) + j < length; j++) {
    const i = frame(at) + j;
    duck[i] = max(duck[i], .44 * power * min(1, j / 105) * exp(-j / (rate * .106)));
  }
}

function bass(at, note, duration, level = 1) {
  const pitch = tau * hz(note);
  play(music, at, duration, level * .33, 0, t => {
    const p = pitch * t + .052 * (1 - exp(-80 * t));
    const env = min(1, (duration - t) / .062) * (.59 + .41 * exp(-t * 8));
    return env * tanh(1.42 * (sin(p) + .25 * sin(p * 2) + .105 * sin(p * 3) * exp(-6 * t)));
  }, 0, .009);
}

// Feed roller, platen and metal return. Each is the sum of small resonators
// and filtered noise. The two return taps fall just behind the main strike.
function print(at, strength = 1, pan = 0) {
  for (const [offset, scale, tone] of [[0, 1, 202], [.012, .49, 381], [.031, .25, 752]]) {
    let low = 0, high = 0;
    play(drums, at + offset, .14, strength * scale * .177, pan, t => {
      const n = noise();
      low += .105 * (n - low);
      high += .59 * (n - high);
      const shell = sin(tau * tone * t) + .4 * sin(tau * tone * 2.74 * t);
      return shell * .61 * exp(-62 * t) + (high - low) * 1.4 * exp(-32 * t);
    }, .24, .0005);
  }
}

function tick(t0, level, pan, open = false) {
  let prev = 0, low = 0;
  play(drums, t0, open ? .17 : .052, .068 * level, pan, t => {
    const x = noise();
    low += .72 * (x - low);
    const top = low - prev;
    prev = low;
    return exp(-(open ? 24 : 100) * t) * (top + .2 * sin(tau * 4530 * t));
  }, .23, .0006);
}

function paper(end, span, gain, direction) {
  for (const side of [-1, 1]) {
    let wide = 0, narrow = 0;
    play(drums, end - span, span, gain * .115, side * .69, t => {
      const u = t / span, x = noise();
      const cut = .025 + .43 * u * u;
      wide += cut * (x - wide);
      narrow += .21 * cut * (x - narrow);
      const swell = u ** 1.8 * (1 - .5 * side * direction * (u * 2 - 1));
      return (wide - narrow) * swell * (.89 + .11 * sin(tau * t * 9));
    }, .28);
  }
}

// A stereo chord bed. The two oscillators drift by a fraction of a hertz.
// Each voice rolls off before the next downbeat, leaving room for the bass.
function chord(at, duration, notes, level) {
  notes.forEach((note, i) => {
    const pitch = tau * hz(note);
    for (const side of [-1, 1]) {
      const detune = 1 + side * (.0011 + i * .00029);
      play(music, at + i * .014, duration + .35, level * .039, side * (.28 + i * .12), t => {
        const p = pitch * detune * t + i * .98 + .09 * sin(tau * .52 * t);
        const env = min(1, (duration + .35 - t) / .59) * (.72 + .28 * exp(-t * 3.5));
        return env * (sin(p) + .21 * sin(2 * p) + .06 * sin(3 * p));
      }, .58, .094);
    }
  });
}

// Soft struck-glass voice. An inharmonic transient settles to a round sine.
function key(at, midi, level = 1, pan = 0, decay = .32) {
  const pitch = tau * hz(midi);
  play(music, at, decay * 4.8, .189 * level, pan, t => {
    const p = pitch * t + .008 * sin(tau * 5.2 * t);
    const transient = .55 * sin(p * 2.012) * exp(-t * 18);
    return exp(-t / decay) * (.83 * sin(p + transient) +
      .17 * sin(2.002 * p) * exp(-3.1 * t) + .085 * sin(3.008 * p) * exp(-t * 9));
  }, .67, .004);
}

function phrase(start, notes, gain = 1) {
  notes.forEach(([step, midi, velocity, decay], i) => {
    key(start + step * beat / 4, midi, gain * velocity, i % 2 ? .18 : -.12, decay || .28);
  });
}

// Each edit confirmation has an ascending two-note mark and a quiet keybed.
function confirm(at, midi) {
  print(at, .49, -.09);
  key(at, midi, .73, -.2, .14);
  key(at + .085, midi + 7, .61, .22, .29);
}

// Time in seconds. Every bar specifies its own pulse, so the two six-beat
// sections and the three consecutive builds remain locked to the picture.
const Dm = [53, 57, 60, 64], Bb = [50, 57, 60, 65], Gm = [53, 57, 58, 62];
const F = [53, 57, 60, 67], C = [52, 55, 62, 69], A = [52, 55, 61, 64];
const changes = [
  [0, 3, 38, Dm, .81], [3, 3, 34, Bb, .89], [6, 2, 31, Gm, .93], [8, 2, 33, A, .74],
  [10, 2, 38, Dm, .78], [12, 2, 34, Bb, .77], [14, 2, 36, C, .78], [16, 1, 33, A, .62],
  [17, 1.5, 34, Bb, .94], [18.5, 1.5, 36, C, .94], [20, 2, 38, Dm, 1],
  [22, 2, 36, C, .92], [24, 2, 31, Gm, .86], [26, 2, 34, Bb, .93],
  [28, 2, 29, F, 1], [30, 1, 36, C, .88], [31, 1, 33, A, .87],
  [32, 2, 38, Dm, .93], [34, 1.62, 38, [50, 57, 62, 65], .82],
];
for (const [at, duration, root, voices, gain] of changes) {
  chord(at, duration, voices, gain);
  const shape = at < 3 || at >= 32 ? [[0, 0, 1.33, .85]] :
    [[0, 0, .57, 1], [.75, 12, .18, .49], [1, 0, .34, .82], [1.625, 7, .24, .58],
      [2, 0, .46, .74], [2.625, 12, .24, .47]];
  for (const [delay, octave, width, velocity] of shape) {
    if (delay + .1 < duration)
      bass(at + delay, root + octave, min(width, duration - delay - .035), velocity * gain);
  }
}

// The first note and printed return recur as the logo, progress and end card.
const mark = [[0, 69, 1, .41], [3, 72, .66], [6, 76, .86], [9, 74, .94, .46]];
kick(0, .85);
print(.012, .86, -.08);
phrase(.012, mark);
key(2.25, 65, .49, -.26, .4);
phrase(3, [[0, 62, .92], [3, 65, .58], [6, 69, .79], [9, 72, .74, .43], [16, 69, .59]], .88);
phrase(6, [[0, 70, .83], [3, 69, .64], [6, 65, .75], [10, 62, .49],
  [16, 64, .79], [19, 67, .62], [22, 69, .74], [28, 73, .49]], .89);
phrase(10, mark, .78);
key(12, 65, .51);
key(12.375, 69, .56, .12);
confirm(12.94, 74);
phrase(14, [[0, 67, .76], [3, 72, .67], [6, 76, .91], [9, 74, .65], [12, 69, .54]], .83);
confirm(16.37, 76);

// Three separate presses, one per local build.
for (const [at, low, high, pan] of [[17, 62, 69, -.34], [18, 65, 72, 0], [19, 67, 74, .34]]) {
  kick(at, .97);
  print(at + .007, 1.1, pan);
  key(at + .013, low, .89, pan, .36);
  key(at + .188, high, .47, -pan, .18);
  tick(at + .498, .73, pan, true);
}

phrase(20, mark, 1.02);
phrase(22, [[0, 67, .8], [3, 72, .72], [6, 76, .91], [8, 79, .58], [11, 76, .73]], .86);
phrase(24, [[0, 62, .82, .5], [6, 65, .64], [9, 69, .71], [12, 70, .57]], .89);
phrase(26, [[0, 69, .87], [3, 65, .71], [6, 62, .84], [11, 60, .51]], .86);
phrase(28, [[0, 65, .94], [3, 69, .67], [6, 72, .8], [9, 77, .77, .37]], .93);
phrase(30, [[0, 76, .8], [3, 72, .57], [6, 67, .64], [8, 69, .77], [11, 73, .69]], .88);
kick(32, .94);
print(32.008, .8, -.05);
phrase(32, mark, .91);
key(34, 62, .96, -.15, .55);
key(34.02, 69, .58, .25, .48);
key(34.045, 74, .62, -.01, .65);
print(34.012, .55);

// Slightly late offbeats. The quieter edit and RAM passages leave more space.
for (let n = 6; n < 64; n++) {
  const at = n * beat;
  if (at >= 17 && at < 20) continue;
  const level = at < 6 ? .73 : at >= 24 && at < 28 ? .77 : at >= 20 ? .98 : .84;
  const gap = at === 12.5 || at === 13 || at === 16.5 || at === 31.5;
  if (gap) continue;
  if (n % 2 === 0 || (at >= 20 && at < 24)) kick(at, level * (n % 2 ? .68 : 1));
  if (n % 2) print(at + .006, level * .86, n % 4 === 1 ? -.14 : .14);
  tick(at + .256, level, n % 2 ? -.37 : .43, n % 8 === 7);
  if (n % 4 === 3) tick(at + .391, level * .61, .25);
  if (at >= 6 && at < 10 || at >= 20 && at < 24 || at >= 28) {
    const voices = changes.find(([start, span]) => at >= start && at < start + span)[3];
    key(at + .254, voices[(n * 3) % 4] + 12, .245 * level, n % 2 ? .51 : -.5, .104);
  }
}
for (const [index, time] of [3, 6, 10, 17, 20, 24, 28, 32].entries()) {
  paper(time, time === 20 || time === 32 ? .69 : .39, 1, index % 2 ? -1 : 1);
  if (time !== 17 && time !== 32) print(time + .003, .63, -.1);
}

// A four-delay orthogonal feedback network and a dotted-eighth stereo throw.
const delays = [1487, 1789, 1999, 2137].map(n => new Float32Array(n));
const damp = [0, 0, 0, 0];
const echo = frame(.375);
const mix = stereo();
const lp = [0, 0], dc = [0, 0];
let peak = 0;
for (let i = 0; i < length; i++) {
  for (let k = 0; k < 4; k++)
    damp[k] += .49 * (delays[k][i % delays[k].length] - damp[k]);
  const sum = (damp[0] + damp[1] + damp[2] + damp[3]) * .5;
  for (let k = 0; k < 4; k++) {
    const d = delays[k];
    d[i % d.length] = (sum - damp[k]) * .72 + send[k % 2][i] * (k < 2 ? 1 : -.85);
  }
  const fade = min(1, max(0, (frame(35.90) - i) / frame(1.05)));
  for (let k = 0; k < 2; k++) {
    const tap = i >= echo ? send[1 - k][i - echo] * .24 : 0;
    const room = .115 * (damp[k] - damp[k + 2]);
    const raw = drums[k][i] + (music[k][i] + tap + room) * (1 - duck[i]);
    lp[k] += .87 * (raw - lp[k]);
    dc[k] += .0018 * (lp[k] - dc[k]);
    const x = tanh((lp[k] - dc[k]) * 1.62) * (.5 - .5 * cos(Math.PI * fade));
    mix[k][i] = x;
    peak = max(peak, Math.abs(x));
  }
}

const wav = Buffer.alloc(44 + 4 * length);
wav.write('RIFF', 0);
wav.writeUInt32LE(wav.length - 8, 4);
wav.write('WAVEfmt ', 8);
wav.writeUInt32LE(16, 16);
wav.writeUInt16LE(1, 20);
wav.writeUInt16LE(2, 22);
wav.writeUInt32LE(rate, 24);
wav.writeUInt32LE(rate * 4, 28);
wav.writeUInt16LE(4, 32);
wav.writeUInt16LE(16, 34);
wav.write('data', 36);
wav.writeUInt32LE(length * 4, 40);
const gain = 32767 * .825 / peak;
for (let i = 0; i < length; i++)
  for (let k = 0; k < 2; k++)
    wav.writeInt16LE(Math.round(mix[k][i] * gain), 44 + 4 * i + 2 * k);
writeFileSync(output, wav);
