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
const pass = (number: number, s: number, verdict = THROUGH): Cmd => ["race_pass", [number, verdict, s * 1000, s * 1000 + 300]];
const board = (s: number): Cmd => ["board", [Math.round(s * 1000)]];
const ask = (track: number[], ...cmds: Cmd[]) => f.ask(["race_new", track], ...cmds).slice(1);
/** What the board says at a time, after all that. */
const says = (track: number[], s: number, ...cmds: Cmd[]) => ask(track, ...cmds, board(s)).at(-1)!;
const lap = (from: number): Cmd[] => [pass(A, from), pass(B, from + 4), pass(C, from + 8)];

test("without a track the board says so", () => assert.equal(says([], 1), "[NO TRACK]|"));

test("a track is learned by flying it once, and lap 1 begins with its last gate", () => {
  const said = ask([], ["race_learn"], board(1), pass(A, 10), pass(B, 14), board(15), pass(C, 18), pass(B, 19, PAST), pass(A, 22), board(23.5));
  assert.deepEqual(said, ["", "[LEARNING 0]|", "0", "0", "[LEARNING 2]|", "0", "0", "1 7 307 823", "[LAP 1][TIME 1.50][NEXT 2]|"]);
});

test("a track learned anew takes the place of the old one, and its laps", () => {
  const said = ask(TRACK, ...lap(10), pass(A, 22), ["race_learn"], board(23), pass(C, 30), board(30.5), pass(B, 34), pass(C, 38), board(39));
  assert.equal(said[4], "", "learning begins");
  assert.deepEqual([said[5], said[7]], ["[LEARNING 0]|", "[LEARNING 1]|"]);
  assert.deepEqual(said.slice(8), ["0 7 307 823", "1 823 307", "[LAP 1][TIME 1.00][NEXT 2]|"], "until then the old one stays");
});

test("before the first gate the clock stands", () => assert.equal(says(TRACK, 5), "[LAP 1][TIME 0.00][NEXT 1]|"));

test("the clock runs from the first gate on, in hundredths, and the next gate is told", () => {
  assert.equal(says(TRACK, 11.29, pass(A, 10)), "[LAP 1][TIME 1.29][NEXT 2]|");
  assert.equal(says(TRACK, 72.35, pass(A, 10), pass(B, 14)), "[LAP 1][TIME 1:02.35][NEXT 3]|");
  assert.equal(says(TRACK, 19, ...lap(10)), "[LAP 1][TIME 9.00][NEXT 1]|");
});

test("the last lap is told in hundredths, green for two seconds when it is the best", () => {
  const first = [...lap(10), pass(A, 22.344)];
  assert.equal(says(TRACK, 23, ...first), "[LAP 2][TIME 0.65][NEXT 2]|[LAST 12.34 good][BEST 12.34 good]");
  assert.equal(says(TRACK, 24.64, ...first), "[LAP 2][TIME 2.29][NEXT 2]|[LAST 12.34 good][BEST 12.34 good]");
  assert.equal(says(TRACK, 24.65, ...first), "[LAP 2][TIME 2.30][NEXT 2]|[LAST 12.34][BEST 12.34 good]");
  assert.equal(says(TRACK, 24.6, ...first, pass(B, 23)), "[LAP 2][TIME 2.25][NEXT 3]|[LAST 12.34 good][BEST 12.34 good]", "also when the next gate was flown since");
  assert.equal(says(TRACK, 24.3, ...lap(10), pass(A, 22)).split("|")[1], "[LAST 12.00][BEST 12.00 good]", "not a moment longer");
  assert.equal(says(TRACK, 36, ...first, ...lap(22.344).slice(1), pass(A, 35.5)), "[LAP 3][TIME 0.50][NEXT 2]|[LAST 13.16][BEST 12.34 good]");
});

test("the best three in a row have a row of their own", () => {
  assert.equal(says(TRACK, 50, ...lap(10), ...lap(22), ...lap(34), pass(A, 46)), "[LAP 4][TIME 4.00][NEXT 2]|[LAST 12.00][BEST 12.00 good][BEST 3 36.00]");
});

test("every time has two digits after the point, one of a minute and more its minutes", () => {
  assert.equal(says(TRACK, 30, ...lap(10), pass(A, 22.36)).split("|")[1], "[LAST 12.36][BEST 12.36 good]");
  assert.equal(says(TRACK, 90, ...lap(10), pass(A, 72.838)).split("|")[1], "[LAST 1:02.84][BEST 1:02.84 good]");
  assert.equal(says(TRACK, 90, ...lap(10), pass(A, 69.998)).split("|")[1], "[LAST 1:00.00][BEST 1:00.00 good]", "not 59.100 nor 60.00");
  assert.equal(says(TRACK, 30, pass(A, 10), pass(B, 11), pass(C, 12), pass(A, 15.05)).split("|")[1], "[LAST 5.05][BEST 5.05 good]");
});

