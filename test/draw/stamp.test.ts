// stamp.c: a drawing that was made before, put over what is on a canvas.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 100, H = 80, BOX = [5, 6, 30, 26], RGB = 0x262c3c;
/** A canvas's pixels, alpha and colour, after a drawing of 40 x 50 with a box in it was put on it at x, y. */
function look(x: number, y: number, { under = "0", alpha = 0.8, box = BOX, white = [] as number[] } = {}) {
  const [untold, px] = f.ask(["stamp", [W, H, x, y, 40, 50, ...box, RGB, alpha, +!!white.length, ...white], under])[0].split(" ");
  const at = (x: number, y: number) => px.slice((y * W + x) * 8, (y * W + x + 1) * 8), other = [];
  for (let i = 0; i < W * H; i++) if (at(i % W, Math.floor(i / W)) !== under.padStart(8, "0")) other.push([i % W, Math.floor(i / W)]);
  return { untold: Number(untold), at, n: other.length, x: other.map((p) => p[0]), y: other.map((p) => p[1]) };
}
const range = (v: number[]) => [Math.min(...v), Math.max(...v)];

test("it comes where it is put, as it was drawn, and nothing beside it", () => {
  const got = look(20, 10);
  assert.deepEqual([range(got.x), range(got.y), got.n, got.untold], [[25, 49], [16, 35], 25 * 20, 0]);
  assert.equal(got.at(25, 16), "cc262c3c");
});

test("what was there shines through, and stays where nothing is drawn", () => {
  const got = look(20, 10, { under: "ffffffff" }), [a, r, g, b] = got.at(30, 20).match(/../g)!.map((h) => parseInt(h, 16));
  assert.equal(got.n, 25 * 20);
  assert.equal(a, 255);
  for (const [is, own] of [[r, 0x26], [g, 0x2c], [b, 0x3c]]) assert.ok(Math.abs(is - (0.8 * own + 0.2 * 255)) <= 2, `${is}`);
});

test("a single pixel that was there shines through too, wherever in a row it is", () => {
  const box = [0, 0, 40, 50], usual = look(20, 10, { box }).at(30, 20);
  for (const x of [20, 21, 40, 58, 59]) {
    const got = look(20, 10, { box, white: [x, 30] });
    assert.equal(got.at(x, 30).slice(0, 2), "ff", `${x}`);
    assert.deepEqual([got.at(x === 20 ? 21 : 20, 30), got.at(x, 29)], [usual, usual], `${x}`);
  }
});

test("what of it is beside the canvas is left out", () => {
  for (const [x, y, wide, high] of [[-15, 10, [0, 14], [16, 35]], [80, 10, [85, 99], [16, 35]], [20, -16, [25, 49], [0, 9]], [20, 64, [25, 49], [70, 79]]] as [number, number, number[], number[]][]) {
    const got = look(x, y);
    assert.deepEqual([range(got.x), range(got.y), got.untold], [wide, high, 0], `${x},${y}`);
    assert.equal(got.n, (wide[1] - wide[0] + 1) * (high[1] - high[0] + 1));
    assert.equal(look(x, y, { under: "ffffffff" }).n, got.n, `${x},${y}`);
  }
  for (const [x, y] of [[-40, 10], [100, 10], [20, -50], [20, 80]]) assert.equal(look(x, y).n, 0, `${x},${y}`);
  const all = look(80, 10, { box: [0, 0, 40, 50], under: "ffffffff" });
  assert.deepEqual([range(all.x), range(all.y), all.n], [[80, 99], [10, 59], 20 * 50]);
});
