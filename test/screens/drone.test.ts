// drone.c: the picture of the drone and the way it is to be moved.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { Flight, TODO } from "../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-drone-");
let f: Flight;
before(() => { f = new Flight(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));
function drawn(todo: number, box = [50, 50, 550, 350]) {
  const [lit, outside, green, x, y] = f.numbers("drone", [todo, ...box]);
  return { lit, outside, green, x, y };
}

test("the drone is always there, inside its box, also in a small one", () => {
  for (const todo of Object.values(TODO)) {
    const { lit, outside } = drawn(todo);
    assert.ok(lit > 3000 && outside === 0, `${todo}: ${lit} lit, ${outside} outside`);
  }
  assert.ok(drawn(TODO.SHOW_PAGE, [100, 100, 350, 250]).lit > 1000);
});

test("an arrow only when the drone is to be moved", () => {
  for (const [what, todo] of Object.entries(TODO)) {
    const { green } = drawn(todo);
    assert.equal(green > 200, !["SHOW_PAGE", "SLOWER", "TAKEN"].includes(what), `${what}: ${green}`);
  }
});

test("the arrow is where the drone's nose is to go: the other way than the page in the picture", () => {
  const { LEFT, RIGHT, UP, DOWN, CLOSER, FURTHER } = TODO;
  assert.ok(drawn(RIGHT).x < drawn(LEFT).x - 50);
  assert.ok(drawn(DOWN).y < drawn(UP).y - 30);
  assert.ok(drawn(CLOSER).y < drawn(FURTHER).y - 50, "the page is further up");
});
