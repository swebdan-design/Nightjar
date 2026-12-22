// The Dorhawk: his car. "Dorhawk" is an old country name for the nightjar, and the car is that bird at rest: wings folded
// into the rear fenders, a wide mouth for a grille, white wing spots for lamps, a spine that steps down like a setback tower.
// A face is [tone 0-255, part id, ...corners]. +z is the nose, y 0 the road. Same units and flat faces as the jet.
const Car = (() => {
  // the DS draws a light edge where part numbers differ, and only for some numbers: neighbours must differ, and all of these are light
  const EDGE = [0, 58, 59, 60, 60, 61, 62, 62, 58, 59, 63, 63, 60, 60, 60, 59, 60, 60, 60, 59, 60, 59, 59, 60];
  const F = [], face = (t, part, ...p) => { const id = EDGE[part]; for (let i = 1; i < p.length - 1; i += 2) { const f = [t, id, p[0], ...p.slice(i, i + 3)]; f.part = part; F.push(f); } }, both = f => { f(1); f(-1); };
  const DARK = 0, LOW = 0, MID = 22, HIGH = 138, LIT = 255;
  // skin between cross-sections, each a list of points; tone by strip
  const skin = (id, rings, tones) => { for (let k = 0; k < rings.length - 1; k++) for (let i = 0; i < rings[k].length - 1; i++) { const t = tones[i]; if (t != null) face(Array.isArray(t) ? t[k] : t, id, rings[k][i], rings[k][i + 1], rings[k + 1][i + 1], rings[k + 1][i]); } };

  // hull: a long prow, then a teardrop to the tail. [z, half width at the sill, at the shoulder, on top, sill, shoulder, top]
  const hull = [[5.7, .5, .56, .12, .55, 1.25, 1.62], [4.4, .8, .84, .26, .45, 1.45, 1.95], [2, 1.1, 1.08, .34, .4, 1.6, 2.12], [.4, 1.3, 1.24, .4, .4, 1.68, 2.16], [-2.6, 1.3, 1.24, .4, .4, 1.68, 2.1], [-4.9, .95, .85, .26, .5, 1.45, 1.75], [-6.7, .3, .26, .08, .7, 1.02, 1.12]]
    .map(([z, a, b, c, p, q, r]) => [[a, p, z], [b, q, z], [c, r, z], [-c, r, z], [-b, q, z], [-a, p, z]]);
  skin(1, hull, [DARK, LOW, MID, LOW, DARK]);

  // cabin: low, set far back, two-piece screen, tapering into the spine
  const cab = [[.75, 1.02, .5, 1.95, 2.02], [-.55, 1.02, .6, 1.72, 2.92], [-2, .98, .56, 1.72, 2.98], [-3.6, .72, .36, 1.68, 2.62], [-5.3, .3, .1, 1.5, 1.82]].map(([z, a, b, p, q]) => [[a, p, z], [b, q, z], [-b, q, z], [-a, p, z]]);
  skin(2, cab.slice(1), [LOW, MID, LOW]);
  both(s => { face(LIT, 3, [s * .08, 2.13, .72], [s * .98, 2.02, .42], [s * .6, 2.84, -.5], [s * .08, 2.92, -.42]); face(LOW, 2, [s * 1.02, 1.72, .5], [s * 1.02, 1.72, -.55], [s * .6, 2.92, -.55]);
    face(LIT, 4, [s * 1.03, 1.98, -.72], [s * .69, 2.7, -.76], [s * .67, 2.74, -1.75], [s * 1.01, 2, -1.9]); face(LIT, 4, [s * .99, 2.02, -2.1], [s * .67, 2.72, -2], [s * .58, 2.52, -2.9], [s * .86, 2.05, -3]); });

  // spine fin: four setbacks, from the roof to the tail, like a tower lying down
  for (const [a, b, lo, hi] of [[-1.5, -2.7, 2.7, 3.5], [-2.7, -4, 2.2, 3.08], [-4, -5.4, 1.5, 2.6], [-5.4, -7, .9, 2.05]]) both(s => face(LOW, 5, [s * .07, lo, a], [s * .07, hi, a - (a > -2 ? .7 : 0)], [s * .07, hi, b], [s * .07, lo, b]));
  both(s => { for (let i = 0; i < 3; i++) { const z = -3.75 - i * .42, w = .5 - i * .1, y = 2.5 - i * .2; face(LIT, 23, [s * .12, y + .03, z], [s * w, y - .1, z], [s * w, y - .2, z - .2], [s * .12, y - .07, z - .2]); } });     // louvred rear window

  // front fenders: long pods that run down into the sill
  both(s => { const R = [[5.35, 1.42, .3, .72, 1.12], [4.6, 1.62, .5, .62, 1.72], [3.2, 1.72, .56, .86, 1.98], [1.6, 1.72, .5, .56, 1.6], [-.2, 1.62, .34, .4, .92], [-1.5, 1.5, .2, .36, .56]].map(([z, x, w, lo, hi]) => [[s * (x + w), lo, z], [s * (x + w * .96), lo + (hi - lo) * .62, z], [s * (x + w * .3), hi, z], [s * (x - w * .7), hi - .06, z], [s * (x - w * 1.5), lo + (hi - lo) * .5, z]]);
    skin(s > 0 ? 6 : 7, R, [DARK, MID, HIGH, LOW]);
    face(DARK, s > 0 ? 6 : 7, ...R[0]);
    // hooded eye
    const e = Array.from({ length: 8 }, (_, i) => { const a = (i + .5) / 8 * Math.PI * 2; return [s * (1.5 + Math.cos(a) * .36), 1.14 + Math.sin(a) * .36, 5.42 - Math.sin(a) * .1]; }); face(LIT, 8, ...e.slice(0, 4).concat()); face(LIT, 8, e[3], e[4], e[7], e[0]); face(LIT, 8, ...e.slice(4));
    face(DARK, 9, [s * 1.0, 1.42, 5.62], [s * 1.98, 1.24, 5.5], [s * 1.95, 1.62, 4.7], [s * 1.1, 1.72, 4.7]); });

  // rear fenders: folded wings. The lower edge is scalloped like the jet's trailing edge, and covers the wheel
  both(s => { const id = s > 0 ? 10 : 11, top = [[.1, 1.3, .62], [-1.2, 1.78, 1.5], [-2.7, 1.98, 2.02], [-4.2, 1.92, 1.92], [-5.7, 1.68, 1.68], [-7.2, 1.36, 1.42]], low = [[.1, .42], [-1.2, .4], [-2.7, .34], [-4.2, .52], [-5.7, .6], [-7.2, .72]];
    const R = top.map(([z, x, h], i) => [[s * (x + .2), low[i][1], z], [s * (x + .22), low[i][1] + (h - low[i][1]) * .6, z], [s * (x - .12), h, z], [s * (x - .62), h - .04, z], [s * (x - .95), 1, z]]);
    skin(id, R, [DARK, MID, HIGH, LOW]);
    for (const [a, m, b, x, y] of [[-2.9, -4, -4.3, 2.16, .5], [-4.3, -5.5, -5.75, 1.96, .6], [-5.75, -7.3, -7.3, 1.66, .8]]) face(DARK, id, [s * x, y + .1, a], [s * (x - .06), y - .42, m], [s * (x - .14), y + .16, b]);   // the scallops
    // three white wing spots, each smaller, and the feather lines between them
    for (const [z, x, y, r] of [[-2.35, 2.2, 1.26, .4], [-3.75, 2.2, 1.28, .32], [-5.0, 2.12, 1.2, .26]]) face(LIT, 12, [s * x, y - r * .45, z + r], [s * (x - .02), y + r * .45, z + r * .7], [s * (x - .04), y + r * .45, z - r], [s * (x - .02), y - r * .45, z - r * .7]);
face(DARK, id, ...R[5]);
    for (let i = 0; i < 3; i++) { const y = .84 + i * .19, w = .34 - i * .08; face(LIT, 13, [s * (1.2 - w), y, -7.26], [s * (1.2 + w), y, -7.26], [s * (1.2 + w), y + .1, -7.26], [s * (1.2 - w), y + .1, -7.26]); } });       // tail lamps step in like a tower top

  // the mouth: a waterfall grille, tallest in the middle, bars like the bird's bristles
  for (let i = -3; i <= 3; i++) { const a = Math.abs(i), x = i * .155, z = 5.86 - a * .1, t = 1.62 - a * .15; face(LIT, 14, [x - .045, .52 + a * .05, z], [x + .045, .52 + a * .05, z], [x + .035, t, z - .14], [x - .035, t, z - .14]); }
  face(DARK, 15, [-.6, .48, 5.6], [.6, .48, 5.6], [.5, 1.34, 5.5], [-.5, 1.34, 5.5]);
  both(s => { face(LIT, 16, [0, .5, 6.1], [s * 1.0, .38, 5.75], [s * .98, .22, 5.75], [0, .32, 6.1]); face(LIT, 16, [s * 1.0, .38, 5.75], [s * 2.05, .5, 5.0], [s * 2.02, .34, 5.0], [s * .98, .22, 5.75]); });   // bumper: the jet's wing line

  // bonnet: a bright centre seam and two side slashes
  face(LIT, 17, [-.035, 1.66, 5.66], [.035, 1.66, 5.66], [.05, 2.2, .85], [-.05, 2.2, .85]);
  both(s => { for (let i = 0; i < 3; i++) { const z = 2.9 - i * .5; face(LIT, 18, [s * 1.0, 1.72, z], [s * .8, 1.82, z], [s * .8, 1.84, z - .16], [s * 1.0, 1.73, z - .16]); } });

  // front wheels, half hidden: a black tyre with a bright deco disc
  const wheel = (x, y, z, r, t, id) => { const p = Array.from({ length: 8 }, (_, i) => { const a = (i + .5) / 8 * Math.PI * 2; return [x, y + Math.sin(a) * r, z + Math.cos(a) * r]; }); face(t, id, ...p.slice(0, 4)); face(t, id, p[3], p[4], p[7], p[0]); face(t, id, ...p.slice(4)); };
  both(s => { wheel(s * 2.2, .72, 3.2, .72, DARK, 19); wheel(s * 2.24, .72, 3.2, .4, LIT, 20); wheel(s * 2.27, .72, 3.2, .16, DARK, 21); wheel(s * 1.9, .72, -3.2, .72, DARK, 22); });
  return { faces: F };
})();
if (typeof module !== 'undefined') module.exports = Car;
