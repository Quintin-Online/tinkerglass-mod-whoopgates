// shape.c: every gate's line stands off its sheet, on the chosen side, with the opening of its size.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import contract from "../../contract.json" with { type: "json" };
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const { gate: G, paper: P } = contract;
const SHEET = Math.max(...P.width_mm) / 2, UP = G.marker_top_mm + G.marker_mm / 2, DOWN = Math.max(...P.height_mm) - UP;   // from the marker's middle to the largest paper's edges

function outline(shape: string, size: string, side: string) {
  const [closed, ...v] = f.numbers("shape", [G.shapes.indexOf(shape), G.sizes.indexOf(size), 0, G.sides.indexOf(side)]);
  const at = Array.from({ length: v.length / 2 }, (_, i) => ({ x: v[2 * i], y: v[2 * i + 1] }));
  assert.ok(at.length >= 8, `${shape}: ${at.length} points`);
  const xs = at.map((p) => p.x), ys = at.map((p) => p.y);
  return { closed, at, left: Math.min(...xs), right: Math.max(...xs), top: Math.min(...ys), bottom: Math.max(...ys) };
}

test("a gate is as far from its sheet as the contract says, on its side, and level with the marker", () => {
  for (const shape of G.shapes) for (const size of G.sizes) {
    const l = outline(shape, size, "left"), r = outline(shape, size, "right"), clear = SHEET + G.clear_mm + G.tube_mm;
    assert.ok(Math.abs(l.right + clear) < 1 && Math.abs(r.left - clear) < 1, `${shape} ${size}: ${l.right} ${r.left}`);
    assert.ok(Math.abs(l.top + l.bottom) < 1 || shape === "arch", `${shape}: ${l.top} ${l.bottom}`);
    l.at.forEach((p, i) => assert.ok(Math.abs(p.y - r.at[i].y) < 0.01));
  }
});

test("a gate above or below is as far from its sheet too, and in the middle over the marker or under it", () => {
  for (const shape of G.shapes) for (const size of G.sizes) {
    const a = outline(shape, size, "above"), b = outline(shape, size, "below"), clear = G.clear_mm + G.tube_mm;
    assert.ok(Math.abs(a.bottom + UP + clear) < 1 && Math.abs(b.top - DOWN - clear) < 1, `${shape} ${size}: ${a.bottom} ${b.top}`);
    assert.ok(Math.abs(a.left + a.right) < 1, `${shape}: ${a.left} ${a.right}`);
    a.at.forEach((p, i) => assert.ok(Math.abs(p.x - b.at[i].x) < 0.01));
  }
});

test("the opening is the size's, inside the tube", () => {
  for (const shape of G.shapes) G.sizes.forEach((size, i) => {
    const o = outline(shape, size, "right"), open = G.openings_mm[i];
    assert.ok(Math.abs(o.bottom - o.top - 2 * G.tube_mm - open) < 1.5 || shape === "arch", `${shape} ${size}: ${o.bottom - o.top}`);
    const middle = shape === "arch" ? (Math.min(...o.at.map((p) => p.x)) + Math.max(...o.at.map((p) => p.x))) / 2 : (o.left + o.right) / 2;
    // the largest ball through the opening
    const segs = o.at.slice(o.closed ? 0 : 1).map((p, k) => [o.closed ? o.at[(k + o.at.length - 1) % o.at.length] : o.at[k], p]);
    const gap = Math.min(...segs.map(([a, b]) => { const dx = b.x - a.x, dy = b.y - a.y, t = Math.max(0, Math.min(1, ((middle - a.x) * dx - a.y * dy) / (dx * dx + dy * dy || 1)));
      return Math.hypot(a.x + t * dx - middle, a.y + t * dy); }));
    assert.ok(Math.abs(2 * (gap - G.tube_mm) - open) < 3, `${shape} ${size}: ${2 * (gap - G.tube_mm)}`);
  });
});

test("the opening's middle is the middle of its line, and its edge the tube's inner side", () => {
  for (const shape of G.shapes) for (const [i, size] of G.sizes.entries()) for (const side of G.sides) {
    const o = outline(shape, size, side), [x, y, half] = f.numbers("opening", [G.shapes.indexOf(shape), i, 0, G.sides.indexOf(side)]);
    assert.equal(half, G.openings_mm[i] / 2);
    assert.ok(Math.abs(x - (o.left + o.right) / 2) < 0.01, `${shape} ${size} ${side}: x ${x}`);
    assert.ok(Math.abs(y - (o.top + half + G.tube_mm)) < 0.01, `${shape} ${size} ${side}: y ${y}, top ${o.top}`);
  }
});

test("each name has its own outline: a circle is round, the others have their number of corners", () => {
  const corners = (shape: string) => {
    const { at, left, right, top, bottom } = outline(shape, "large", "left"), n = at.length;
    const far = at.map((p) => Math.hypot(p.x - (left + right) / 2, p.y - (top + bottom) / 2));
    return far.filter((d, i) => d > far[(i + n - 1) % n] + 0.1 && d > far[(i + 1) % n] + 0.1).length;
  };
  assert.deepEqual(["circle", "square", "hexagon", "octagon"].map(corners), [0, 4, 6, 8]);
});

test("only the arch is open, at its foot", () => {
  for (const shape of G.shapes) assert.equal(outline(shape, "small", "left").closed, shape === "arch" ? 0 : 1, shape);
  const { at, bottom } = outline("arch", "medium", "left");
  assert.ok([at[0], at.at(-1)!].every((p) => Math.abs(p.y - bottom) < 0.01));
  assert.ok(Math.abs(at[0].x - at.at(-1)!.x) > Math.abs(at[8].x - at.at(-9)!.x), "the feet stand wider than the arch");
});

test("no piece of a line is long: a wide lens bends straight lines", () => {
  for (const shape of G.shapes) { const { at } = outline(shape, "large", "left"); at.slice(1).forEach((p, i) => assert.ok(Math.hypot(p.x - at[i].x, p.y - at[i].y) < 80, shape)); }
});
