// pace.c: every picture is taken once, with few looks at the panel.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const MOVES = 1, STAYS = 0;

/** What is said of [buffer, ms] one after the other: whether to look, and the wait, 0 when the picture is taken. */
const steps = (...at: [number, number][]) => { const said = f.numbers("pace_steps", at.flat()); return at.map((_, i) => said.slice(2 * i, 2 * i + 2)); };
const waits = (...at: [number, number][]) => steps(...at).map(([, wait]) => wait);

test("a new buffer is a new picture, and the next one is looked for just before it is due, then every 3 ms", () => {
  assert.deepEqual(waits([1, 1000], [2, 1016], [2, 1017], [2, 1024], [2, 1028], [2, 1040], [1, 1041]), [0, 0, 11, 4, 3, 3, 0]);
});

test("after a gap of 50 ms and more it is not known when the next picture is due", () => {
  assert.deepEqual(waits([1, 1000], [2, 1049], [2, 1050]), [0, 0, 44]);
  assert.deepEqual(waits([1, 1000], [2, 1050], [2, 1051]), [0, 0, 3]);
});

test("a buffer that stays for 100 ms is taken every 16 ms, until another comes", () => {
  assert.deepEqual(waits([1, 1000], [1, 1099], [1, 1100], [1, 1101], [1, 1115], [1, 1116], [2, 1117]), [0, 3, 0, 15, 1, 0, 0]);
});

test("a buffer that stays is looked at every 100 ms", () => {
  assert.deepEqual(steps([1, 1000], [1, 1099], [1, 1100], [1, 1198], [1, 1199], [1, 1200]).map(([look]) => look), [1, 1, 0, 0, 1, 0]);
});

test("pictures in turning buffers are taken once each, with few looks", () => {
  for (const every of [10, 16, 20, 33]) {
    const [taken, looks] = f.numbers("pace", [every, MOVES, 100 * every]);
    assert.ok(Math.abs(taken - 100) <= 1, `${taken} of 100, every ${every} ms`);
    assert.ok(looks <= 4.5 * taken, `${looks} looks`);
  }
});

test("pictures that all come in the buffer on the panel are taken as fast as fields come, and it is not looked at in between", () => {
  const [taken, looks] = f.numbers("pace", [16, STAYS, 2000]);
  assert.ok(taken >= 118 && taken <= 125, `${taken} in 2 s`);
  assert.ok(looks <= 70, `${looks} looks`);
});

test("from one way to the other and back", () => {
  const [, , fixed, , turning, looks] = f.numbers("pace", [16, MOVES, 1600, 16, STAYS, 1600, 16, MOVES, 1600]);
  assert.ok(fixed >= 80, String(fixed));
  assert.ok(Math.abs(turning - 100) <= 2 && looks <= 450, `${turning} in ${looks} looks`);
});