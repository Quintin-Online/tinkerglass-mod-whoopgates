// pace.c: every picture is taken once, with few looks at the panel.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { Flight } from "../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-pace-");
let f: Flight;
before(() => { f = new Flight(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const MOVES = 1, STAYS = 0;

test("pictures in turning buffers are taken once each, with few looks", () => {
  for (const every of [10, 16, 20, 33]) {
    const [taken, looks] = f.numbers("pace", [every, MOVES, 100 * every]);
    assert.ok(Math.abs(taken - 100) <= 1, `${taken} of 100, every ${every} ms`);
    assert.ok(looks <= 4.5 * taken, `${looks} looks`);
  }
});

test("pictures that all come in the buffer on the panel are taken as fast as fields come, and it is not looked at in between", () => {
  const [taken, looks] = f.numbers("pace", [16, STAYS, 2000]);
  assert.ok(taken >= 100 && taken <= 125, `${taken} in 2 s`);
  assert.ok(looks <= 70, `${looks} looks`);
});

test("from one way to the other and back", () => {
  const [, , fixed, , turning, looks] = f.numbers("pace", [16, MOVES, 1600, 16, STAYS, 1600, 16, MOVES, 1600]);
  assert.ok(fixed >= 80, String(fixed));
  assert.ok(Math.abs(turning - 100) <= 2 && looks <= 450, `${turning} in ${looks} looks`);
});