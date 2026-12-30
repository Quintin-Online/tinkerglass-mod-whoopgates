// text.c: words over the video.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 600, H = 100, GREEN = 0x46eb64, WHITE = 0xffffff;
function look(text: string, { x = 20, high = 40, rgb = WHITE, style = 1 } = {}) {
  const [width, coloured, n, untold, x0, y0, x1, y1] = f.numbers("text", [W, H, x, 80, high, rgb, style], text);
  return { width, coloured, n, untold, x0, y0, x1, y1 };
}

test("a text begins at its left edge and is as wide as its characters", () => {
  const one = look("8"), three = look("888"), time = look("12.84");
  assert.equal(three.width, 3 * one.width);
  assert.ok(time.width < 5 * one.width && time.width > 4 * one.width);
  for (const got of [one, three, time]) assert.ok(got.x0 >= 20 && got.x0 < 32 && got.x1 < 20 + got.width && got.x1 > 20 + got.width - 10, JSON.stringify(got));
  assert.deepEqual([three.untold, three.n], [0, 3 * one.n]);
});

test("a blank has a width and nothing on it, and what has no drawing has neither", () => {
  assert.deepEqual([look("8 8").n, look("8%8").n, look("8%8").width], [2 * look("8").n, 2 * look("8").n, look("88").width]);
  assert.ok(look("8 8").width > look("88").width + 5 && look(" ").width < 0.6 * look("8").width);
  assert.deepEqual([look("").n, look("").width], [0, 0]);
});

test("a text has its colour, and a dark edge", () => {
  const got = look("BEST", { rgb: GREEN });
  assert.ok(got.coloured > 0.1 * got.n && got.coloured < 0.9 * got.n, JSON.stringify(got));
});

test("every character of what is told over and beside the picture has a drawing", () => {
  const told = "LEARNING TRACK TRACK READY 64 GATES GAME OVER FLY GATE 1 TO RESTART GO TIME UP FINISH TIME ATTACK CHASE NEW RECORD NEW BEST LAP LAST BEST 3 RECORD NEXT MISSED FLY THEN RACE TOTAL 1:02.35";
  for (const what of new Set(told.replaceAll(" ", ""))) assert.ok(look(what).n > 0, what);
});
