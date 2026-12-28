// small.c: the few numbers of a picture that a turn is measured from.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { near, Swing } from "../../support/flight.ts";

const { before, test } = hostC;
let s: Swing;
before(() => { s = new Swing(); });

test("ninety means beside each other, in rows as far apart as a mean is wide", () => {
  assert.deepEqual(s.ask(["step", [1440, 1080]], ["step", [1920, 1080]], ["step", [1280, 720]], ["step", [720, 576]]), ["16 66", "21 51", "14 51", "8 66"]);
  assert.deepEqual(s.ask(["step", [89, 60]]), ["0 0"], "too narrow");
});

test("each is the mean of its pixels, in a picture whose rows are further apart than they are wide too", () => {
  // a pixel is a hundredth of its column and a tenth of its row: columns 0 to 15 and 1424 to 1439, rows 8 and 1048
  for (const stride of [1440, 1500]) assert.deepEqual(s.numbers("small", [1440, 1080, stride]).slice(0, 4), [0, 14, 104, 118]);
  // columns 0 to 20 and 1869 to 1889, rows 10 and 1060; 1869 to 1889 are 18
  assert.deepEqual(s.numbers("small", [1920, 1080, 1920]).slice(0, 4), [1, 19, 106, 124]);
});

test("a mean is rounded", () => {
  assert.equal(s.numbers("small", [720, 576, 720, 12])[4], 1, "columns 96 to 103: four times 0 and four times 1");
});
