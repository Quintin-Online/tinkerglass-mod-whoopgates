// message.c: what is told of learning a track, and for how long.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const LEARNING = 1, READY = 2;
type Cmd = [string, number[]];
const tell = (what: number): Cmd => ["message_tell", [what]], wait = (seen: number, ms: number, gates = 3): Cmd => ["message_wait", [seen, ms, gates]];
/** What is told after each wait, with 1 before it as long as it is not over. */
const says = (...cmds: Cmd[]) => f.ask(["message"], ...cmds).filter((s) => s);

test("nothing is told before there is something", () => assert.deepEqual(says(wait(1, 1000)), ["0 "]));

test("a message is told for three seconds, from when the pilot can see it", () => {
  assert.deepEqual(says(tell(LEARNING), wait(0, 1000), wait(0, 9000), wait(1, 10000), wait(1, 12999), wait(1, 13000), wait(1, 14000)), ["1 ", "1 ", "1 [LEARNING TRACK]", "1 [LEARNING TRACK]", "0 ", "0 "]);
  assert.deepEqual(says(tell(READY), wait(1, 10000), wait(0, 12000), wait(0, 13000), wait(1, 13100)), ["1 [TRACK READY 3 GATES good]", "1 [TRACK READY 3 GATES good]", "0 ", "0 "], "its time runs on when it is not seen");
});

test("the track is told with its gates", () => {
  assert.deepEqual(says(tell(READY), wait(1, 1000, 1), wait(1, 1100, 2), wait(1, 1200, 64)), ["1 [TRACK READY 1 GATE good]", "1 [TRACK READY 2 GATES good]", "1 [TRACK READY 64 GATES good]"]);
});

test("the next message takes the place of the last, for all of its time", () => {
  assert.deepEqual(says(tell(LEARNING), wait(1, 1000), tell(READY), wait(1, 3500), wait(1, 6499), wait(1, 6500)), ["1 [LEARNING TRACK]", "1 [TRACK READY 3 GATES good]", "1 [TRACK READY 3 GATES good]", "0 "]);
  assert.deepEqual(says(tell(LEARNING), wait(1, 1000), tell(0), wait(1, 1100)), ["1 [LEARNING TRACK]", "0 "]);
});
