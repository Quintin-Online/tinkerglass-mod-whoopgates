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
  assert.match(says(15, 62.999), /^\[TIME ATTACK\]\[TIME 0\.01 bad\]/);
  assert.match(says(15, 63), /^\[TIME UP\]\[TIME 0\.00 bad\]\|\[GATES 0\]/);
  assert.match(says(15, 500), /^\[TIME UP\]\[TIME 0\.00 bad\]/, "it stays");
});

test("without a record yet none is told", () => assert.equal(says(0, 1), "[TIME ATTACK][TIME 60.00]|[GATES 0]"));

test("a new record is told for three seconds, and stays green", () => {
  const flown = [pass(10), pass(20), at(64.5)], ends = "[TIME UP][TIME 0.00 bad]|[GATES 2 good][RECORD 2]";
  assert.equal(says(1, 64.5, ...flown), ends + "|[NEW RECORD good]");
  assert.equal(says(1, 67.49, ...flown), ends + "|[NEW RECORD good]");
  assert.equal(says(1, 67.5, ...flown), ends);
  assert.equal(says(2, 64.5, ...flown), "[TIME UP][TIME 0.00 bad]|[GATES 2][RECORD 2]", "as many as before");
});

test("in a chase the gate to be flown and the one after it are told by their places, until the time is up", () => {
  const says = (s: number, ...cmds: Cmd[]) => f.ask(["play", [11]], ["play_wait", [1, 0, 3]], ...cmds, ["play_scene", [s * 1000, 1]]).at(-1)!, told = /^\[CHASE\]\[TIME [\d.]+(?: low| bad)?\]\[FLY ([123])\]\|\[GATES 0\]\[RECORD 11\]\|\[THEN ([123])\]$/;
  for (const s of [1, 10, 62]) { const [, fly, then] = told.exec(says(s)) ?? assert.fail(says(s)); assert.notEqual(fly, then); }
  assert.equal(says(63), "[TIME UP][TIME 0.00 bad]|[GATES 0][RECORD 11]");
});

/** Games one after another, each of so many gates; each next one begins with the first gate, 3 s after the end of the last one or later. When the last one goes, s. */
function games(...of: number[]) {
  const cmds: Cmd[] = [];
  let go = 3;
  for (const gates of of) {
    for (let i = 0; i < gates; i++) cmds.push(pass(go + 2 + 2 * i));
    cmds.push(at(go + 62), pass(go + 65), at(go + 66));
    go += 69;
  }
  return { cmds, go };
}
const list = (record: number, ...of: number[]) => { const { cmds, go } = games(...of); return says(record, go + 1, ...cmds).split("|").slice(2); };

test("the last three games stay, each with its gates, and the best of them is green", () => {
  assert.deepEqual(list(30, 4), ["[GAME 1][GATES 4 good]"]);
  assert.deepEqual(list(30, 4, 6), ["[GAME 1][GATES 4]", "[GAME 2][GATES 6 good]"]);
  assert.deepEqual(list(30, 9, 4, 6, 5), ["[GAME 2][GATES 4]", "[GAME 3][GATES 6 good]", "[GAME 4][GATES 5]"], "GAME 1 was better, but is not told any more");
  assert.deepEqual(list(30, 5, 5), ["[GAME 1][GATES 5 good]", "[GAME 2][GATES 5 good]"]);
  assert.deepEqual(list(30, 0), ["[GAME 1][GATES 0]"], "no gate is nothing to be glad of");
});

test("while the time is up that game is not in the list yet, but none that is worse is the best one", () => {
  const { cmds, go } = games(4);
  const second = [pass(go + 2), pass(go + 4), pass(go + 6), pass(go + 8), pass(go + 10)];
  assert.equal(says(30, go + 63, ...cmds, ...second, at(go + 63)), "[TIME UP][TIME 0.00 bad]|[GATES 5][RECORD 30]|[GAME 1][GATES 4]");
  assert.equal(says(30, go + 63, ...cmds, ...second.slice(2), at(go + 63)), "[TIME UP][TIME 0.00 bad]|[GATES 3][RECORD 30]|[GAME 1][GATES 4 good]");
  assert.match(says(30, go + 20, ...cmds, ...second), /\[GATES 5\]\[RECORD 30\]\|\[GAME 1\]\[GATES 4 good\]$/, "while it is flown the one before is the best");
});

test("a chase has the list too", () => {
  const { cmds, go } = games(0), said = f.ask(["play", [11]], ["play_wait", [1, 0, 3]], ...cmds.map(([name, of]): Cmd => name === "play_wait" ? [name, [...of, 3]] : [name, of]), ["play_scene", [(go + 1) * 1000, 1]]).at(-1)!;
  assert.match(said, /^\[CHASE\].*\|\[GAME 1\]\[GATES 0\]\|\[THEN \d\]$/);
});

test("a game before has one line below its number", () => {
  const { cmds, go } = games(4, 6);
  assert.equal(f.ask(["play", [30]], at(0), ...cmds, ["play_rows", [(go + 1) * 1000]]).at(-1), "1 1");
});

test("the time is amber from 10 seconds on, red from 5 on, and in the next game as before", () => {
  const time = (s: number, ...cmds: Cmd[]) => /\]\[TIME ([^\]]*)\]/.exec(says(15, s, ...cmds))![1];
  assert.deepEqual([52.99, 53, 57.99, 58, 62.999, 63, 500].map((s) => time(s)), ["10.01", "10.00 low", "5.01 low", "5.00 bad", "0.01 bad", "0.00 bad", "0.00 bad"]);
  const { cmds, go } = games(2);
  assert.equal(time(go + 1, ...cmds), "59.00");
});

test("a gate flown through before any game has begun makes none that was played", () => {
  assert.equal(f.ask(["play", [0]], pass(1), at(2), ["play_scene", [2000]]).at(-1), "[TIME ATTACK][TIME 60.00]|[GATES 0]");
});
