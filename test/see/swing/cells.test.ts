// cells.c: where the cells of a picture look to.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { near, Swing } from "../../support/flight.ts";

const { before, test } = hostC;
let s: Swing;
before(() => { s = new Swing(); });

const LENS = [700, 700, 720, 540, 0.05, -0.03], ALL = 45 * 33;

test("each cell's ray leads back to it, and a small turn moves it as it says", () => {
  const [beside, otherwise, none] = s.numbers("cells", [...LENS, 0.002]);
  assert.ok(beside < 0.02 && otherwise < 0.02, `${beside} and ${otherwise} cells off`);
  assert.equal(none, 0);
});

test("cells where a lens sees nothing have no ray, and the others are right", () => {
  const [beside, otherwise, none] = s.numbers("cells", [200, 200, 720, 540, -0.2, 0, 0.002]);
  assert.ok(none > ALL / 2 && none < ALL, `${none} of ${ALL}`);
  assert.ok(beside < 0.1 && otherwise < 0.1, `${beside} and ${otherwise} cells off`);
});

test("four cells become one, their mean", () => {
  near(s.numbers("coarser", [4, 2, 2, 1, 2, 10, 10, 3, 4, 10, 10, 0, 0, 7, 9, 0, 0, 5, 7]), [2.5, 10, 0, 7], 1e-6);
});

test("an odd last column and row are left out", () => {
  near(s.numbers("coarser", [3, 1, 1, 1, 2, 99, 3, 4, 99, 99, 99, 99]), [2.5], 1e-6);
});
