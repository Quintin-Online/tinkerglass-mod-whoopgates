// places.c and looks.c: where each thing told of a race stands on the panel, and how it looks.
import assert from "node:assert/strict";
import { hostC } from "../../../../../../host/testing.ts";
import { Flight } from "../../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 1920, H = 1080, BAR = 240;            // beside a 4:3 picture
const LEFT = "LAP,4,0,TIME,14.20,0,NEXT,1,0", RIGHT = "LAST,15.70,0,BEST,15.70,1,BEST 3,69.19,0";
const side = ([n, red, green, white, x0, y0, x1, y1, look]: number[]) => ({ n, red, green, white, box: [x0, y0, x1, y1], look });
const read = (said: string) => { const v = said.split(" ").map(Number); return { left: side(v.slice(0, 9)), right: side(v.slice(9)) }; };
function look(left: string, right: string, w = W) { return read(f.ask(["places", [w, H], left, right])[0]); }
/** What is told one after another, on a canvas that is empty each time; "mark": a red pixel in each box as it is kept. */
function after(...told: ([string, string] | "mark")[]) {
  return f.ask(...told.map((t) => t === "mark" ? ["places_mark"] as [string] : ["places", [W, H], ...t] as [string, number[], string, string])).filter((s) => s).map(read);
}

test("the lap and the times are in a box each, in the black bars beside a 4:3 picture", () => {
  const { left, right } = look(LEFT, RIGHT);
  assert.deepEqual([left.box, right.box], [[10, 30, 229, 205], [W - 230, 30, W - 11, 205]]);
  assert.ok(left.white > 300 && right.white > 300);
  assert.ok(left.box[2] < BAR && right.box[0] >= W - BAR);
});

test("also the longest times and words stay in it", () => {
  for (const [left, right] of [["LAP,128,0,TIME,1:02.35,0,MISSED,12,2", "LAST,1:02.84,0,BEST,1:02.84,1,BEST 3,3:12.80,0"], ["LAP,1000,0,TIME,99:59.99,0,NEXT,81,0", "LAST,99:59.99,0,BEST,99:59.99,1,BEST 3,99:59.99,0"]]) {
    const got = look(left, right), usual = look(LEFT, RIGHT);
    assert.deepEqual([got.left.box, got.right.box], [usual.left.box, usual.right.box], left);
  }
});

test("a time that is too long for its place is written smaller, not cut off", () => {
  const white = (time: string) => look(`LAP,,0,TIME,${time},0`, "").left.white, long = white("99:59.99"), fits = white("59.99");
  assert.ok(long > 0.4 * fits && long < fits, `${long} ${fits}`);
});

test("a track of very many gates is told whole", () => assert.notEqual(look("LEARNING,1000,0", "").left.look, look("LEARNING,1001,0", "").left.look));

test("the lap's time is the largest", () => {
  const white = (what: string) => look(what, "").left.white;
  assert.ok(white("LAP,,0,TIME,8,0") > 3 * look("", "LAST,8,0").right.white);
});

test("a box is as high as what is in it, and without anything there is none", () => {
  const high = (left: string, right: string) => { const got = look(left, right); return [got.left, got.right].map(({ n, box }) => n && box[3] - box[1] + 1); };
  assert.deepEqual(high("LEARNING,2,0", ""), [44, 0]);
  assert.deepEqual(high("NO TRACK,,0", ""), [44, 0]);
  assert.deepEqual(high("FINISH,,0,TIME,36.50,0", ""), [126, 0]);
  assert.deepEqual(high(LEFT, ""), [176, 0]);
  assert.deepEqual(high(LEFT, "LAST,15.70,0,BEST,15.70,1"), [176, 126]);
  assert.deepEqual(high("", ""), [0, 0]);
});

test("the best time is green, a missed gate red with its label", () => {
  const plain = look(LEFT, "LAST,15.70,0"), told = look("LAP,4,0,TIME,14.20,0,MISSED,1,2", RIGHT);
  assert.deepEqual([plain.left.red, plain.left.green, plain.right.red, plain.right.green], [0, 0, 0, 0]);
  assert.ok(told.right.green > 100 && told.right.red === 0 && told.left.red > look("LAP,4,0,TIME,14.20,0,MISSED,,2", "").left.red + 50 && told.left.green === 0, JSON.stringify(told));
});

test("only the running time is drawn anew while nothing else changes", () => {
  const time = (t: string) => LEFT.replace("14.20", t), [before, ran, lap, times] = [time("14.20"), time("14.36"), LEFT.replace("LAP,4", "LAP,5"), RIGHT.replace("LAST,15.70", "LAST,14.40")];
  const red = (...then: [string, string]) => { const got = after([before, RIGHT], "mark", then).at(-1)!; return [got.left.red, got.right.red]; };
  assert.deepEqual(red(ran, RIGHT), [1, 1]);
  assert.deepEqual(red(lap, RIGHT), [0, 0]);
  assert.deepEqual(red(before, times), [0, 0]);
});

test("what was told before leaves no trace", () => {
  const told: [string, string][] = [["LEARNING,2,0", ""], [LEFT, ""], [LEFT.replace("14.20", "15.70"), RIGHT], ["LAP,5,0,TIME,0.10,0,MISSED,2,2", RIGHT.replace("15.70,0", "15.70,1")], ["LAP,5,0,TIME,0.10,0,MISSED,2,2", RIGHT], ["LAP,5,0,TIME,0.10,0,MISSED,2,2", RIGHT.replace("69.19", "68.20")], ["LAP,5,0,TIME,2.10,0,NEXT,2,0", RIGHT], ["FINISH,,0,TIME,1:44.40,0", RIGHT], ["LEARNING,0,0", ""], ["", ""]];
  assert.deepEqual(after(...told), told.map(([left, right]) => look(left, right)));
});

test("over a gate's glow, which tints only the letters' soft edges, they are written as clearly", () => {
  const over = read(f.ask(["places", [W, H], LEFT, RIGHT, "ff0040ff"])[0]), alone = look(LEFT, RIGHT);
  for (const side of ["left", "right"] as const) assert.ok(alone[side].white > 300 && Math.abs(over[side].white - alone[side].white) <= 0.05 * alone[side].white, `${side}: ${alone[side].white}, over a glow ${over[side].white}`);
});

test("on a narrower panel the boxes keep to the edges", () => {
  const { left, right } = look(LEFT, RIGHT, 1600);
  assert.deepEqual([left.box, right.box], [[10, 30, 229, 205], [1370, 30, 1589, 205]]);
});
