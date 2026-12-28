// countdown.c: 3, 2, 1, GO over the picture.
import assert from "node:assert/strict";
import { hostC } from "../../../../../../host/testing.ts";
import { Flight } from "../../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 1920, H = 1080, PICTURE = [240, 0, 1680, 1080];
function drawn(calls: number, picture = PICTURE) {
  const [x0, y0, x1, y1, white, green] = f.ask(["countdown", [calls, W, H, ...picture]])[0].split(" ").map(Number);
  return { x0, y0, x1, y1, white, green, middle: [(x0 + x1 + 1) / 2, (y0 + y1 + 1) / 2] };
}
const near = (a: number[], b: number[], off: number) => a.every((v, i) => Math.abs(v - b[i]) <= off);

test("each stands in the middle of the picture, as high as the largest number above a gate", () => {
  for (const calls of [3, 2, 1, 4]) {
    const is = drawn(calls);
    assert.ok(near(is.middle, [960, 540], 6), `${calls}: ${is.middle}`);
  }
  const one = drawn(1), edges = 2 * 0.05 * 106;
  assert.ok(Math.abs(one.y1 - one.y0 + 1 - (106 + edges)) <= 1.5, `${one.y0} ${one.y1}: 106 high and its edge`);
  const beside = drawn(3, [300, 100, 900, 700]);
  assert.ok(near(beside.middle, [600, 400], 6), `${beside.middle}`);
});

test("the numbers are white, and GO is green and wider", () => {
  for (const calls of [3, 2, 1]) { const is = drawn(calls); assert.ok(is.white > 1000 && is.green === 0, `${calls}: ${is.white} ${is.green}`); }
  const go = drawn(4), three = drawn(3);
  assert.ok(go.green > 3000 && go.white === 0 && go.x1 - go.x0 > 1.5 * (three.x1 - three.x0), JSON.stringify(go));
});

test("when nothing is called out nothing is drawn", () => assert.equal(drawn(0).x1, -1));

test("nothing is drawn beside the picture", () => {
  const is = drawn(4, [900, 500, 1000, 560]);
  assert.ok(is.x0 >= 900 && is.x1 < 1000 && is.y0 >= 500 && is.y1 < 560, JSON.stringify(is));
});
