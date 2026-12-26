// half.c: a picture at half its size.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });

test("a pixel is the mean of four, rounded", () => {
  assert.deepEqual(f.numbers("half", [4, 2, 10, 20, 0, 255, 30, 40, 1, 255]), [25, 128]);
});

test("every row and column has its place, and an odd last one is left out", () => {
  const px = Array.from({ length: 5 * 5 }, (_, i) => 10 * Math.floor(i / 5 / 2) + 100 * Math.floor(i % 5 / 2));
  assert.deepEqual(f.numbers("half", [5, 5, ...px]), [0, 100, 10, 110]);
});
