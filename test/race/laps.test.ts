// laps.c: laps over a track of three gates, and what comes of a missed one.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const TRACK = [7, 307, 823], [A, B, C] = TRACK, THROUGH = 0, PAST = 1, UNSURE = 2;
type Flown = [number: number, s: number, verdict?: number, read?: number] | "landed";
const ask = (track: number[], flown: Flown[], ...more: [string][]) => f.ask(["laps", track],
  ...flown.map((g) => (g === "landed" ? ["landed"] : ["flown", [g[0], g[2] ?? THROUGH, g[1] * 1000, g[3] ?? 1]]) as [string, number[]]), ...more).slice(1);
const race = (...flown: Flown[]) => ask(TRACK, flown);
/** A clean lap from its first gate's time on. */
const lap = (from: number): Flown[] => [[A, from], [B, from + 4], [C, from + 8]];

test("the clock starts at the first gate, and a lap is from there to there", () => {
  assert.deepEqual(race([B, 1], [A, 10], [B, 14], [C, 18], [A, 22.34]), ["nothing", "started lap 1 next 2", "gate lap 1 next 3", "gate lap 1 next 1", "done lap 2 next 2 last 12340 best 12340"]);
});

test("best is the fastest lap, best3 the fastest three in a row", () => {
  const said = race(...lap(10), ...lap(25), ...lap(37), ...lap(50), ...lap(62), [A, 76]).filter((s) => s.startsWith("done"));
  assert.deepEqual(said.map((s) => s.replace(/.*next 2 /, "")), ["last 15000 best 15000", "last 12000 best 12000", "last 13000 best 12000 best3 40000", "last 12000 best 12000 best3 37000", "last 14000 best 12000 best3 37000"]);
});

test("a missed gate: going back and flying it, the lap counts", () => {
  assert.deepEqual(race([A, 10], [B, 14, PAST], [B, 20], [C, 24], [A, 28]).map((s) => s.split(" ")[0]), ["started", "missed", "gate", "gate", "done"]);
});

test("a missed gate: those after it do not count until it is flown", () => {
  assert.deepEqual(race([A, 10], [C, 18], [B, 22], [A, 24]), ["started lap 1 next 2", "missed lap 1 next 2", "gate lap 1 next 3", "again lap 1 next 2"]);
});

test("the first gate too early throws the lap away, and begins a new one", () => {
  assert.deepEqual(race([A, 10], [B, 14], [A, 20], [B, 24], [C, 28], [A, 33]).slice(2), ["again lap 1 next 2", "gate lap 1 next 3", "gate lap 1 next 1", "done lap 2 next 2 last 13000 best 13000"]);
});

test("when it is not known whether a gate was flown, the gate after it says so: it counts", () => {
  assert.deepEqual(race([A, 10], [B, 14, UNSURE], [C, 18], [A, 22]).map((s) => s.split(" ")[0]), ["started", "nothing", "gate", "done"]);
  assert.deepEqual(race([A, 10], [B, 14], [C, 18, UNSURE], [A, 22]).map((s) => s.split(" ")[0]), ["started", "gate", "nothing", "done"], "the last gate of a lap");
  assert.deepEqual(race([A, 10], [B, 14], [C, 18], [A, 22, UNSURE], [B, 26], [C, 30], [A, 35]).slice(3), ["nothing lap 1 next 1", "done lap 2 next 3 last ~12000", "gate lap 2 next 1 last ~12000", "done lap 3 next 2 last ~13000"], "the first gate, at its own time, which may be wrong: no best time comes of it");
  assert.equal(race([A, 10], [B, 14], [C, 18], [A, 22, UNSURE], [C, 26]).at(-1), "nothing lap 1 next 1", "the last gate again says nothing of the first");
  assert.equal(race([A, 10], [B, 14, UNSURE], [B, 16], [A, 22]).at(-1), "again lap 1 next 2", "flown after all, the doubt is over");
  assert.equal(race([A, 10], [B, 14, UNSURE], [A, 20], [C, 24]).at(-1), "missed lap 1 next 2", "nor does it last over a new start");
  assert.equal(ask([A, B, C, 900], [[A, 10], [B, 14, UNSURE], [900, 18]]).at(-1), "missed lap 1 next 2", "two gates on is too far");
  assert.deepEqual(race([A, 10], [B, 14, UNSURE], [B, 16, PAST], [C, 20]).slice(2), ["nothing lap 1 next 2", "gate lap 1 next 1"], "flown past after that, it may still have been flown before");
});

