// timed.c: 3, 2, 1, GO, and the clock of a game.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const SILENT = 0, GO = 4, ALL = 60000;
/** Ready or not at a time, ms, one after another: what is called out, the time left, whether it is in the game. */
const film = (...at: [ready: number, ms: number][]) => f.ask(["timed_film", [], at.flat().join(" ")])[0].split(", ").map((s) => s.split(" ").map(Number));

test("once it is ready 3, 2 and 1 are called out for a second each, then GO for one, and nothing more", () => {
  const at = [0, 999, 1000, 1999, 2000, 2999, 3000, 3999, 4000, 62999, 63000, 70000];
  assert.deepEqual(film(...at.map((ms) => [1, 500 + ms] as [number, number])).map(([calls]) => calls), [3, 3, 2, 2, 1, 1, GO, GO, SILENT, SILENT, SILENT, SILENT]);
});

test("the clock stands until GO, then runs down to nothing", () => {
  assert.deepEqual(film([1, 500], [1, 3499], [1, 3500], [1, 3501], [1, 33500], [1, 63499], [1, 63500], [1, 99999]).map(([, left]) => left), [ALL, ALL, ALL, ALL - 1, 30000, 1, 0, 0]);
});

test("what is done from GO on until the time is up is in the game", () => {
  assert.deepEqual(film([1, 500], [1, 3499], [1, 3500], [1, 63499], [1, 63500]).map(([, , has]) => has), [0, 0, 1, 1, 0]);
});

test("until it is ready there is no game, however late that is", () => {
  assert.deepEqual(film([0, 500], [0, 90000], [1, 90020]), [[SILENT, ALL, 0], [SILENT, ALL, 0], [3, ALL, 0]]);
});

test("when it is not ready any more that game is over, and the next one is counted down anew", () => {
  for (const ms of [1500, 3600, 30000, 70000]) assert.deepEqual(film([1, 500], [0, ms], [1, ms + 20], [1, ms + 3020]), [[3, ALL, 0], [SILENT, ALL, 0], [3, ALL, 0], [GO, ALL, 1]], `${ms}`);
});
