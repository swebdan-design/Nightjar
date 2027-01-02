// Synthesises every instrument sample for the DS sound chip from scratch.
//   node tools/samples.js        writes data/snd.bin and arm9/snd.h
// Loops are built in the frequency domain: each harmonic is smeared across neighbouring bins with random phase,
// so they carry their own chorus and hall, and join end to end without a click.
const fs = require('fs'), path = require('path'), SR = 22050, W = 2 * Math.PI, hz = n => 440 * 2 ** ((n - 69) / 12);
let seed = 7; const rnd = () => (seed = Math.imul(seed, 1664525) + 1013904223 >>> 0) / 2 ** 32;
function ifft(re, im) { const n = re.length; for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { [re[i], re[j]] = [re[j], re[i]]; [im[i], im[j]] = [im[j], im[i]]; } }
  for (let L = 2; L <= n; L <<= 1) { const a = W / L, wr = Math.cos(a), wi = Math.sin(a); for (let i = 0; i < n; i += L) { let r = 1, m = 0; for (let k = 0; k < L / 2; k++) { const p = i + k, q = p + L / 2, x = re[q] * r - im[q] * m, y = re[q] * m + im[q] * r; re[q] = re[p] - x; im[q] = im[p] - y; re[p] += x; im[p] += y; const t = r * wr - m * wi; m = r * wi + m * wr; r = t; } } } }
const low = (f, fc, q) => { const r = f / fc; return 1 / Math.sqrt((1 - r * r) ** 2 + (r / q) ** 2); };
// How loud a loop is all the way round, 25 ms at a time. Random phases can leave a moment where the parts cancel, and in a loop that hole comes back every second.
function around(b) { const N = b.length, w = 552, e = new Float64Array(N); let s = 0; for (let i = -w >> 1; i < w >> 1; i++) s += b[(i + N) % N] ** 2; for (let i = 0; i < N; i++) { e[i] = Math.sqrt(Math.max(s, 1e-12) / w); s += b[(i + (w >> 1)) % N] ** 2 - b[(i - (w >> 1) + N) % N] ** 2; } return e; }
// So: throw the phases many times, keep the evenest, then ride the level the rest of the way. A soft sound and its bright twin
// play together, so they are made from the same throw: their waves then add up instead of cancelling
function pads(N, note, cents, ...amps) { let best = null, bq = -1; for (let t = 0; t < 40; t++) { const s0 = Math.imul(seed + t * 7919, 1664525) >>> 0, set = []; let q = 9; for (const a of amps) { seed = s0; const b = smear(N, note, cents, a), e = around(b); let s = 0, m = 1e9; for (const v of e) { s += v; m = Math.min(m, v); } q = Math.min(q, m / (s / N)); set.push(b); } if (q > bq) { bq = q; best = set; } }
  for (const b of best) { const e = around(b); let s = 0; for (const v of e) s += v; s /= N; for (let i = 0; i < N; i++) b[i] *= Math.min(3, (s / e[i]) ** .8); } return best; }
const pad = (N, note, cents, amp) => pads(N, note, cents, amp)[0];
function smear(N, note, cents, amp) {                                // amp(h, f) -> level of harmonic h
  const re = new Float64Array(N), im = new Float64Array(N), f0 = hz(note); for (let h = 1; h * f0 < SR * .46; h++) { const f = f0 * h, a = amp(h, f), bw = Math.max(.35, f * (2 ** (cents / 1200) - 1)) * N / SR, c = f * N / SR, R = Math.ceil(bw * 2.5); let tot = 0; const g = []; for (let k = Math.max(1, Math.round(c) - R); k <= Math.round(c) + R && k < N / 2; k++) { const v = Math.exp(-(((k - c) / bw) ** 2)); g.push([k, v]); tot += v * v; } for (const [k, v] of g) { const p = rnd() * W, A = a * v / Math.sqrt(tot); re[k] += A * Math.cos(p); im[k] += A * Math.sin(p); } }
  ifft(re, im); return re;
}
const norm = (b, rms, peak = 31000) => { let s = 0, m = 0; for (const v of b) { s += v * v; m = Math.max(m, Math.abs(v)); } const k = Math.min(rms * 32767 / Math.sqrt(s / b.length), peak / m); return Int16Array.from(b, v => Math.round(v * k)); };
const out = [], add = (name, data, note, loop) => { if (data.length & 1) data = data.slice(0, -1); out.push({ name, data, note, loop }); };
const saw = (fc, q) => (h, f) => 1 / h * low(f, fc, q);

