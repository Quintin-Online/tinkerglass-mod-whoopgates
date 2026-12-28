// still.c: texts stand still on the picture, the room does not.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { near, Swing } from "../../support/flight.ts";

const { before, test } = hostC;
let s: Swing;
before(() => { s = new Swing(); });

/** there: in so many pictures, 0: in all. A text of 80 grey levels before a room that moves: what of it is taken to stand still, how much it counts, what is taken for still elsewhere, the way, and what two rows below the text is. */
const after = (pictures: number, moved: number, there = 0) => s.numbers("still", [pictures, moved, there]).map((x) => x || 0);        // no -0

test("at first nothing is taken to stand still, and everything counts", () => {
  assert.deepEqual(after(0, 1), [0, 1, 0, 0, 0]);
  assert.deepEqual(after(30, 1), [0, 1, 0, 30, 0], "nor after 30 cells of way");
});

test("once the picture has moved far enough the text is known, and hardly counts", () => {
  const [still, counts, elsewhere] = after(200, 1);
  assert.ok(still > 45, `the text: ${still}`);
  assert.ok(counts < 0.1, `counts ${counts}`);
  assert.ok(elsewhere < 6, `the room: ${elsewhere}`);
  const [half] = after(45, 1);
  assert.ok(half > 0 && half < still, `by and by: ${half}`);
});

test("a text is what is brighter than the seven by seven cells round it", () => {
  const [text, , , , below] = after(1000, 1), round = 80 * 5 / 49;                // its five cells of 80, in the mean of 49
  near([text, below], [80 - round, -round], 2);
});

test("the more of it there is, the less a cell counts: half at twelve grey levels", () => {
  for (const pictures of [35, 40, 50, 100]) {
    const [text, counts] = after(pictures, 1);
    near([counts], [1 / (1 + (text / 12) ** 2)], 1e-3, `${text} grey levels`);
  }
});

test("a text that is gone is forgotten: what counts is the last 150 cells of way", () => {
  const [text] = after(1000, 1), [later] = after(1150, 1, 1000);
  near([later / text], [Math.exp(-1)], 0.05);
});

test("a camera that stands teaches nothing", () => {
  assert.deepEqual(after(1000, 0.04), [0, 1, 0, 0, 0]);
});

test("a picture that moved far counts as one that moved a cell and a half", () => {
  assert.equal(after(10, 20)[3], 15);
});
