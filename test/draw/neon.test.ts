// neon.c: a tube with a light core in its colour and a glow round it.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 200, H = 100, BLUE = 0x1e6eff;
function draw(beads: number[], tell: number[][] = [], closed = false) {
  const [lit, untold, left, ...px] = f.ask(["neon", [W, H, closed ? 1 : 0, BLUE], beads, tell.flat()])[0].split(" ");
  assert.deepEqual([untold, left], ["0", "0"], "every lit pixel is in a marked tile, and a wipe leaves none");
  return { lit: Number(lit), px: px.map((s) => { const v = parseInt(s, 16); return { a: v >>> 24, r: v >> 16 & 255, g: v >> 8 & 255, b: v & 255 }; }) };
}
const LINE = [50, 50, 5, 150, 50, 5];

test("the middle is light, the edge in the colour, both solid; then a glow that fades out", () => {
  const { px: [mid, edge, near, far, none] } = draw(LINE, [[100, 50], [100, 54], [100, 57], [100, 64], [100, 75]]);
  assert.ok(mid.a === 255 && mid.r > 0x60 && mid.b === 255, JSON.stringify(mid));
  assert.ok(edge.a > 230 && edge.r < mid.r, JSON.stringify(edge));
  assert.ok(near.a > far.a && near.a < 230 && far.a > 0 && none.a === 0, JSON.stringify([near, far, none]));
  assert.ok(Math.abs(near.r - 0x1e) < 3 && Math.abs(near.g - 0x6e) < 3 && near.b > 252, JSON.stringify(near));
});

test("the glow goes on until it is too weak to be seen, and no further", () => {
  const at = (radii: number) => [100, 50 + Math.round(10 * radii)], { px } = draw([20, 50, 10, 180, 50, 10], [at(3.4), at(3.5), at(3.7)]);
  assert.ok(px[0].a >= 1 && px[1].a >= 1 && px[2].a === 0, JSON.stringify(px));
});

test("free ends are round", () => {
  const { px: [end, corner] } = draw(LINE, [[146, 50], [169, 69]]);
  assert.ok(end.a === 255 && corner.a === 0);
});

test("a tube nearer at one end is thicker there", () => {
  const { px: [thin, thick] } = draw([50, 50, 2, 150, 50, 8], [[52, 56], [148, 56]]);
  assert.ok(thin.a < 200 && thick.a > 230, JSON.stringify([thin, thick]));
});

test("a bend has no gap: outside it the glow goes on", () => {
  for (const [x, y] of [[100, 50], [150, 90]]) {
    const { px } = draw([40, 50, 6, 100, 50, 6, x, y + (y === 50 ? 40 : 0), 6], [[104, 46], [108, 42], [112, 38]]);
    assert.ok(px[0].a > 230 && px[1].a > 20 && px[2].a > 0, JSON.stringify(px));
  }
});

test("a closed tube comes back to its first point", () => {
  const triangle = [60, 80, 4, 140, 80, 4, 100, 20, 4];
  assert.equal(draw(triangle, [[80, 50]], true).px[0].a, 255);
  assert.ok(draw(triangle, [[80, 50]]).px[0].a < 255);
});

test("what is off the picture is left out, and one point is a dot", () => {
  for (const line of [[-40, 50, 5, 20, 50, 5], [190, 95, 9, 260, 140, 9], [30, -10, 5, 30, 120, 5]]) assert.ok(draw(line).lit > 0);
  assert.equal(draw([-500, -500, 5, -400, -400, 5]).lit, 0);
  assert.equal(draw([90, 50, 5, 90, 50, 5], [[90, 50]]).px[0].a, 255);
});

test("tiles beside each other in a row are one part, those of either list, and none goes on into the next row", () => {
  // 5 x 2 tiles of 16 pixels, the last column and row cut short
  assert.deepEqual(f.numbers("runs", [70, 20, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0]), [0, 0, 48, 16, 64, 0, 70, 16, 0, 16, 16, 20]);
  assert.equal(f.ask(["runs", [32, 16, 0, 0, 0, 0]])[0], "");
});