for (const n of [33, 39, 45, 51, 57, 63, 69, 75]) { const N = 32768, A = saw(330 + hz(n) * .7, .9), B = saw(2100 + hz(n) * 1.6, 1.5), p = n < 45 ? [pad(N, n, 17, A), pad(N / 2, n, 15, B)] : pads(N, n, 17, A, B); add('BRASS', norm(p[0], .2), n, 1); add('BRASSB', norm(p[1], .2), n, 1); }
const two = (name, N, n, c, a, b) => { const p = pads(N, n, c, a, b); add(name, norm(p[0], .2), n, 1); add(name + 'B', norm(p[1], .2), n, 1); };
for (const n of [57, 63, 69, 75, 81]) { const N = 16384, pw = h => Math.abs(Math.sin(Math.PI * h * .4)), a = (fc, q) => (h, f) => (.6 + .5 * pw(h)) / h * low(f, fc, q); two('LEAD', N, n, 5, a(700 + hz(n), 1.1), a(2600 + hz(n) * 1.5, 2)); }
for (const n of [28, 36, 44]) add('BASS', norm(pad(16384, n, 5, (h, f) => (h === 1 ? 1.6 : 1 / h) * low(f, 190 + hz(n) * .8, 1)), .26), n, 1);
// other sounds for the synth panel
{ const vowel = fs_ => (h, f) => h ** -.6 * fs_.reduce((a, [c, w, g]) => a + g * Math.exp(-(((f - c) / w) ** 2)), .02), OO = vowel([[330, 170, 1], [780, 160, .4]]), AH = vowel([[680, 200, 1], [1120, 200, .8], [2650, 350, .35], [3300, 400, .15]]), bell = t => h => t[h] || 0, P5 = [45, 53, 61, 69, 77], P = [57, 63, 69, 75, 81];
  for (const n of P5) { two('CHOIR', 16384, n, 21, OO, AH); }
  for (const n of P5) { two('GLASS', 16384, n, 8, bell({ 1: 1, 2: .15, 4: .3 }), bell({ 1: .5, 3: .3, 4: .6, 7: .22, 9: .3, 13: .12 })); }
  for (const n of P) { two('FLUTE', 8192, n, 6, bell({ 1: 1, 2: .12, 3: .05 }), bell({ 1: 1, 2: .5, 3: .22, 4: .12, 5: .06 })); }
  const sq = (fc, q) => (h, f) => h & 1 ? 1 / h * low(f, fc, q) : 0; for (const n of P) { two('SQUARE', 8192, n, 3, sq(600 + hz(n), 1), sq(3000 + hz(n) * 1.5, 1.6)); }
  for (const n of [28, 36, 44]) add('PULSE', norm(pad(8192, n, 3, (h, f) => Math.abs(Math.sin(Math.PI * h * .28)) / h * low(f, 520 + hz(n) * 2, 1.8)), .24), n, 1);
  for (const n of [28, 36, 44]) add('SUB', norm(pad(8192, n, 2, bell({ 1: 1, 2: .1 })), .28), n, 1); }
