// swing.c: how the camera turned, from one picture to the next.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { near, Swing } from "../../support/flight.ts";

const { before, test } = hostC;
let s: Swing;
before(() => { s = new Swing(); });

const MS = 1000 / 60, DEGREE = Math.PI / 180;
/** noise: of the small numbers, each the mean of 16 pixels. */
interface Shot { smear?: number; noise?: number; texts?: number; dim?: number; size?: [number, number]; fine?: number; wide?: number; covered?: number; at?: (n: number) => number }
/** Pictures of a camera that turns by so much from each to the next: what is told of each. smear: the part of that it turns while a picture is taken; texts: how much brighter they are than the room behind; dim: the light from the fourth picture on; fine: how much finer the room is; wide: how much wider than high the lens sees a pixel; covered: columns of 90, from the second picture on; at: how often it has turned so by a picture */
function film(by: number[], pictures: number, { smear = 0, noise = 0, texts = 0, dim = 1, size = [1440, 1080], fine = 1, wide = 0, covered = 0, at = (n) => n }: Shot = {}) {
  const shots = Array.from({ length: pictures }, (_, n) => ["see", [MS, ...by.map((a) => a * at(n)), ...by.map((a) => a * smear), noise, texts, n < 3 ? 1 : dim, n ? covered : 0]] as [string, number[]]);
  return s.ask(["begin", [...size, fine, wide]], ...shots).slice(1);
}
/** One picture of a camera that has turned to the side by at, radians, ms after the one before. */
const see = (at: number, ms = MS) => ["see", [ms, 0, at, 0, 0, 0, 0, 0, 0, 1]] as [string, number[]];
/** For at: a camera that gets to its full speed in eight pictures. */
const faster = (n: number) => { let turned = 0; for (let i = 1; i <= n; i++) turned += Math.min(i / 8, 1); return turned; };
function right(said: string[], by: number[], off: number, what: string): void {
  assert.equal(said[0], "unknown", "of the first picture");
  for (const [n, turn] of said.slice(1).entries()) {
    assert.notEqual(turn, "unknown", `${what}, picture ${n + 2}`);
    near(turn.split(" ").map(Number), by, off, `${what}, picture ${n + 2}`);
  }
}
const TURNS = [[0, 9 * DEGREE, 0], [5 * DEGREE, 0, 0], [0, 0, 12 * DEGREE], [2 * DEGREE, -4 * DEGREE, 3 * DEGREE], [0, 0, 0]];

test("a turn is told, up to 540 degrees a second and more, whichever way", () => {
  for (const by of TURNS) right(film(by, 8), by, 0.3 * DEGREE, by.join());
});

test("also from smeared pictures, noisy ones, and when the light changes", () => {
  const by = [0, 5 * DEGREE, 0];
  right(film(by, 8, { smear: 0.9 }), by, 0.3 * DEGREE, "smeared");
  right(film(by, 8, { noise: 4 }), by, 0.3 * DEGREE, "noisy");
  right(film(by, 8, { dim: 0.8 }), by, 0.3 * DEGREE, "darker");
});

/** How far the turns told are off, radians, in the middle. */
const off = (said: string[], by: number[]) => said.reduce((sum, turn) => sum + Math.hypot(...turn.split(" ").map((a, k) => Number(a) - by[k])), 0) / said.length;

test("texts that stand still on the picture hold it a little at first, and hardly once they are known", () => {
  const by = [0, 2 * DEGREE, 0], said = film(by, 120, { texts: 40 });
  right(said, by, 0.4 * DEGREE, "all of them");
  const first = off(said.slice(1, 21), by), known = off(said.slice(-60), by);
  assert.ok(known < first / 2, `${first / DEGREE} degrees off, then ${known / DEGREE}`);
});

test("bright texts, which cannot be taken off so well, count less than the room", () => {
  const by = [0, 4 * DEGREE, 0], said = film(by, 120, { texts: 130 }), first = off(said.slice(1, 21), by), known = off(said.slice(-60), by);
  assert.ok(known < first, `${first / DEGREE} degrees off, then ${known / DEGREE}`);
});

