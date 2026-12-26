// guide.c: what Calibrate lens shows over the live picture.
import assert from "node:assert/strict";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight, TODO } from "../../support/flight.ts";
import { PLATFORM } from "../../support/unit.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const { parts_across: ACROSS, parts_down: DOWN } = contract.calibration, PARTS = ACROSS * DOWN, H = 1080;
function shown({ seen = 0, fresh = 0, next = -1, todo = TODO.LEFT, distance = 0 }) {
  const [said] = f.ask({ TG_UI_FONTS: join(PLATFORM, "device/lib/ui/font") }, ["guide", [seen, fresh, next, todo, distance]]), all = said.split(" ").map(Number);
  return { frame: all.slice(0, PARTS), top: all[PARTS], bottom: all[PARTS + 1] };
}

/** How much more red than blue: amber has a lot, grey hardly any. */
const warm = (c: number) => (c >> 16 & 255) - (c & 255);

test("every part that is missing has a grey frame, the next one an amber one, and a part that was seen none", () => {
  const seen = 0b10011, next = 6, { frame } = shown({ seen, next });
  const others = frame.filter((_, i) => i !== next && !(seen >> i & 1));
  assert.ok(others[0] && others.every((c) => c === others[0]), String(others));
  assert.ok(warm(frame[next]) > 100 && Math.abs(warm(others[0])) < 40, `${frame[next].toString(16)}, ${others[0].toString(16)}`);
  frame.forEach((c, i) => { if (seen >> i & 1) assert.equal(c, 0, `part ${i}`); });
});

test("a part seen just now has a frame of its own colour", () => {
  const { frame } = shown({ seen: 0b11, fresh: 0b10, next: 6 });
  assert.equal(frame[0], 0);
  assert.ok(frame[1] && ![frame[6], frame[2]].includes(frame[1]));
});

test("the card is never over the next part", () => {
  for (let next = 0; next < PARTS; next++) {
    const { top, bottom } = shown({ next }), row = Math.floor(next / ACROSS), from = row * H / DOWN, to = from + H / DOWN;
    assert.ok(top >= 0 && bottom - top > 100 && (bottom < from || top >= to), `part ${next}: card ${top} to ${bottom}`);
  }
});

test("without a picture there is only the card", () => {
  const { frame, top } = shown({ todo: -1 });
  assert.ok(top >= 0 && frame.every((c) => c === 0));
});
