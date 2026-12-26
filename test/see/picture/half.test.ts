// half.c: a picture at half its size.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });

test("a pixel is the mean of two beside each other, rounded, of every second row", () => {
  assert.deepEqual(f.numbers("half", [4, 2, 4, 10, 21, 0, 255, 99, 99, 99, 99]), [16, 128]);
});

test("every row and column has its place, and an odd last one is left out", () => {
  const px = Array.from({ length: 5 * 5 }, (_, i) => 10 * Math.floor(i / 5 / 2) + 100 * Math.floor(i % 5 / 2));
  assert.deepEqual(f.numbers("half", [5, 5, 5, ...px]), [0, 100, 10, 110]);
});

test("rows can be further apart than they are wide", () => {
  assert.deepEqual(f.numbers("half", [2, 4, 3, 1, 3, 9, 9, 9, 9, 5, 7, 9, 9, 9, 9]), [2, 6]);
});