// electric piano: struck, with two quiet repeats fading into the distance
for (const n of [60, 72, 84]) { const N = 30000, b = new Float64Array(N), f = hz(n), hit = (t0, g, dull) => { for (let i = t0; i < N; i++) { const t = (i - t0) / SR, e = Math.exp(-t * 3.6) * Math.min(1, t * 900), m = Math.exp(-t * 9) * .5 * dull; b[i] += g * e * Math.sin(W * f * t + m * Math.sin(W * f * 3 * t)) + g * .25 * e * Math.sin(W * f * 1.003 * t); } }; hit(0, 1, 1); hit(9900, .34, .5); hit(19800, .13, .3); for (let i = N - 4000; i < N; i++) b[i] *= (N - i) / 4000; add('KEYS', norm(b, .16), n, 0); }
{ const N = 16384, re = new Float64Array(N), im = new Float64Array(N); for (let k = 40; k < N / 2; k++) { const f = k * SR / N, a = Math.min(1, f / 900) * low(f, 3400, .7), p = rnd() * W; re[k] = a * Math.cos(p); im[k] = a * Math.sin(p); } ifft(re, im); add('RAIN', norm(re, .16), 60, 1); }
{ const drum = (name, len, fn) => { const N = len * SR | 0, b = new Float64Array(N); let lp = 0, bp = 0; for (let i = 0; i < N; i++) { const t = i / SR, n = rnd() * 2 - 1; b[i] = fn(t, n, i, b) * Math.min(1, t * 700) * Math.min(1, (N - i) / 600); } add(name, norm(b, .25), 60, 0); };
  let ph = 0, y = 0; const boom = (f0, sw, tau, dk, hall) => (t, n) => { ph += (f0 + sw * Math.exp(-t / tau)) / SR; y += (n - y) * .03; return Math.sin(W * ph) * Math.exp(-t / dk) + y * hall * Math.exp(-t / .8) * Math.min(1, t * 12); };
  drum('KICK', .7, boom(48, 150, .035, .22, .25)); ph = y = 0; drum('THUD', 2.2, boom(41, 50, .12, .5, 1.1));
  let s1 = 0; drum('SNARE', 1.1, (t, n) => { s1 += (n - s1) * .35; return (n - s1) * .7 * Math.exp(-t / .09) + Math.sin(W * 178 * t) * .5 * Math.exp(-t / .06) + s1 * .16 * Math.exp(-t / .4); });
  let h1 = 0; drum('HAT', .16, (t, n) => { h1 += (n - h1) * .7; return (n - h1) * Math.exp(-t / .028); }); let h2 = 0; drum('METAL', 1.4, (t, n) => [1, 1.48, 1.8, 2.55, 2.63, 3.9].reduce((a, r) => a + Math.sin(W * 410 * r * t + r), 0) / 6 * Math.exp(-t / .38)); drum('CLICK', .12, (t, n) => Math.sin(W * 1500 * t) * Math.exp(-t / .012)); }

// the rain is noise, and noise hides the chip's own 4-bit squeeze: a quarter of the room. First word: where it starts
function squeeze(d) { const step = ST, o = Buffer.alloc(4 + (d.length >> 1)); let p = d[0], x = 40, n = 0; o.writeInt16LE(p, 0); o[2] = x; for (const v of d) { const s = step[x]; let e = v - p, c = 0; if (e < 0) { c = 8; e = -e; } let q = s >> 3; if (e >= s) { c |= 4; e -= s; q += s; } if (e >= s >> 1) { c |= 2; e -= s >> 1; q += s >> 1; } if (e >= s >> 2) { c |= 1; q += s >> 2; } p = c & 8 ? Math.max(-32767, p - q) : Math.min(32767, p + q); x = Math.max(0, Math.min(88, x + [-1, -1, -1, -1, 2, 4, 6, 8][c & 7])); o[4 + (n >> 1)] |= c << (n & 1) * 4; n++; } return o; }
const ST = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767];
for (const o of out) { o.bytes = o.name === 'RAIN' ? squeeze(o.data) : Buffer.from(o.data.buffer, o.data.byteOffset, o.data.length * 2); }
let off = 0; const names = [...new Set(out.map(o => o.name))], rows = out.map(o => { const r = `{${off},${o.bytes.length / 4},${o.note},${o.loop}}`; off += o.bytes.length; return r; }), D = path.join(__dirname, '../');
fs.writeFileSync(D + 'data/snd.bin', Buffer.concat(out.map(o => o.bytes)));
const pairs = n => n.endsWith('B') && names.includes(n.slice(0, -1)); let h = `// generated by tools/samples.js: do not edit\n#pragma once\n#include <stdint.h>\n// offset in bytes, length in words, note it was made at, loops\ntypedef struct { uint32_t off, len; uint8_t note, loop; } Snd;\n#define SND_RATE ${SR}\nstatic const Snd snd[] = {${rows}};\n`;
for (const n of names) h += `#define SND_${n} ${out.findIndex(o => o.name === n)}\n#define N_${n} ${out.filter(o => o.name === n).length}\n`;
fs.writeFileSync(D + 'arm9/snd.h', h); console.log(out.length, 'samples', (off / 1024 | 0) + ' KB');
