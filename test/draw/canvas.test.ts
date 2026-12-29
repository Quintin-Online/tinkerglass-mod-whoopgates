// canvas.c: what is wiped for the next picture, and what is kept.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
/** A canvas of three tiles each way, the last ones of 8 pixels, all drawn on: each tile's mark and pixels once those in the box are kept, after a wipe, and when the middle was drawn on and what was kept has left. */
function kept(box: number[], mark: number) {
  const tiles = f.ask(["kept", [...box, mark]])[0].trim().split(" ");
  return [tiles.slice(0, 9), tiles.slice(9, 18), tiles.slice(18)].map((t) => t.join(" "));
}

test("what is kept stays when the canvas is wiped, and leaves alone", () => {
  assert.deepEqual(kept([0, 0, 16, 32], 7), [
    "7:256 1:256 1:128 7:256 1:256 1:128 1:128 1:128 1:64",
    "7:256 0:0 0:0 7:256 0:0 0:0 0:0 0:0 0:0",
    "0:0 0:0 0:0 0:0 1:256 0:0 0:0 0:0 0:0"]);
});

test("a tile is kept whole when the box has a part of it, and the box can go past the canvas", () => {
  assert.equal(kept([31, 17, 33, 18], 2)[1], "0:0 0:0 0:0 0:0 2:256 2:128 0:0 0:0 0:0");
  assert.equal(kept([-20, -20, 1, 999], 2)[1], "2:256 0:0 0:0 2:256 0:0 0:0 2:128 0:0 0:0");
  assert.equal(kept([39, 39, 999, 999], 2)[1], "0:0 0:0 0:0 0:0 0:0 0:0 0:0 0:0 2:64");
});

test("with the mark of what is drawn nothing is kept", () => assert.equal(kept([0, 0, 40, 40], 1)[1], Array(9).fill("0:0").join(" ")));

/** A canvas of 40 x 40, all drawn on, the tiles in one box kept, once another box is cut out: each fourth pixel, how many are left, and the tiles' marks. */
function cut(box: number[], keep = [0, 0, 0, 0]) {
  const [rows, left, tiles] = f.ask(["cut", [...keep, ...box]])[0].split(" ");
  return { rows: rows.split("/").slice(0, -1), left: Number(left), tiles };
}

test("cut out, just that box is empty, wherever it begins and ends", () => {
  const is = cut([8, 4, 28, 36]);
  assert.deepEqual(is.rows, ["##########", ...Array(8).fill("##.....###"), "##########"]);
  assert.equal(is.left, 1600 - 20 * 32);
  assert.deepEqual([[7, 5, 8, 6], [15, 15, 17, 17], [0, 0, 40, 40], [16, 16, 32, 32]].map((b) => cut(b).left), [1599, 1596, 0, 1600 - 256]);
});

test("a box can go past the canvas, or have nothing in it", () => {
  assert.deepEqual([[-20, -20, 4, 999], [36, 30, 999, 999], [-9, -9, 0, 0], [40, 0, 60, 40], [0, 0, 0, 0], [20, 20, 10, 10]].map((b) => cut(b).left), [1600 - 160, 1600 - 40, 1600, 1600, 1600, 1600]);
});

test("what is kept is not cut out, and what was is still to be shown as empty", () => {
  const is = cut([0, 0, 40, 40], [0, 0, 16, 16]);
  assert.equal(is.left, 256);
  assert.equal(is.tiles, "211111111");
});