test("a time of 100 minutes and more stays at the longest there is room for", () => assert.equal(says(TRACK, 9000, ...lap(10), pass(A, 7000)).split("|")[1], "[LAST 99:59.99][BEST 99:59.99 good]"));

test("a missed gate is told for two seconds in the place of the next one, which it is again after that", () => {
  const missed = [pass(A, 10), pass(B, 14, PAST)];
  assert.equal(says(TRACK, 14.4, ...missed), "[LAP 1][TIME 4.40][MISSED 2 bad]|");
  assert.equal(says(TRACK, 16.29, ...missed), "[LAP 1][TIME 6.29][MISSED 2 bad]|");
  assert.equal(says(TRACK, 16.31, ...missed), "[LAP 1][TIME 6.31][NEXT 2]|");
  assert.equal(says(TRACK, 15.5, ...missed, pass(B, 15)), "[LAP 1][TIME 5.50][NEXT 3]|", "flown at once");
});

test("after a landing the first gate is next, and no missed one is told any more", () => {
  assert.equal(says(TRACK, 15, pass(A, 10), pass(B, 14), ["race_land"]), "[LAP 1][TIME 0.00][NEXT 1]|");
  assert.equal(says(TRACK, 19, pass(A, 10), pass(B, 14), pass(C, 18, PAST), ["race_land"]), "[LAP 1][TIME 0.00][NEXT 1]|");
});

test("learning begins with no gate, and one flown past is not learned", () => {
  assert.equal(says([], 12, ["race_learn"], pass(A, 10), ["race_learn"]), "[LEARNING 0]|");
  assert.equal(says([], 15, ["race_learn"], pass(A, 10), pass(B, 14, PAST), pass(C, 14.5, 2)), "[LEARNING 1]|");
});

test("learning given up leaves the track there was, and its times, but not the lap that was flown", () => {
  const said = ask(TRACK, ...lap(10), pass(A, 22), ["race_learn"], pass(C, 30), ["race_give_up"], board(31), pass(A, 40), board(41));
  assert.deepEqual([said[7], said.at(-1)], ["[LAP 2][TIME 0.00][NEXT 1]|[LAST 12.00][BEST 12.00 good]", "[LAP 2][TIME 1.00][NEXT 2]|[LAST 12.00][BEST 12.00 good]"]);
  assert.equal(says([], 31, ["race_learn"], pass(C, 30), ["race_give_up"]), "[NO TRACK]|");
});

const UNSURE = 2, OF_3: Cmd = ["race_of", [3]], wait = (s: number): Cmd => ["race_wait", [s * 1000]];
/** Three laps of 12 s from a time on, up to the last gate. */
const laps3 = (from: number): Cmd[] => [...lap(from), ...lap(from + 12), ...lap(from + 24)];
const left = (said: string) => said.split("|")[0];

test("a race of three laps ends at the first gate with the third: the clock stops at the whole time", () => {
  const said = ask(TRACK, OF_3, ...laps3(10), board(45), pass(A, 46.5), board(47), board(500));
  assert.equal(said[10], "[LAP 3][TIME 11.00][NEXT 1]|[LAST 12.00][BEST 12.00 good]");
  assert.deepEqual(said.slice(12), Array(2).fill("[FINISH][TIME 36.50]|[LAST 12.50][BEST 12.00 good][BEST 3 36.50]"));
});

test("a race without an end goes on", () => assert.equal(left(says(TRACK, 47, ["race_of", [0]], ...laps3(10), pass(A, 46))), "[LAP 4][TIME 1.00][NEXT 2]"));

test("after the end the other gates say nothing, and the first one begins another race, at lap 1", () => {
  const ended = [OF_3, ...laps3(10), pass(A, 46)];
  assert.equal(left(says(TRACK, 55, ...ended, pass(B, 50), pass(C, 54))), "[FINISH][TIME 36.00]");
  assert.equal(left(says(TRACK, 59, ...ended, pass(B, 50), pass(C, 54), pass(A, 58))), "[LAP 1][TIME 1.00][NEXT 2]");
  assert.equal(left(says(TRACK, 95, ...ended, ...laps3(58), pass(A, 94))), "[FINISH][TIME 36.00]", "which ends like the first");
});

test("a lap thrown away is not one of the race's, but its time is", () => {
  assert.equal(left(says(TRACK, 60, OF_3, pass(A, 10), pass(B, 14), ...laps3(20), board(55), pass(A, 56))), "[FINISH][TIME 46.00]");
});

test("the first gate flown past does not end the race", () => assert.equal(left(says(TRACK, 47, OF_3, ...laps3(10), pass(A, 46, PAST))), "[LAP 3][TIME 13.00][MISSED 1 bad]"));

