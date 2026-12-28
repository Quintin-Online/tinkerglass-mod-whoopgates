// scene.c: what is told of a game against the clock.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
type Cmd = [string, number[]];
/** Ready since 0 s: it goes at 3 s and is over at 63 s. */
const at = (s: number, ready = 1): Cmd => ["play_wait", [ready, Math.round(s * 1000)]], pass = (s: number): Cmd => ["play_pass", [7, 0, s * 1000]];
/** What is told at a time with that record before, after all that. */
const says = (record: number, s: number, ...cmds: Cmd[]) => f.ask(["play", [record]], at(0), ...cmds, ["play_scene", [Math.round(s * 1000)]]).at(-1)!;

test("before GO all the time is left, there are no gates yet, and the record is told", () => {
  for (const s of [0, 2.99, 3]) assert.equal(says(15, s), "[TIME ATTACK][TIME 60.00]|[GATES 0][RECORD 15]", `${s}`);
});

test("the time runs down in hundredths, and is 0.00 only when it is up", () => {
  assert.equal(says(15, 20.9, pass(10), pass(20)), "[TIME ATTACK][TIME 42.10]|[GATES 2][RECORD 15]");
  assert.match(says(15, 62.999), /^\[TIME ATTACK\]\[TIME 0\.01\]/);
  assert.match(says(15, 63), /^\[TIME UP\]\[TIME 0\.00\]\|\[GATES 0\]/);
  assert.match(says(15, 500), /^\[TIME UP\]\[TIME 0\.00\]/, "it stays");
});

test("without a record yet none is told", () => assert.equal(says(0, 1), "[TIME ATTACK][TIME 60.00]|[GATES 0]"));

test("a new record is told for three seconds, and stays green", () => {
  const flown = [pass(10), pass(20), at(64.5)], ends = "[TIME UP][TIME 0.00]|[GATES 2 good][RECORD 2]";
  assert.equal(says(1, 64.5, ...flown), ends + "|[NEW RECORD good]");
  assert.equal(says(1, 67.49, ...flown), ends + "|[NEW RECORD good]");
  assert.equal(says(1, 67.5, ...flown), ends);
  assert.equal(says(2, 64.5, ...flown), "[TIME UP][TIME 0.00]|[GATES 2][RECORD 2]", "as many as before");
});

test("in a chase the gate to be flown and the one after it are told by their places, until the time is up", () => {
  const says = (s: number, ...cmds: Cmd[]) => f.ask(["play", [11]], ["play_wait", [1, 0, 3]], ...cmds, ["play_scene", [s * 1000, 1]]).at(-1)!, told = /^\[CHASE\]\[TIME [\d.]+\]\[FLY ([123])\]\|\[GATES 0\]\[RECORD 11\]\|\[THEN ([123])\]$/;
  for (const s of [1, 10, 62]) { const [, fly, then] = told.exec(says(s)) ?? assert.fail(says(s)); assert.notEqual(fly, then); }
  assert.equal(says(63), "[TIME UP][TIME 0.00]|[GATES 0][RECORD 11]");
});
