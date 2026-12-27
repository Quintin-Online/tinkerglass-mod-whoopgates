// race.c and board.c: a race from learning the track on, and what is told of it.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
type Cmd = [string, ...(string | number[])[]];
const TRACK = [7, 307, 823], [A, B, C] = TRACK, THROUGH = 0, PAST = 1;
/** A gate flown through at a time, s, which is known 0.3 s later. */
const pass = (number: number, s: number, verdict = THROUGH, read = 1): Cmd => ["race_pass", [number, verdict, s * 1000, read, s * 1000 + 300]];
const board = (s: number): Cmd => ["board", [Math.round(s * 1000)]];
const ask = (track: number[], ...cmds: Cmd[]) => f.ask(["race_new", track], ...cmds).slice(1);
/** What the board says at a time, after all that. */
const says = (track: number[], s: number, ...cmds: Cmd[]) => ask(track, ...cmds, board(s)).at(-1)!;
const lap = (from: number): Cmd[] => [pass(A, from), pass(B, from + 4), pass(C, from + 8)];

test("without a track the board says so", () => assert.equal(says([], 1), "[NO TRACK]|"));

test("a track is learned by flying it once, and lap 1 begins with its last gate", () => {
  const said = ask([], ["race_learn"], board(1), pass(A, 10), pass(B, 14), board(15), pass(C, 18), pass(B, 19, PAST), pass(A, 22), board(23.5));
  assert.deepEqual(said, ["", "[LEARNING 0]|", "0", "0", "[LEARNING 2]|", "0", "0", "1 7 307 823", "[LAP 1][TIME 01.5][NEXT 2]|"]);
});

test("a track learned anew takes the place of the old one, and its laps", () => {
  const said = ask(TRACK, ...lap(10), pass(A, 22), ["race_learn"], board(23), pass(C, 30), board(30.5), pass(B, 34), pass(C, 38), board(39));
  assert.equal(said[4], "", "learning begins");
  assert.deepEqual([said[5], said[7]], ["[LEARNING 0]|", "[LEARNING 1]|"]);
  assert.deepEqual(said.slice(8), ["0 7 307 823", "1 823 307", "[LAP 1][TIME 01.0][NEXT 2]|"], "until then the old one stays");
});

test("before the first gate the clock stands", () => assert.equal(says(TRACK, 5), "[LAP 1][TIME 00.0][NEXT 1]|"));

test("the clock runs from the first gate on, in tenths, and the next gate is told", () => {
  assert.equal(says(TRACK, 11.29, pass(A, 10)), "[LAP 1][TIME 01.2][NEXT 2]|");
  assert.equal(says(TRACK, 72.35, pass(A, 10), pass(B, 14)), "[LAP 1][TIME 1:02.3][NEXT 3]|");
  assert.equal(says(TRACK, 19, ...lap(10)), "[LAP 1][TIME 09.0][NEXT 1]|");
});

test("the last lap is told in hundredths, green for two seconds when it is the best", () => {
  const first = [...lap(10), pass(A, 22.344)];
  assert.equal(says(TRACK, 23, ...first), "[LAP 2][TIME 00.6][NEXT 2]|[LAST 12.34 good][BEST 12.34]");
  assert.equal(says(TRACK, 24.64, ...first), "[LAP 2][TIME 02.2][NEXT 2]|[LAST 12.34 good][BEST 12.34]");
  assert.equal(says(TRACK, 24.65, ...first), "[LAP 2][TIME 02.3][NEXT 2]|[LAST 12.34][BEST 12.34]");
  assert.equal(says(TRACK, 24.6, ...first, pass(B, 23)), "[LAP 2][TIME 02.2][NEXT 3]|[LAST 12.34 good][BEST 12.34]", "also when the next gate was flown since");
  assert.equal(says(TRACK, 24.3, ...lap(10), pass(A, 22)).split("|")[1], "[LAST 12.00][BEST 12.00]", "not a moment longer");
  assert.equal(says(TRACK, 36, ...first, ...lap(22.344).slice(1), pass(A, 35.5)), "[LAP 3][TIME 00.5][NEXT 2]|[LAST 13.16][BEST 12.34]");
});