test("when it is not known whether the first gate was flown it ends the race, but only the race: it makes no best time", () => {
  assert.equal(says(TRACK, 49, OF_3, ...laps3(10), pass(A, 45, UNSURE)), "[FINISH][TIME 35.00]|[LAST 11.00][BEST 12.00 good]");
  assert.equal(left(says(TRACK, 24, OF_3, ...lap(10), pass(A, 22, UNSURE))), "[LAP 1][TIME 14.00][NEXT 1]", "a lap before the last one waits for the next gate");
  assert.equal(left(says(TRACK, 47, OF_3, ...laps3(10).slice(0, -1), pass(C, 42, UNSURE), pass(A, 46, UNSURE))), "[FINISH][TIME 36.00]", "the last gate was not known either");
  assert.equal(left(says(TRACK, 41, OF_3, ...laps3(10).slice(0, -1), pass(A, 40, UNSURE))), "[LAP 3][TIME 7.00][NEXT 3]", "the last gate is still to be flown");
});

test("without a gate for 30 s the race is over, and the next one begins at lap 1", () => {
  const two = [OF_3, ...lap(10), ...lap(22)];
  assert.equal(left(says(TRACK, 60, ...two, wait(60.3))), "[LAP 2][TIME 38.00][NEXT 1]");
  assert.equal(left(says(TRACK, 61, ...two, wait(60.31))), "[LAP 1][TIME 0.00][NEXT 1]");
  assert.equal(left(says(TRACK, 71, ...two, wait(60.31), pass(A, 70))), "[LAP 1][TIME 1.00][NEXT 2]");
  assert.equal(left(says(TRACK, 61, ...two, pass(B, 40, PAST), wait(60.31))), "[LAP 2][TIME 39.00][NEXT 1]", "one flown past shows that it is still flown");
  assert.equal(left(says(TRACK, 61, ...two, pass(900, 40), wait(60.31))), "[LAP 1][TIME 0.00][NEXT 1]", "one that the track does not have does not");
});

test("a race given up before its first lap is done brings the last result back, a later one does not", () => {
  const ended = [OF_3, ...laps3(10), pass(A, 46)];
  assert.equal(left(says(TRACK, 100, ...ended, pass(A, 58), pass(B, 62), wait(99))), "[FINISH][TIME 36.00]");
  assert.equal(left(says(TRACK, 110, ...ended, ...lap(58), pass(A, 70), wait(109))), "[LAP 1][TIME 0.00][NEXT 1]");
});

test("another number of laps ends the race and its result, the same number does not", () => {
  assert.equal(left(says(TRACK, 23, OF_3, ...lap(10), ["race_of", [5]])), "[LAP 1][TIME 0.00][NEXT 1]");
  assert.equal(left(says(TRACK, 50, OF_3, ...laps3(10), pass(A, 46), ["race_of", [5]])), "[LAP 1][TIME 0.00][NEXT 1]");
  assert.equal(left(says(TRACK, 19, OF_3, ...lap(10), OF_3)), "[LAP 1][TIME 9.00][NEXT 1]");
});

test("the lap that ends the learning begins the race, of as many laps as before", () => {
  const said = ask(TRACK, OF_3, ...laps3(10), pass(A, 46), ["race_learn"], pass(A, 60), pass(B, 64), pass(A, 68), board(69), pass(B, 72), pass(A, 76), pass(B, 80), pass(A, 84), pass(B, 88), pass(A, 92), board(93));
  assert.deepEqual([left(said[15]), left(said.at(-1)!)], ["[LAP 1][TIME 1.00][NEXT 2]", "[FINISH][TIME 24.00]"]);
});

test("what says nothing does not end what is told", () => assert.equal(says(TRACK, 15.5, pass(A, 10), pass(B, 14, PAST), pass(C, 15, PAST)), "[LAP 1][TIME 5.50][MISSED 2 bad]|"));

/** So many races of three laps, the first gate of each a minute after that of the one before, its last lap as many seconds longer as its number says. */
const races = (n: number): Cmd[] => Array.from({ length: n }, (_, i) => [...laps3(10 + 60 * i), pass(A, 46 + 60 * i + i + 1)]).flat();
const raced = (said: string) => said.split("|").slice(2);

test("when the next race begins, the last one's whole time and best lap are told", () => {
  assert.deepEqual(raced(says(TRACK, 50, OF_3, ...races(1))), [], "until then its finish is");
  assert.deepEqual(raced(says(TRACK, 71, OF_3, ...races(1), pass(A, 70))), ["[RACE 1][TOTAL 37.00][BEST LAP 12.00]"]);
  assert.deepEqual(raced(says(TRACK, 71, OF_3, pass(A, 10), pass(B, 14), pass(C, 18), pass(A, 20.5), ...lap(20.5).slice(1), ...lap(32.5), pass(A, 44.5), pass(A, 70))), ["[RACE 1][TOTAL 34.50][BEST LAP 10.50]"]);
});

