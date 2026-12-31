// Four-cornered shapes, because that is what a DS draws best. A mesh is a flat list, 11 numbers a corner:
// x y z, u v, sheet, shade, kind, seed, and a face carries its middle, its normal, its size and how far off it is still worth drawing.
const K = { WALL: 0, WET: 1, WINDOW: 2, SPRITE: 3, WATER: 4, PAINT: 5, LIGHT: 6 }, W = 9
const { min, max, abs, floor, round, sin, cos, atan2, hypot, PI, random, sqrt } = Math
const clamp = (v, a, b) => v < a ? a : v > b ? b : v, mix = (a, b, t) => a + (b - a) * t, wrapA = a => { while (a > PI) a -= PI * 2; while (a < -PI) a += PI * 2; return a }, ease = t => t * t * (3 - 2 * t)
const rng = s => () => (s = Math.imul(s ^ s >>> 15, 2246822519) + 0x9e3779b9 | 0, ((s ^ s >>> 13) >>> 0) / 4294967296)
const MOON = [-.52, .6, -.6]
class Mesh {
  constructor() { this.q = [] }
  // a b c d: bottom left, bottom right, top right, top left, as seen from outside
  quad(a, b, c, d, uv, sheet, o = {}) {
    const e = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], f = [d[0] - a[0], d[1] - a[1], d[2] - a[2]], g = [c[0] - b[0], c[1] - b[1], c[2] - b[2]]; let n = [f[1] * e[2] - f[2] * e[1], f[2] * e[0] - f[0] * e[2], f[0] * e[1] - f[1] * e[0]], l = hypot(...n)
    if (l < 1e-6) { n = [g[1] * e[2] - g[2] * e[1], g[2] * e[0] - g[0] * e[2], g[0] * e[1] - g[1] * e[0]]; l = hypot(...n) || 1 } n = n.map(v => v / l)
    const s = o.shade ?? (.62 + .42 * max(0, n[0] * MOON[0] + n[1] * MOON[1] + n[2] * MOON[2]) + (n[1] > .7 ? .1 : 0)) * (o.dim ?? 1), k = o.kind ?? K.WALL, sd = o.seed ?? 0, [u0, v0, u1, v1] = uv, p = new Float32Array(36), P = [a, b, c, d], U = [u0, u1, u1, u0], V = [v1, v1, v0, v0]; if (o.uvs) o.uvs.forEach(([x, y], i) => { U[i] = x; V[i] = y })
    for (let i = 0; i < 4; i++) p.set([P[i][0], P[i][1], P[i][2], U[i], V[i], sheet, s, k, sd], i * W)
    const m = [0, 1, 2].map(i => (a[i] + b[i] + c[i] + d[i]) / 4), r = max(...P.map(v => hypot(v[0] - m[0], v[1] - m[1], v[2] - m[2]))); this.q.push({ p, n, m, r, far: o.far ?? 1e9, two: !!o.two, k }); return this }
  // four walls of a block. tile: metres of wall to one sheet across, and up
  walls(x0, z0, x1, z1, y0, y1, sheet, o = {}) { const t = o.tile ?? 16, bay = t / 4, tall = o.tall ?? 16, F = (w, a, b) => { const n = max(1, round(w / bay)) / 4; this.quad([a[0], y0, a[1]], [b[0], y0, b[1]], [b[0], y1, b[1]], [a[0], y1, a[1]], o.row !== undefined ? [0, o.row + .002, n, o.row + .248] : [0, -y1 / tall, n, -y0 / tall], sheet, o) }; F(x1 - x0, [x0, z0], [x1, z0]); F(x1 - x0, [x1, z1], [x0, z1]); F(z1 - z0, [x0, z1], [x0, z0]); F(z1 - z0, [x1, z0], [x1, z1]); return this }
  top(x0, z0, x1, z1, y, uv, sheet, o) { return this.quad([x0, y, z0], [x1, y, z0], [x1, y, z1], [x0, y, z1], uv, sheet, o) }
  gable(x0, z0, x1, z1, y, h, along, o = {}) { const R = T.ROOF, u = o.wall ?? T.TENEMENT, mx = (x0 + x1) / 2, mz = (z0 + z1) / 2; if (along) { const L = (z1 - z0) / 12; this.quad([x0, y, z1], [x0, y, z0], [mx, y + h, z0], [mx, y + h, z1], [0, 0, L, .5], R, o).quad([x1, y, z0], [x1, y, z1], [mx, y + h, z1], [mx, y + h, z0], [0, 0, L, .5], R, o); for (const [z, s] of [[z0, 1], [z1, -1]]) this.quad(s > 0 ? [x0, y, z] : [x1, y, z], s > 0 ? [x1, y, z] : [x0, y, z], [mx, y + h, z], [mx, y + h, z], [.93, .3, 1, .4], u, o) } else { const L = (x1 - x0) / 12; this.quad([x0, y, z0], [x1, y, z0], [x1, y + h, mz], [x0, y + h, mz], [0, 0, L, .5], R, o).quad([x1, y, z1], [x0, y, z1], [x0, y + h, mz], [x1, y + h, mz], [0, 0, L, .5], R, o); for (const [x, s] of [[x0, 1], [x1, -1]]) this.quad(s > 0 ? [x, y, z1] : [x, y, z0], s > 0 ? [x, y, z0] : [x, y, z1], [x, y + h, mz], [x, y + h, mz], [.93, .3, 1, .4], u, o) } return this }
  spire(x0, z0, x1, z1, y, h, o = {}) { const m = [(x0 + x1) / 2, y + h, (z0 + z1) / 2], c = [[x0, z0], [x1, z0], [x1, z1], [x0, z1]]; for (let i = 0; i < 4; i++) { const a = c[i], b = c[(i + 1) % 4]; this.quad([a[0], y, a[1]], [b[0], y, b[1]], m, m, [0, 0, 1, .5], T.ROOF, o) } return this }
  block(x0, z0, x1, z1, y0, y1, uv, sheet, o = {}) { const f = (a, b) => this.quad([a[0], y0, a[1]], [b[0], y0, b[1]], [b[0], y1, b[1]], [a[0], y1, a[1]], uv, sheet, o); f([x0, z0], [x1, z0]); f([x1, z0], [x1, z1]); f([x1, z1], [x0, z1]); f([x0, z1], [x0, z0]); if (!o.open) this.quad([x0, y1, z0], [x1, y1, z0], [x1, y1, z1], [x0, y1, z1], uv, sheet, o); if (o.under) this.quad([x0, y0, z1], [x1, y0, z1], [x1, y0, z0], [x0, y0, z0], uv, sheet, o); return this }
}
