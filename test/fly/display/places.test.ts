// places.c: where each thing told of a race stands on the panel.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 1920, H = 1080, BAR = 240;            // beside a 4:3 picture
const LEFT = "LAP,4,0,TIME,14.2,0,NEXT,1,0", RIGHT = "LAST,15.70,0,BEST,15.70,0,BEST 3,69.19,0";
function look(left: string, right: string, w = W) {
  const v = f.numbers("places", [w, H], left, right), side = ([n, red, green, x0, y0, x1, y1]: number[]) => ({ n, red, green, x0, y0, x1, y1 });
  return { left: side(v.slice(0, 7)), right: side(v.slice(7)) };
}

test("all is in the black bars beside a 4:3 picture, also the longest times and words", () => {
  for (const [left, right] of [[LEFT, RIGHT], ["LAP,128,0,TIME,1:02.3,0,MISSED,12,2", "LAST,~1:02.8,0,BEST,1:02.84,0,BEST 3,03:12.8,0"], ["LEARNING,12,0", ""], ["NO TRACK,,0", ""]]) {
    const got = look(left, right);
    assert.ok(got.left.n > 100 && got.left.x0 >= 10 && got.left.x1 < BAR, `${left}: ${got.left.x0} to ${got.left.x1}`);
    if (right) assert.ok(got.right.n > 100 && got.right.x0 >= W - BAR && got.right.x1 < W, `${right}: ${got.right.x0} to ${got.right.x1}`);
  }
});

test("the longest time is whole, also when it reaches over the bar", () => {
  const at = (value: string) => look("", `,,0,,,0,BEST 3,${value},0`).right, long = at("99:59.99"), nines = at("9:59.99");
  assert.ok(long.x1 < W && long.x0 < nines.x0 && long.x0 > W - BAR - 20, `${long.x0} to ${long.x1}`);
  assert.ok(long.n - nines.n > 300, "all its digits are there");
});

test("each thing stands in its order, its value below its label", () => {
  const top = (left: string, right: string) => { const got = look(left, right); return left ? got.left : got.right; };
  const [lap, time, next] = ["LAP,4,0", ",,0,TIME,4,0", ",,0,,,0,NEXT,4,0"].map((l) => top(l, "")), [last, best, best3] = ["LAST,4,0", ",,0,BEST,4,0", ",,0,,,0,BEST 3,4,0"].map((r) => top("", r));
  assert.ok(lap.y0 < time.y0 && time.y0 < next.y0 && last.y0 < best.y0 && best.y0 < best3.y0);
  const label = top("LAP,,0", ""), both = top("LAP,8,0", "");
  assert.ok(both.y1 - label.y1 >= 48 && both.y1 - label.y1 <= 56, `${label.y1} ${both.y1}`);
});

test("it leaves the rest of the bars to the drone's texts and the recording's time", () => {
  const { left, right } = look(LEFT, RIGHT);
  assert.ok(left.y0 >= 10 && left.y1 > 200 && left.y1 < 340 && right.y1 > 200 && right.y1 < 340, `${left.y1} ${right.y1}`);
});

test("the usual places are below each other, and what has no label is left out", () => {
  const rows = [LEFT.split(",").slice(0, 3), LEFT.split(",").slice(0, 6), LEFT.split(",")].map((r) => look(r.join(), "").left.y1);
  assert.equal(rows[1] - rows[0], rows[2] - rows[1]);
  assert.ok(rows[1] - rows[0] > 80);
  assert.equal(look("", "").left.n + look("", "").right.n, 0);
});

test("a good value is green, a missed gate red with its label", () => {
  const plain = look(LEFT, RIGHT), told = look("LAP,4,0,TIME,14.2,0,MISSED,1,2", "LAST,13.82,1,BEST,13.82,0");
  assert.deepEqual([plain.left.red, plain.left.green, plain.right.red, plain.right.green], [0, 0, 0, 0]);
  assert.ok(told.right.green > 100 && told.right.red === 0 && told.left.red > look("LAP,4,0,TIME,14.2,0,MISSED,,2", "").left.red + 50 && told.left.green === 0, JSON.stringify(told));
});

test("on a narrower panel it keeps to the edges", () => {
  const { left, right } = look(LEFT, RIGHT, 1600);
  assert.ok(left.n > 100 && left.x1 < BAR && right.n > 100 && right.x0 >= 1600 - BAR && right.x1 < 1600);
});