test("the best three in a row have a row of their own", () => {
  assert.equal(says(TRACK, 50, ...lap(10), ...lap(22), ...lap(34), pass(A, 46)), "[LAP 4][TIME 04.0][NEXT 2]|[LAST 12.00][BEST 12.00][BEST 3 36.00]");
});

test("a time that is not exact has one digit less and a sign, one of a minute and more its minutes", () => {
  assert.equal(says(TRACK, 30, ...lap(10), pass(A, 22.36, THROUGH, 0)).split("|")[1], "[LAST ~12.4][BEST ~12.4]");
  assert.equal(says(TRACK, 90, ...lap(10), pass(A, 72.838)).split("|")[1], "[LAST 1:02.84][BEST 1:02.84]");
  assert.equal(says(TRACK, 90, ...lap(10), pass(A, 69.998)).split("|")[1], "[LAST 1:00.00][BEST 1:00.00]", "not 59.100 nor 60.00");
  assert.equal(says(TRACK, 30, pass(A, 10), pass(B, 11), pass(C, 12), pass(A, 15.05)).split("|")[1], "[LAST 05.05][BEST 05.05]");
});

test("a time of 100 minutes and more stays at the longest there is room for", () => assert.equal(says(TRACK, 9000, ...lap(10), pass(A, 7000)).split("|")[1], "[LAST 99:59.99][BEST 99:59.99]"));

test("a missed gate is told for two seconds in the place of the next one, which it is again after that", () => {
  const missed = [pass(A, 10), pass(B, 14, PAST)];
  assert.equal(says(TRACK, 14.4, ...missed), "[LAP 1][TIME 04.4][MISSED 2 bad]|");
  assert.equal(says(TRACK, 16.29, ...missed), "[LAP 1][TIME 06.2][MISSED 2 bad]|");
  assert.equal(says(TRACK, 16.31, ...missed), "[LAP 1][TIME 06.3][NEXT 2]|");
  assert.equal(says(TRACK, 15.5, ...missed, pass(B, 15)), "[LAP 1][TIME 05.5][NEXT 3]|", "flown at once");
});

test("after a landing the first gate is next, and no missed one is told any more", () => {
  assert.equal(says(TRACK, 15, pass(A, 10), pass(B, 14), ["race_land"]), "[LAP 1][TIME 00.0][NEXT 1]|");
  assert.equal(says(TRACK, 19, pass(A, 10), pass(B, 14), pass(C, 18, PAST), ["race_land"]), "[LAP 1][TIME 00.0][NEXT 1]|");
});

test("learning begins with no gate, and one flown past is not learned", () => {
  assert.equal(says([], 12, ["race_learn"], pass(A, 10), ["race_learn"]), "[LEARNING 0]|");
  assert.equal(says([], 15, ["race_learn"], pass(A, 10), pass(B, 14, PAST), pass(C, 14.5, 2)), "[LEARNING 1]|");
});

test("learning given up leaves the track there was, and its times, but not the lap that was flown", () => {
  const said = ask(TRACK, ...lap(10), pass(A, 22), ["race_learn"], pass(C, 30), ["race_give_up"], board(31), pass(A, 40), board(41));
  assert.deepEqual([said[7], said.at(-1)], ["[LAP 2][TIME 00.0][NEXT 1]|[LAST 12.00][BEST 12.00]", "[LAP 2][TIME 01.0][NEXT 2]|[LAST 12.00][BEST 12.00]"]);
  assert.equal(says([], 31, ["race_learn"], pass(C, 30), ["race_give_up"]), "[NO TRACK]|");
});

test("what says nothing does not end what is told", () => assert.equal(says(TRACK, 15.5, pass(A, 10), pass(B, 14, PAST), pass(C, 15, PAST)), "[LAP 1][TIME 05.5][MISSED 2 bad]|"));
