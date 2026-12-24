// fit.c: the best numbers for measurements.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { Flight, near } from "../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-fit-");
let f: Flight;
before(() => { f = new Flight(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("the best line through points, how far it is off, and how sure it is", () => {
  near(f.numbers("line", [0, 1, 1, 3, 2, 5, 3, 7]).slice(0, 3), [1, 2, 0], 1e-5);
  const [a, b, rms, da, db] = f.numbers("line", [0, 1.1, 1, 2.9, 2, 4.9, 3, 7.1]);
  near([a, b], [1, 2], 1e-4);
  near([rms], [0.1], 1e-5);
  // textbook: s^2 = 0.04 / (4 - 2), variances s^2 (sum x^2 = 14) / 20 and s^2 4 / 20
  near([da, db], [Math.sqrt(0.02 * 14 / 20), Math.sqrt(0.02 * 4 / 20)], 1e-4);
});

test("numbers the measurements do not tell are refused", () => assert.deepEqual(f.ask(["line", [1, 1, 1, 1, 1, 1, 1, 1]]), ["none"]));

test("errors one number has no part in, errors without a value, and no memory: none", () => {
  assert.deepEqual(f.ask(["line", [0, 1, 0, 1, 0, 1, 0, 1]], ["line", [0, NaN, 1, 1, 2, 2, 3, 3]]), ["none", "none"]);
  assert.deepEqual(f.ask({ FAULT_ALLOC: "1" }, ["line", [0, 1, 1, 3, 2, 5, 3, 7]]), ["none"]);
});