test("the best lap is that of its race, not of those before", () => {
  const slow = [...lap(70), ...lap(83), ...lap(96), pass(A, 109)];
  assert.deepEqual(raced(says(TRACK, 131, OF_3, ...races(1), ...slow, pass(A, 130))), ["[RACE 1][TOTAL 37.00][BEST LAP 12.00]", "[RACE 2][TOTAL 39.00][BEST LAP 13.00]"]);
});

test("a race without a lap that is known well enough has no best one", () => {
  const unsure = [pass(A, 10), pass(B, 14), pass(C, 18), pass(A, 22, UNSURE), ...lap(22).slice(1), pass(A, 34, UNSURE), ...lap(34).slice(1), pass(A, 46)];
  assert.deepEqual(raced(says(TRACK, 71, OF_3, ...unsure, pass(A, 70))), ["[RACE 1][TOTAL 36.00]"]);
  assert.equal(ask(TRACK, OF_3, ...unsure, pass(A, 70), ["board_rows", [71000]]).at(-1), "2", "but the room for it, as every race");
});

test("the last three races are told, in the order they were flown", () => {
  const told = (n: number) => `[RACE ${n}][TOTAL ${36 + n}.00][BEST LAP 12.00]`;
  assert.deepEqual(raced(says(TRACK, 191, OF_3, ...races(3), pass(A, 190))), [1, 2, 3].map(told));
  assert.deepEqual(raced(says(TRACK, 240, OF_3, ...races(4))), [1, 2, 3].map(told), "the fourth is told as the finish");
  assert.deepEqual(raced(says(TRACK, 251, OF_3, ...races(4), pass(A, 250))), [2, 3, 4].map(told));
  assert.deepEqual(raced(says(TRACK, 671, OF_3, ...races(11), pass(A, 670))), [9, 10, 11].map(told));
});

test("a race that is not flown to the end is none, and the result it brings back is not told twice", () => {
  const given_up = [OF_3, ...races(2), pass(A, 130), pass(B, 134), wait(170)];
  assert.equal(says(TRACK, 171, ...given_up).replace(/\|\[LAST[^|]*/, ""), "[FINISH][TIME 38.00]|[RACE 1][TOTAL 37.00][BEST LAP 12.00]");
  assert.deepEqual(raced(says(TRACK, 181, ...given_up, pass(A, 180))).length, 2);
});

test("another number of laps and another track begin at race 1 again; while a track is learned no race is told", () => {
  const two = [OF_3, ...races(2)];
  assert.deepEqual(raced(says(TRACK, 131, ...two, ["race_of", [5]], pass(A, 130))), []);
  assert.deepEqual(raced(says(TRACK, 131, ...two, ["race_learn"], pass(B, 130))), []);
  assert.deepEqual(raced(says(TRACK, 145, ...two, ["race_learn"], pass(A, 130), pass(B, 134), pass(A, 140))), []);
  assert.equal(raced(says(TRACK, 141, ...two, ["race_learn"], pass(B, 130), ["race_give_up"], pass(A, 140))).length, 2, "learning given up");
});

const news = (said: string) => said.split("|").filter((part) => part.startsWith("[NEW"));
/** Laps of so many seconds one after another, from 10 s on, the last one known 0.3 s after its end; then what is told of news so long after that. */
function newsAfter(after: number, ...laps: number[]) {
  let at = 10;
  const flown = laps.flatMap((s) => { const from = at; at += s; return [pass(A, from), pass(B, from + 2), pass(C, from + 4)]; });
  return news(says(TRACK, at + 0.3 + after, ...flown, pass(A, at)));
}
const BEST = ["[NEW BEST LAP good]"];

test("a lap shorter than the best one before is told for three seconds", () => {
  assert.deepEqual([0, 2.99, 3].map((s) => newsAfter(s, 12, 10)), [BEST, BEST, []]);
  assert.deepEqual(newsAfter(0, 12, 10, 9), BEST, "each time anew");
});

test("the first lap, one that is not shorter, and one not known well enough are no news", () => {
  for (const laps of [[12], [12, 12], [12, 13], [12, 10, 11]]) assert.deepEqual(newsAfter(0, ...laps), [], `${laps}`);
  assert.deepEqual(news(says(TRACK, 33, ...lap(10), pass(A, 22), pass(B, 25), pass(C, 28), pass(A, 32, 2), pass(B, 32.5))), [], "whether the first gate was flown is not known");
});

test("a race's last lap can be the best one too", () => {
  const of3 = ["race_of", [3]] as Cmd;
  assert.match(says(TRACK, 44.5, of3, ...lap(10), ...lap(22), ...lap(34), pass(A, 44)), /^\[FINISH\].*\|\[NEW BEST LAP good\]$/);
});
