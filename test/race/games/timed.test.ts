// timed.c: 3, 2, 1, GO, and the clock of a game.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const SILENT = 0, GO = 4, ALL = 60000;
/** Whether it begins then, and a time, ms, one after another: what is called out, the time left, whether it is in the game, whether the time was up just now. */
const film = (...at: [begins: number, ms: number][]) => lasts(ALL, ...at);
/** The same of a game that takes so long, ms. */
const lasts = (length: number, ...at: [begins: number, ms: number][]) => f.ask(["timed_film", [], [length, ...at.flat()].join(" ")])[0].split(", ").map((s) => s.split(" ").map(Number));
/** At these times, of a game that begins at 0.5 s and goes at 3.5 s. */
const game = (...at: number[]) => film([1, 500], ...at.map((ms) => [0, ms] as [number, number])).slice(1);

test("3, 2 and 1 are called out for a second each, then GO for one, and nothing more", () => {
  assert.deepEqual(game(500, 1499, 1500, 2499, 2500, 3499, 3500, 4499, 4500, 63499, 63500, 70000).map(([calls]) => calls), [3, 3, 2, 2, 1, 1, GO, GO, SILENT, SILENT, SILENT, SILENT]);
});

test("the clock stands until GO, then runs down to nothing", () => {
  assert.deepEqual(game(500, 3499, 3500, 3501, 33500, 63499, 63500, 99999).map(([, left]) => left), [ALL, ALL, ALL, ALL - 1, 30000, 1, 0, 0]);
});

test("what is done from GO on until the time is up is in the game", () => {
  assert.deepEqual(game(500, 3499, 3500, 63499, 63500).map(([, , has]) => has), [0, 0, 1, 1, 0]);
});

test("before it begins nothing is called out or counts, and all the time is left", () => assert.deepEqual(film([0, 0], [0, 90000]), [[SILENT, ALL, 0, 0], [SILENT, ALL, 0, 0]]));

test("begun again it is counted down anew", () => assert.deepEqual(film([1, 500], [1, 30000], [0, 33000]), [[3, ALL, 0, 0], [3, ALL, 0, 0], [GO, ALL, 1, 0]]));

test("that the time is up is told for a second, as long as each of 3, 2, 1 and GO", () => {
  assert.deepEqual(game(500, 3500, 63499, 63500, 64499, 64500, 99999).map(([, , , over]) => over), [0, 0, 0, 1, 1, 0, 0]);
  assert.deepEqual(film([1, 500], [1, 63600], [0, 64000]).map(([, , , over]) => over), [0, 0, 0], "not of the one before");
});

test("a game takes as long as it is to: all of it is left before GO, and then it is up", () => {
  for (const length of [30000, 90000]) {
    assert.deepEqual(lasts(length, [0, 0], [1, 500], [0, 3500], [0, 3500 + length - 1], [0, 3500 + length], [0, 3500 + length + 1000]),
                     [[SILENT, length, 0, 0], [3, length, 0, 0], [GO, length, 1, 0], [SILENT, 1, 1, 0], [SILENT, 0, 0, 1], [SILENT, 0, 0, 0]], `${length}`);
  }
});
