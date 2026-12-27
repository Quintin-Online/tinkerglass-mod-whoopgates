// box.c: a filled box with round corners over the video.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 100, H = 80;
/** A box's pixels, alpha and colour, on a canvas that is of one colour before. */
function look(box: number[], { round = 10, rgb = 0x262c3c, alpha = 0.8, under = "0" } = {}) {
  const [untold, px] = f.ask(["box", [W, H, ...box, round, rgb, alpha], under])[0].split(" ");
  return { untold: Number(untold), at: (x: number, y: number) => px.slice((y * W + x) * 8, (y * W + x + 1) * 8) };
}

test("it is filled up to its sides, and nothing beyond", () => {
  const got = look([10, 20, 60, 70]);
  for (const [x, y] of [[35, 45], [35, 20], [35, 69], [10, 45], [59, 45]]) assert.equal(got.at(x, y), "cc262c3c", `${x},${y}`);
  for (const [x, y] of [[35, 19], [35, 70], [9, 45], [60, 45]]) assert.equal(got.at(x, y), "00000000", `${x},${y}`);
  assert.equal(got.untold, 0);
});

test("its corners are round and soft, each the same, or square when they are not to be", () => {
  const got = look([10, 20, 60, 70]), corner = (x: number, y: number) => [[10 + x, 20 + y], [59 - x, 20 + y], [10 + x, 69 - y], [59 - x, 69 - y]].map(([a, b]) => got.at(a, b));
  assert.deepEqual(corner(0, 0), Array(4).fill("00000000"));
  assert.deepEqual(corner(4, 4), Array(4).fill("cc262c3c"));
  const soft = corner(1, 5);
  assert.ok(new Set(soft).size === 1 && parseInt(soft[0].slice(0, 2), 16) > 0 && parseInt(soft[0].slice(0, 2), 16) < 0xcc, soft.join());
  assert.equal(look([10, 20, 60, 70], { round: 0 }).at(10, 20), "cc262c3c");
});

test("what was there shines through", () => {
  const [a, r, g, b] = look([10, 20, 60, 70], { under: "ffffffff" }).at(35, 45).match(/../g)!.map((h) => parseInt(h, 16));
  assert.equal(a, 255);
  for (const [got, own] of [[r, 0x26], [g, 0x2c], [b, 0x3c]]) assert.ok(Math.abs(got - (0.8 * own + 0.2 * 255)) <= 2, `${got}`);
});

test("only what is on the canvas is drawn", () => {
  const got = look([-20, -20, 200, 200]);
  assert.deepEqual([got.at(0, 0), got.at(W - 1, H - 1), got.untold], ["cc262c3c", "cc262c3c", 0]);
  assert.equal(look([120, 10, 140, 20]).at(99, 15), "00000000");
});
