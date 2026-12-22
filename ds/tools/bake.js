// Bakes the DS art straight out of the browser concept, so the two always match.
//   node tools/bake.js          writes data/*.bin and arm9/art.h
const fs = require('fs'), path = require('path'), C = path.join(__dirname, '../../concept/'), D = path.join(__dirname, '../data/');
const src = f => fs.readFileSync(C + f, 'utf8');
const { DS, UI, Pilot } = eval('(()=>{' + src('engine.js').replace('return { NIGHTS,', 'return { TEX, GLASS, JET, unit, NIGHTS,') + src('ui.js').replace('return { title,', 'return { G, S, C, title,') + src('pilot.js') + ';return {DS,UI,Pilot}})()');
const { mod } = DS, bins = {}, out = [];
const pack = (w, h, bpp, f) => { const b = Buffer.alloc(w * h * bpp / 8); for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = y * w + x, v = f(x, y); b[i * bpp >> 3] |= v << (i * bpp & 7); } return b; };

// ---- 16-colour textures. Every index is a role; the game loads one palette for each step of fog.
// 0 stone 1 pier 2 lit window 3 dark window 4 lights with the music 5 fascia 6 wall black 7 passer-by 8-13 road greys
const tex = {
  wall: [32, 32, (x, y) => DS.TEX[y * 32 + x]],
  glass: [32, 32, (x, y) => DS.GLASS[y * 32 + x]],
  // shopfront: 9 units wide, 8 tall
  shop: [64, 64, (x, y) => { const u = x / 64 * 9, v = 8 - (y + .5) / 8, lit = v < 4.6 && v > .7 && u > .9 && mod(u, 2.7) > .35, band = v > 5 && v < 6.6; return lit ? v < 2.2 && mod(u * 3 | 0, 3) === 1 ? 7 : 2 : band ? 5 : 6; }],
  // avenue: 38 units across, one 50-unit block long
  avenue: [128, 128, (px, py) => road((px + .5) / 128 * 38 - 19, (py + .5) / 128 * 50, 12.5, 50, 9, true)],
  // cross street: 22 units across, one 100-unit block long
  street: [64, 256, (px, py) => road((px + .5) / 64 * 22 - 11, (py + .5) / 256 * 100, 7, 100, 18, false)],
  water: [32, 32, (x, y) => DS.hash(x >> 1, y >> 1, 4) > .86 ? 12 : 9],
};
function road(x, m, kerb, len, edge, ave) {
  const ax = Math.abs(x); if (ax > kerb) return 10; if (ax > kerb - .5) return 11;
  if (ax < kerb - 1) { if (Math.abs(m - edge) < 1.3 || Math.abs(m - len + edge) < 1.3) return mod(x, 2.4) < 1.3 ? 13 : 8; if (m > edge + 3 && m < len - edge - 3 && (ave ? Math.abs(ax - 4.1) < .22 && mod(m, 7) < 3.5 : ax < .25)) return 12; if (DS.hash(x * .7 | 0, m * .35 | 0, 6) > .9) return 9; }
  return 8;
}
bins.tex16 = Buffer.concat(Object.entries(tex).map(([n, [w, h, f]]) => { out.push([n, w, h]); return pack(w, h, 4, f); }));