test("a gate that is not the next one may be flown past, and the one just flown again", () => {
  assert.deepEqual(race([A, 10], [C, 12, PAST], [C, 13, UNSURE], [B, 14], [B, 16], [A, 17, PAST]).map((s) => s.split(" ")[0]), ["started", "nothing", "nothing", "gate", "nothing", "nothing"]);
  assert.equal(race([A, 10], [B, 14], [C, 18], [C, 20]).at(-1), "nothing lap 1 next 1");
  assert.equal(race([A, 10], [B, 14], [C, 18], [B, 20]).at(-1), "missed lap 1 next 1", "after the last gate comes the first one, not the second");
  assert.equal(ask([A, B, C, 900], [[A, 10], [B, 14], [C, 18], [B, 20]]).at(-1), "nothing lap 1 next 4", "one flown before");
});

test("before the first gate nothing is missed", () => assert.deepEqual(race([A, 5, PAST], [B, 6, PAST], [A, 7, UNSURE], [C, 8]), ["nothing", "nothing", "nothing", "nothing"]));

test("a time that was worked out is told, also in best and best3", () => {
  const said = race([A, 10], [B, 14], [C, 18], [A, 22, THROUGH, 0], [B, 26], [C, 30], [A, 35], [B, 39], [C, 43], [A, 48], [B, 52], [C, 56], [A, 61], [B, 65], [C, 69], [A, 74]).filter((s) => s.startsWith("done"));
  assert.deepEqual(said.map((s) => s.replace(/.*next 2 /, "")), ["last ~12000 best ~12000", "last ~13000 best ~12000", "last 13000 best ~12000 best3 ~38000", "last 13000 best ~12000 best3 ~38000", "last 13000 best ~12000 best3 ~38000"]);
});

test("a lap thrown away and a landing break the row, and the times so far stay", () => {
  const rest = (s: string) => s.replace(/.*next 2 /, "");
  assert.equal(rest(race(...lap(10), ...lap(22), [A, 34], [A, 40], ...lap(50).slice(1), [A, 62]).at(-1)!), "last 22000 best 12000");
  const said = race(...lap(10), ...lap(22), [A, 34], [B, 38], "landed", [B, 100], ...lap(200), [A, 212]);
  assert.equal(said[8], "", "landed");
  assert.equal(said[9], "nothing last 12000 best 12000");
  assert.equal(said[10], "started lap 3 next 2 last 12000 best 12000");
  assert.equal(rest(said.at(-1)!), "last 12000 best 12000");
});

test("a lap whose clock is in doubt breaks the row of the best three", () => {
  const doubtful = race(...lap(10), ...lap(22), [A, 34, UNSURE], ...lap(34).slice(1), ...lap(46), ...lap(58), ...lap(70), [A, 82]).filter((s) => s.startsWith("done")).map((s) => s.replace(/.*next \d /, ""));
  assert.deepEqual(doubtful, ["last 12000 best 12000", "last ~12000 best 12000", "last ~12000 best 12000", "last 12000 best 12000", "last 12000 best 12000", "last 12000 best 12000 best3 36000"]);
});

test("a gate that the track does not have says nothing", () => {
  assert.deepEqual(ask([A, B], [[C, 5], [A, 10], [C, 12], [C, 13, PAST], [C, 14, UNSURE], [B, 15], [C, 17], [A, 20]], ["route"]).filter((s) => !s.startsWith("nothing")), ["started lap 1 next 2", "gate lap 1 next 1", "done lap 2 next 2 last 10000 best 10000", " 7 307"]);
});

test("of two equal times the first one stays the best, and one worked out marks all it is part of", () => {
  const end = (...flown: Flown[]) => race(...flown).at(-1)!.replace(/.*next 2 /, "");
  assert.equal(end(...lap(10), ...lap(22), [A, 34, THROUGH, 0]), "last ~12000 best 12000");
  assert.equal(end([A, 10, THROUGH, 0], ...lap(10).slice(1), ...lap(22), ...lap(34), [A, 46]), "last 12000 best ~12000 best3 ~36000");
  assert.equal(end(...lap(10), ...lap(22), ...lap(34), [A, 46, THROUGH, 0]), "last ~12000 best 12000 best3 ~36000");
  assert.equal(end(...lap(10), [A, 22, THROUGH, 0], ...lap(22).slice(1), ...lap(34), [A, 46]), "last 12000 best ~12000 best3 ~36000");
});

test("a track of one gate: every time through it is a lap", () => assert.equal(ask([A], [[A, 10], [A, 15], [A, 19]]).at(-1), "done lap 3 next 1 last 4000 best 4000"));
