// trail.c: the drone's last places, the latest first.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const KEPT = 64;                                // WG_TRAIL
const after = (n: number, ...back: number[]) =>
  f.ask(["trail_begin"], ...Array.from({ length: n }, (_, i) => ["sight", [i * 10, i, -i, -1000 - i]] as [string, number[]]), ...back.map((b) => ["back", [b]] as [string, number[]])).slice(1 + n);

test("the last place comes first, and there is none before the first", () => {
  assert.deepEqual(after(0, 0), ["none"]);
  assert.deepEqual(after(3, 0, 2, 3, -1), ["20 2 -2 -1002", "0 0 0 -1000", "none", "none"]);
});

test("the oldest places make room for new ones", () => {
  assert.deepEqual(after(KEPT + 5, 0, KEPT - 1, KEPT), [`${(KEPT + 4) * 10} ${KEPT + 4} ${-KEPT - 4} ${-1004 - KEPT}`, "50 5 -5 -1005", "none"]);
});