// ---- 4-colour textures: 0 clear, 1 ink, 2 paper
const signs = DS.SIGNS.map(w => pack(16, 64, 2, (x, y) => { const u = (x + .5) / 16, v = (y + .5) / 64, n = w.length, k = (v - .04) / .92 * n; return u < .09 || u > .91 || v < .025 || v > .975 || w[Math.floor(k)]?.[Math.floor(mod(k, 1) * 9 - 1)]?.[Math.floor(u * 7 - 1)] ? 2 : 1; }));
const body = brolly => pack(16, 32, 2, (x, y) => { const X = (x - 7.5) / 8 * 1.1, Y = (31.5 - y) / 32 * 3.6, a = Math.abs(X); if (brolly && Y > 2.7 && Y < 3.35 && a < 1.0 - (Y - 2.7) * .9) return 2; if (Y > 2.05 && Y < 2.62 && a < .27) return Y < 2.5 && Y > 2.15 ? 2 : 1; return Y < 2.05 && a < .38 && !(Y < .8 && a < .07) ? 1 : 0; });
const dot = pack(16, 16, 2, (x, y) => Math.hypot(x - 7.5, y - 7.5) < 7.6 ? 2 : 0);
const K = 16, frame = (pose, d, ph, bank, w, tilt) => { const S = Pilot.sprite(K, d / 8 * Math.PI * 2, pose, ph, bank, tilt), foot = Math.round(pose === 'glide' ? S.R : S.foot), base = pose === 'glide' ? 32 : 61; return pack(w, 64, 2, (x, y) => { const X = x - w / 2 + S.R, Y = y - base + foot, v = X >= 0 && Y >= 0 && X < S.W && Y < S.W ? S.px[Y * S.W + X] : 0; return v === 0 ? 0 : v < 3 ? 1 : 2; }); };
const POSES = [['idle', 0], ...Array.from({ length: 8 }, (_, i) => ['run', (i + .5) / 8]), ['jump', 0], ['fall', 0], ['land', 0], ['call', 0]], man = [];
for (const [p, ph] of POSES) for (let d = 0; d < 8; d++) man.push(frame(p, d, ph, 0, 64, .2));
const glide = []; for (let b = -2; b <= 2; b++) for (const d of [7, 0, 1]) glide.push(frame('glide', d, 0, b / 3, 128, .55));
// swinging: seen from behind and a little to either side; the body's middle sits at the middle of the picture so it can turn with the line
const rig = []; for (const p of ['throw', 'swing0', 'swing1', 'swing2', 'swing3', 'swing4', 'swing5', 'launch', 'flip0', 'flip1', 'flip2', 'flip3', 'dive']) for (const d of [7, 0, 1]) { const S = Pilot.sprite(K, d / 8 * Math.PI * 2, p, 0, 0, .2), mid = Math.round(S.foot - .55 * .98 * K * 2.7); rig.push(pack(64, 64, 2, (x, y) => { const X = x - 32 + S.R, Y = y - 32 + mid, v = X >= 0 && Y >= 0 && X < S.W && Y < S.W ? S.px[Y * S.W + X] : 0; return v === 0 ? 0 : v < 3 ? 1 : 2; })); }
global.bakeEnv = { DS, pack }; const street = require('./street_art.js'); let at = Buffer.concat([...signs, body(0), body(1), dot, ...man, ...glide, ...rig]).length; const extra = []; for (const [n, l] of street.parts) { extra.push(`#define ${n} ${at}`); at += Buffer.concat(l).length; }
bins.tex4 = Buffer.concat([...signs, body(0), body(1), dot, ...man, ...glide, ...rig, ...street.parts.flatMap(p => p[1])]);

// ---- meshes and lettering
const jet = DS.JET, q = v => Math.round(v * 256), flat = jet.map(([m, ...p]) => `{${p.length},${m === 6 ? 1 : 0},{${p.flat().map(q).join(',')}}}`);
UI.G[','] = [0, 80, 48, 0, 0]; UI.G['#'] = [20, 127, 20, 127, 20]; const glyph = Object.entries(UI.G), word = []; [...'NIGHTJAR'].forEach((ch, i) => UI.S[ch].flatMap(k => typeof k === 'string' ? UI.C[k] : [k]).forEach(s => word.push([i * 27 + s[0] * 19, s[1] * 42, i * 27 + s[2] * 19, s[3] * 42].map(Math.round))));
glyph.push(['?', [2, 1, 81, 9, 6]], ['!', [0, 0, 95, 0, 0]], ["'", [0, 0, 3, 0, 0]]);
const font = Array(96).fill('{0}'); glyph.forEach(([c, b]) => font[c.charCodeAt(0) - 32] = `{${b.join(',')}}`);
let off = 0; const h = ['// generated by tools/bake.js: do not edit', '#pragma once', '#include <stdint.h>']; for (const [n, w, H] of out) { h.push(`#define T_${n.toUpperCase()} ${off}`); off += w * H / 2; }
h.push(`#define TEX16_SIZE ${off}`, `#define S_SIGN 0`, `#define N_SIGN ${signs.length}`, `#define S_BODY ${signs.length * 256}`, `#define S_DOT ${signs.length * 256 + 256}`, `#define S_MAN ${signs.length * 256 + 320}`, `#define S_GLIDE ${signs.length * 256 + 320 + man.length * 1024}`, `#define S_RIG ${signs.length * 256 + 320 + man.length * 1024 + glide.length * 2048}`, `#define TEX4_SIZE ${bins.tex4.length}`, `#define TEX16_BYTES ${bins.tex16.length}`, `#define MAN_K ${K}`,
  `static const uint8_t sign_len[] = {${DS.SIGNS.map(s => s.length)}};`, `typedef struct { uint8_t n, lit; int16_t p[12]; } JetFace;`, `static const JetFace jet_mesh[${jet.length}] = {${flat}};`, `#define JET_FACES ${jet.length}`, `static const uint8_t font[96][5] = {${font}};`, `static const uint8_t wordmark[][4] = {${word.map(w => `{${w}}`)}};`, `#define WORD_LINES ${word.length}`);