test("a camera that stands does not make the room one that stands still: its next turn is told as well", () => {
  const by = [0, 2 * DEGREE, 0], said = film(by, 106, { texts: 40, at: (n) => Math.max(0, n - 100) });
  right(["unknown", ...said.slice(101)], by, 0.3 * DEGREE, "after 100 pictures");
});

test("a turn that gets faster is followed to where the room no longer looks alike without a guess from the last one", () => {
  for (const axis of [0, 1, 2]) {
    const by = [0, 0, 0].with(axis, 13 * DEGREE), said = film(by, 14, { fine: 3, at: faster });
    for (const [n, turn] of said.slice(1).entries()) near(turn.split(" ").map(Number), by.map((a) => a * (faster(n + 1) - faster(n))), 0.2 * DEGREE, `axis ${axis}, picture ${n + 2}`);
  }
});

test("in a picture of any shape", () => {
  for (const size of [[1920, 1080], [1280, 720], [720, 576]] as [number, number][]) right(film([0, 5 * DEGREE, 0], 6, { size }), [0, 5 * DEGREE, 0], 0.3 * DEGREE, size.join(" x "));
});

test("what cannot be told is not known, and the next pictures are told again", () => {
  const said = s.ask(["begin", [1440, 1080]], see(0), see(DEGREE), ["other", [MS, 0]], see(2 * DEGREE), see(3 * DEGREE), ["other", [MS, 90]], ["other", [MS, 90]], see(4 * DEGREE), see(5 * DEGREE)).slice(1);
  assert.deepEqual(said.map((x) => x === "unknown"), [true, false, true, true, false, true, true, true, false], said.join(" | "));
  near(said[4].split(" ").map(Number), [0, DEGREE, 0], 0.1 * DEGREE);
});

test("nor is a turn known that much of the picture does not fit, or that noise leaves unsure", () => {
  assert.equal(film([0, 3 * DEGREE, 0], 2, { covered: 36 })[1], "unknown", "something bright before 36 of 90 columns at once");
  assert.deepEqual(new Set(film([0, 3 * DEGREE, 0], 5, { noise: 16 })), new Set(["unknown"]));
});

test("through a lens that is not the same across and down", () => {
  for (const wide of [0.7, 1.4]) for (const by of TURNS) right(film(by, 5, { wide }), by, 0.3 * DEGREE, `${wide}: ${by}`);
});

test("pictures that come at another pace: the guess goes by the time between them, and none between them costs only that one", () => {
  const fast = 13 * DEGREE, turned = [0, 1, 3, 6, 10, 15, 20, 24, 28].map((n) => n / 5 * fast);
  const said = s.ask(["begin", [1440, 1080, 3]], ...turned.map((at) => see(at)), see(turned.at(-1)! + 2 * fast, 2 * MS), see(turned.at(-1)! + 3 * fast)).slice(-2);
  near(said[0].split(" ").map(Number), [0, 2 * fast, 0], 0.2 * DEGREE, "one that was left out");
  near(said[1].split(" ").map(Number), [0, fast, 0], 0.2 * DEGREE, "and the next");
  for (const ms of [0, NaN, Infinity]) {
    const after = s.ask(["begin", [1440, 1080]], see(0), see(DEGREE), see(2 * DEGREE, ms), see(3 * DEGREE)).slice(-1);
    near(after[0].split(" ").map(Number), [0, DEGREE, 0], 0.1 * DEGREE, `after ${ms} ms`);
  }
});

test("a camera that stops at once is not told to turn on", () => {
  const said = film([0, 13 * DEGREE, 0], 14, { fine: 3, at: (n) => faster(Math.min(n, 10)) });
  for (const turn of said.slice(-3)) near(turn.split(" ").map(Number), [0, 0, 0], 0.1 * DEGREE);
});

test("begun again it knows nothing of before", () => {
  assert.equal(s.ask(["begin", [1440, 1080]], see(0), see(DEGREE), ["begin", [1440, 1080]], see(2 * DEGREE)).at(-1), "unknown");
});

test("a picture too narrow for its numbers tells nothing", () => {
  assert.deepEqual(film([0, DEGREE, 0], 3, { size: [80, 60] }), ["unknown", "unknown", "unknown"]);
});
