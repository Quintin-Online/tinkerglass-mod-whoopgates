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
