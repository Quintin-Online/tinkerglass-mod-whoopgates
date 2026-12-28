// heading.c: a few words near the upper edge of the picture.
import assert from "node:assert/strict";
import { hostC } from "../../../../../../host/testing.ts";
import { Flight } from "../../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const PLAIN = 0, GOOD = 1, W = 1920, H = 1080, PICTURE = [240, 0, 1680, 1080];
function drawn(tone: number, label: string, value = "", picture = PICTURE) {
  const [x0, y0, x1, y1, white, green] = f.ask(["heading", [tone, W, H, ...picture], label, value])[0].split(" ").map(Number);
  return { x0, y0, x1, y1, white, green, middle: (x0 + x1 + 1) / 2 };
}

test("the words are in the middle of the picture, above its middle, and all of the longest are in a 4:3 picture", () => {
  const is = drawn(PLAIN, "LEARNING TRACK");
  assert.ok(Math.abs(is.middle - 960) <= 6, `${is.middle}`);
  assert.ok(is.x0 > 240 + 100 && is.x1 < 1680 - 100, `${is.x0} ${is.x1}`);
  assert.ok(is.y0 > 150 && is.y1 < 270, `${is.y0} ${is.y1}`);
  const lower = drawn(PLAIN, "LEARNING TRACK", "", [300, 100, 1700, 1000]);
  assert.deepEqual([lower.y0 - is.y0, lower.y1 - is.y1], [100, 100]);
  assert.ok(Math.abs(lower.middle - 1000) <= 6, `${lower.middle}`);
});

test("what is good is green, and what belongs to it is below in white, smaller", () => {
  const plain = drawn(PLAIN, "TRACK READY"), good = drawn(GOOD, "TRACK READY"), both = drawn(GOOD, "TRACK READY", "3 GATES");
  assert.ok(plain.white > 1000 && plain.green === 0, JSON.stringify(plain));
  assert.ok(good.green > 1000 && good.white === 0, JSON.stringify(good));
  assert.ok(both.green === good.green && both.white > 300, JSON.stringify(both));
  assert.deepEqual([both.x0, both.y0, both.x1], [good.x0, good.y0, good.x1]);
  assert.ok(both.y1 > good.y1 + 40 && both.y1 < 340, `${both.y1}`);
});

test("nothing is drawn beside the picture", () => {
  const is = drawn(GOOD, "TRACK READY", "3 GATES", [900, 0, 1000, 1080]);
  assert.ok(is.green > 100 && is.x0 >= 900 && is.x1 < 1000, JSON.stringify(is));
});