// every vehicle he can use, one after another. part 16 and up is trim, left off at a distance
const garage = require('../../concept/garage.js'), FLEET = ['Dorhawk', 'Poorwill', 'Potoo', 'Hawkmoth', 'Luna'], area = p => { let A = 0; for (let i = 1; i < p.length - 1; i++) { const u = p[i].map((v, k) => v - p[0][k]), w = p[i + 1].map((v, k) => v - p[0][k]); A += Math.hypot(u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]) / 2; } return A; };
const fleet = FLEET.map(n => n === 'Dorhawk' ? require('../../concept/car.js').faces.map(f => { const o = f.slice(); o.part = f.part; return o; }) : garage[n].map(f => { const o = f.slice(); o.part = area(f.slice(2)) < .3 && f[0] < 250 ? 16 : 0; return o; })); if (fleet.flat().some(f => f.length > 6)) throw 'vehicle faces';
h.push(`static const struct { uint8_t n, tone, id, part; int16_t p[12]; } fleet_mesh[] = {${fleet.flat().map(f => { const [t, id, ...p] = f; return `{${p.length},${t >> 3},${id},${f.part},{${p.flat().map(q).join(',')}}}`; })}};`, `static const uint16_t fleet_at[] = {${fleet.reduce((a, f) => [...a, a[a.length - 1] + f.length], [0])}};`);
h.push(...extra, `typedef struct { int16_t L, W, H, p[6][2]; } CarShape;`, `static const CarShape car_shape[] = {${street.CARS.map(c => `{${[c.L, c.W, c.H].map(v => Math.round(v * 32))},{${c.p.map(q => `{${q.map(v => Math.round(v * 32))}}`)}}}`)}};`);
if (Buffer.concat(signs).length !== signs.length * 256 || dot.length !== 64) throw 'sizes';
// textures are only needed at start-up, so they travel packed: 8 flags, then a plain byte or a 12-bit distance and 4-bit length
const squeeze = b => { const out = [], N = b.length, last = new Map(), prev = new Int32Array(N).fill(-1); for (let i = 0; i + 2 < N; i++) { const k = b[i] << 16 | b[i + 1] << 8 | b[i + 2]; prev[i] = last.has(k) ? last.get(k) : -1; last.set(k, i); }
  for (let i = 0; i < N;) { const at = out.length; out.push(0); for (let f = 0; f < 8 && i < N; f++) { let bl = 0, bd = 0; for (let j = prev[i], n = 0; j >= 0 && i - j <= 4096 && n < 400; j = prev[j], n++) { if (i - j < 2) continue; let l = 0; while (l < 18 && i + l < N && b[j + l] === b[i + l]) l++; if (l > bl) { bl = l; bd = i - j; if (l === 18) break; } } if (bl > 2) { out[at] |= 128 >> f; out.push((bl - 3) << 4 | (bd - 1) >> 8, (bd - 1) & 255); i += bl; } else out.push(b[i++]); } } return Buffer.from(out); };
fs.mkdirSync(D, { recursive: true }); for (const n in bins) { if (bins[n].length & 1) throw n; fs.writeFileSync(D + n + '.bin', squeeze(bins[n])); } fs.writeFileSync(path.join(__dirname, '../arm9/art.h'), h.join('\n') + '\n');
console.log(Object.fromEntries(Object.entries(bins).map(([n, b]) => [n, b.length])), 'jet faces', jet.length, 'man frames', man.length, 'glide', glide.length);
