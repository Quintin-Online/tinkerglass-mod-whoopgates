// number.c: whole numbers from a text.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
/** The numbers of a text one after the other, and what is left of it. */
const read = (text: string, least = -9e15, most = 9e15) => f.ask(["whole", [least, most], text])[0].split("|").map((s) => s.trimEnd());

test("the numbers of a text come one after the other, and then what is none", () => {
  assert.deepEqual(read("7 12   -3;4"), ["7 12 -3", ";4"]);
  assert.deepEqual(read("007x"), ["7", "x"]);
  assert.deepEqual(read("5"), ["5", ""]);
});

test("where there is no number there is none, and the text stays", () => {
  for (const none of ["x", "", "-", " x", "; 1"]) assert.deepEqual(read(none).map((s) => s.trim()), ["", none.trim()], JSON.stringify(none));
});

test("a number that is too small or too large is refused, also one no computer has room for", () => {
  assert.deepEqual(read("0", 0, 9), ["0", ""]);
  assert.deepEqual(read("9", 0, 9), ["9", ""]);
  for (const other of ["-1", "10", "9".repeat(30), "-" + "9".repeat(30)]) assert.deepEqual(read(other, 0, 9), ["", other]);
  for (const huge of ["9".repeat(30), "-" + "9".repeat(30)]) assert.deepEqual(read(huge, -(2 ** 63), 2 ** 62), ["", huge]);
});
