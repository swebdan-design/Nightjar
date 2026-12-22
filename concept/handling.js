// How the garage should feel, in the units drive.c already uses, and a check that no machine is best at everything.
// Cars: top speed with the lever at full, pull, brake, turn (radians a second at a walk), weight (a taxi is 1), width.
// slip: small enough for pavements and gaps. ram: may hit traffic and keep going.
const CARS = {
  Dorhawk:   { top: 98,  pull: 36, brake: 62, turn: 2.0, mass: 1.4, w: 4.8 },
  Swift:     { top: 135, pull: 40, brake: 48, turn: 1.55, mass: .6, w: 5.2 },
  Poorwill:  { top: 58,  pull: 46, brake: 80, turn: 3.3, mass: .5, w: 4.1, slip: true },
  Potoo:     { top: 48,  pull: 14, brake: 34, turn: 1.3, mass: 9, w: 4.9, ram: true },
  Frogmouth: { top: 108, pull: 60, brake: 54, turn: 1.45, mass: 3, w: 5.7, ram: true },
  Oilbird:   { top: 88,  pull: 24, brake: 50, turn: 1.4, mass: 2.6, w: 4.7, parts: true },
};
// Aircraft: slow and top speed (boost held), pull, turn at slow speed, glide (forward for each unit down, engine off), room needed to set down (0: straight down)
const PLANES = {
  Nightjar: { slow: 18, top: 139, pull: 60, turn: 1.5, glide: 8, room: 0, land: 4.5 },
  Pennant:  { slow: 45, top: 190, pull: 45, turn: 1.1, glide: 22, room: 90, land: 9 },
  Bullbat:  { slow: 30, top: 120, pull: 85, turn: 2.8, glide: 4, room: 45, land: 6 },
  Hawkmoth: { slow: 0,  top: 52,  pull: 30, turn: 2.4, glide: 6, room: 0, land: 1.5 },
  Luna:     { slow: 0,  top: 20,  pull: 4,  turn: .25, glide: 99, room: 1e9, land: 1e9 },
};
const DT = 1 / 60, rate = (c, v) => c.turn * (1 - .425 * Math.min(1, v / 70));                          // the steering curve from drive.c
const corner = (c, R) => { let v = 2; while (v < c.top && (v + .5) / rate(c, v + .5) <= R) v += .5; return v; };
const speed = (c, v) => Math.min(c.top, v + c.pull * (1.12 - v / c.top) * DT);
const leg = (c, len, v0, v1) => { let x = 0, v = v0, t = 0; while (x < len && t < 300) { const stop = (v * v - v1 * v1) / 2 / (c.brake || 50); v = stop >= len - x ? Math.max(v1, v - (c.brake || 50) * DT) : speed(c, v); x += v * DT; t += DT; } return t; };
const trips = {
  // twenty blocks, empty road
  avenue: c => leg(c, 1000, 0, c.top),
  // twelve right angles, an avenue apart. An avenue is 38 wide, so a corner is a curve of about 16
  corners: c => { const v = corner(c, 16); let t = leg(c, 90, 0, v); for (let i = 0; i < 12; i++) t += 25 / v + leg(c, 75, v, v); return t; },
  // eight hundred units with a car in the way every fifty
  rush: c => { let v = 0, t = 0; for (let i = 0; i < 16; i++) { let x = 0; const gap = c.slip || c.parts ? c.top : corner(c, 34) * .75; while (x < 50) { const near = !c.slip && !c.parts && !c.ram && x > 30; v = near && v > gap ? Math.max(gap, v - c.brake * DT) : speed(c, v); x += Math.max(v, 3) * DT; t += DT; } if (c.ram) v *= c.mass / (c.mass + 1); } return t; },
};
const measure = c => { let v = 0, t = 0; while (v < c.top * .9) { v = speed(c, v); t += DT; } return { to90: t, stop: c.top ** 2 / 2 / c.brake, corner: corner(c, 16), ...Object.fromEntries(Object.entries(trips).map(([k, f]) => [k, f(c)])) }; };
const flights = {
  crosstown: p => leg({ ...p, brake: 60 }, 3000, p.slow, p.top),
  canyon: p => { let v = Math.max(p.slow, 5); while (v < p.top && (v + 1) / (p.turn * (1 - .3 * Math.min(1, v / 100))) <= 26) v++; return v / (p.turn * (1 - .3 * Math.min(1, v / 100))) > 30 ? Infinity : 2000 / v; },          // turning from street to street below the roofs
  errands: p => p.room > 60 ? Infinity : 6 * (leg({ ...p, brake: 60 }, 220, p.slow, p.slow) + p.land * 2),                                // six rooftops, stopping at each
};
const fly = p => Object.fromEntries(Object.entries(flights).map(([k, f]) => [k, f(p)]));
module.exports = { CARS, PLANES, measure, fly };
if (require.main === module) {
  const show = (T, f) => { const R = Object.fromEntries(Object.entries(T).map(([k, v]) => [k, f(v)])); console.table(Object.fromEntries(Object.entries(R).map(([k, r]) => [k, Object.fromEntries(Object.entries(r).map(([a, b]) => [a, isFinite(b) ? +b.toFixed(1) : 'cannot']))]))); return R; };
  const best = (R, keys) => { for (const k of keys) console.log(k.padEnd(10), Object.entries(R).sort((a, b) => a[1][k] - b[1][k]).map(x => x[0]).join(' < ')); };
  best(show(CARS, measure), Object.keys(trips)); best(show(PLANES, fly), Object.keys(flights));
}
