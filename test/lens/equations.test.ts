// equations.c: as many equations as unknowns.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { near, Swing } from "../support/flight.ts";

const { before, test } = hostC;
let s: Swing;
before(() => { s = new Swing(); });

test("three equations are solved", () => {
  // 1, 2 and 3 put in by hand
  near(s.numbers("equations", [3, 4, 1, 2, 1, 3, 0, 2, 0, 5, 12, 7, 17]), [1, 2, 3], 1e-8);
  near(s.numbers("equations", [1, 4, 2]), [0.5], 1e-8, "and one");
});

test("nor do two that are the same but for rounding, however large their numbers", () => {
  for (const large of [1e-6, 1, 1e6]) assert.deepEqual(s.ask(["equations", [2, large, large, large, large * (1 + 1e-13), 1, 1]]), ["none"], String(large));
  near(s.numbers("equations", [2, 1e-6, 0, 0, 1e6, 1e-6, 1e6]), [1, 1], 1e-8, "small beside large is no reason");
});

test("the same equation twice does not tell, nor does one without its number", () => {
  assert.deepEqual(s.ask(["equations", [2, 1, 2, 2, 4, 3, 6]]), ["none"]);
  assert.deepEqual(s.ask(["equations", [2, 1, 0, 0, 0, 1, 1]]), ["none"]);
});
