// play.c: the gates flown in a game against the clock, and its record.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
type Cmd = [string, number[]];
const [A, B, C] = [7, 307, 823], THROUGH = 0, PAST = 1, UNSURE = 2;
/** Ready since 0 s: it goes at 3 s and is over at 63 s. */
const READY: Cmd = ["play_wait", [1, 0]], at = (s: number, ready = 1): Cmd => ["play_wait", [ready, s * 1000]];
const pass = (s: number, gate = A, verdict = THROUGH): Cmd => ["play_pass", [gate, verdict, s * 1000]];
/** What there is after all that: with a record of so many gates before. */
function after(record: number, ...cmds: Cmd[]) {
  const [now, gates, most, beaten, since] = f.ask(["play", [record]], ...cmds).at(-1)!.split(" ").map(Number);
  return { now, gates, record: most, beaten, since };
}

test("each gate of the track flown through in the time counts, also the same one again", () => {
  assert.equal(after(9, READY, pass(3), pass(5, B), pass(7, B), pass(9, C), pass(62.9), at(63)).gates, 5);
});

test("before GO, once the time is up, past a gate, not known, and gates that are not of the track do not count", () => {
  assert.equal(after(9, READY, pass(2.9), pass(63), pass(10, A, PAST), pass(11, A, UNSURE), pass(12, 9), at(63)).gates, 0);
});

test("one flight through a gate that is told twice counts once", () => {
  assert.equal(after(9, READY, pass(10), pass(10.02), pass(11.5), at(40)).gates, 1);
  assert.equal(after(9, READY, pass(10), pass(11.51), at(40)).gates, 2, "back at it");
  assert.equal(after(9, READY, pass(10), pass(10.5, B), pass(11, A), at(40)).gates, 3, "with another one in between");
});

test("a gate flown in the time counts when that is known only after it", () => {
  assert.equal(after(9, READY, at(63), pass(62.8), at(63.4)).gates, 1);
});

test("more gates than ever are a new record, once the last ones are known, and only then", () => {
  const flown = [pass(10), pass(20, B), pass(30, C)];
  assert.deepEqual(after(2, READY, ...flown, at(62)), { now: 0, gates: 3, record: 2, beaten: 0, since: 0 }, "the time is not up");
  assert.deepEqual(after(2, READY, ...flown, at(64.4)), { now: 0, gates: 3, record: 2, beaten: 0, since: 0 }, "the last gates may still be told");
  assert.deepEqual(after(2, READY, ...flown, at(64.5)), { now: 1, gates: 3, record: 3, beaten: 1, since: 64500 });
  assert.deepEqual(after(2, READY, ...flown, at(64.5), at(64.52)), { now: 0, gates: 3, record: 3, beaten: 1, since: 64500 }, "it is told once");
});

test("as many gates as before are no new record, nor is none at all", () => {
  assert.deepEqual(after(1, READY, pass(10), at(65)), { now: 0, gates: 1, record: 1, beaten: 0, since: 0 });
  assert.deepEqual(after(0, READY, at(65)), { now: 0, gates: 0, record: 0, beaten: 0, since: 0 });
});

test("a gate that is told very late still counts for the record", () => {
  assert.deepEqual(after(1, READY, pass(10), pass(20), at(65), pass(62), at(66)), { now: 1, gates: 3, record: 3, beaten: 1, since: 66000 });
});

test("a game that is given up is no record", () => {
  assert.deepEqual(after(1, READY, pass(10), pass(20), at(30, 0)), { now: 0, gates: 0, record: 1, beaten: 0, since: 0 });
  assert.deepEqual(after(1, READY, pass(10), pass(20), at(30, 0), at(100)), { now: 0, gates: 0, record: 1, beaten: 0, since: 0 }, "nor later");
});

test("a record stays when the menu is opened as soon as the time is up", () => {
  const told = (...cmds: Cmd[]) => { const { now, gates, record } = after(1, READY, pass(10), pass(20), ...cmds); return [now, gates, record]; };
  assert.deepEqual(told(at(63.1, 0)), [0, 2, 1], "the last gates may still be told");
  assert.deepEqual(told(at(63.1, 0), at(64.5, 0)), [1, 2, 2]);
  assert.deepEqual(told(at(63.1, 0), at(63.2)), [1, 0, 2], "or closed again, which begins the next game");
});

test("the next game begins with no gates", () => {
  assert.deepEqual(after(1, READY, pass(10), pass(20), at(65), at(70, 0), at(71), pass(75), at(76)), { now: 0, gates: 1, record: 2, beaten: 0, since: 0 });
});

/** The markers of the gate to be flown and of the one after it, chased since a time, s, that makes them others. */
const chased = (from: number, ...cmds: Cmd[]) => f.ask(["play", [9]], ["play_wait", [1, from * 1000, 3]], ...cmds, ["play_wait", [1, from * 1000 + 40000, 3]]).at(-1)!.split(" ").map(Number);

test("in a chase only the gate that is to be flown counts, and then the one after it is the next one", () => {
  const first = new Set<number>();
  for (let from = 1; from <= 12; from++) {
    const [, none, , , , now, then] = chased(from), wrong = [A, B, C].find((g) => g !== now)!;
    first.add(now);
    assert.ok(now !== then && none === 0);
    assert.deepEqual(chased(from, pass(from + 5, wrong)).slice(1, 2).concat(chased(from, pass(from + 5, wrong)).slice(5)), [0, now, then], "a wrong one changes nothing");
    const after = chased(from, pass(from + 5, now));
    assert.deepEqual([after[1], after[5]], [1, then]);
    assert.deepEqual(chased(from, pass(from + 5, now), pass(from + 8, now)).slice(1, 2), [1], "the same one again does not");
    assert.deepEqual(chased(from, pass(from + 5, now), pass(from + 8, then)).slice(1, 2), [2]);
    assert.deepEqual(chased(from, pass(from + 2, now)).slice(5), [now, then], "before GO nothing changes");
  }
  assert.equal(first.size, 3, "each gate is the first one now and then");
});

test("three seconds after the time is up a flight through the first gate begins the next game", () => {
  /** What is left of a game of two gates, or the next one, after one more pass. */
  const then = (s: number, gate = A, verdict = THROUGH) => after(9, READY, pass(10), pass(20), at(66), pass(s, gate, verdict), at(s + 1)).gates;
  assert.equal(then(65.99), 2, "too soon: the result is still to be seen");
  assert.equal(then(66), 0);
  assert.equal(then(500), 0);
  for (const [gate, verdict] of [[B, THROUGH], [A, PAST], [A, UNSURE], [9, THROUGH]]) assert.equal(then(80, gate, verdict), 2, `${gate} ${verdict}`);
  assert.equal(after(9, READY, pass(10), at(66), pass(80), at(81), pass(83.9), pass(84.1), at(90)).gates, 1, "its gates count from its own GO on");
});
