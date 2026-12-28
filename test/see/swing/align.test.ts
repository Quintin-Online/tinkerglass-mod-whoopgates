// align.c: the turn that makes two pictures look alike.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { near, Swing } from "../../support/flight.ts";

const { before, test } = hostC;
let s: Swing;
before(() => { s = new Swing(); });

interface Look { gain?: number; lift?: number; covered?: number; guess?: number[]; without?: number; noise?: number; seed?: number; contrast?: number; counts?: [covered: number, others: number] }
const align = (turn: number[], { gain = 1, lift = 0, covered = 0, guess = [0, 0, 0], without = 0, noise = 0, seed = 1, contrast = 1, counts = [1, 1] }: Look = {}) => s.ask(["align", [...turn, gain, lift, covered, ...guess, without, noise, seed, contrast, ...counts]])[0];
const found = (turn: number[], look?: Look) => { const [x, y, z, off, sure] = align(turn, look).split(" ").map(Number); return { turn: [x, y, z], off, sure }; };
const DEGREE = Math.PI / 180;

test("a turn to the side, up, rolling, and all at once is found, and that it fits", () => {
  for (const turn of [[0, 0.05, 0], [0.05, 0, 0], [0, 0, 0.1], [0.03, -0.04, 0.05]]) {
    const is = found(turn);
    near(is.turn, turn, 0.1 * DEGREE, turn.join());
    assert.ok(is.off < 0.05 && is.sure < 0.002, `${is.off} off, ${is.sure} radians sure`);
  }
});

test("a picture that is darker or brighter tells the same turn", () => {
  for (const [gain, lift] of [[0.8, 25], [1.2, -20]]) near(found([0.03, -0.04, 0.05], { gain, lift }).turn, [0.03, -0.04, 0.05], 0.1 * DEGREE, `${gain} ${lift}`);
});

test("something bright before up to a third of the picture does not change it, and it says how much does not fit, whatever the contrast", () => {
  for (const [covered, off] of [[0, 0], [4, 0.06], [9, 0.18], [14, 0.29]]) for (const contrast of [1, 0.3]) {
    const is = found([0.03, -0.04, 0.05], { covered, contrast });
    near(is.turn, [0.03, -0.04, 0.05], 0.05 * DEGREE, `${covered} columns of 45, contrast ${contrast}`);
    near([is.off], [off], 0.02, `${covered} columns of 45, contrast ${contrast}: what does not fit`);
  }
});

test("cells that do not count are not missed", () => {
  near([found([0.03, -0.04, 0.05], { covered: 14, counts: [0, 1] }).off], [0], 0.01, "a third of the picture that is known to be something else");
  assert.equal(align([0.03, -0.04, 0.05], { counts: [0.001, 0.001] }), "none", "nothing that counts");
});

test("it says how far it may be off: about as far as noise takes it", () => {
  const turn = [0.03, -0.04, 0.05];
  for (const [noise, gain] of [[1, 1], [3, 1], [2, 0.7]]) {
    const all = Array.from({ length: 24 }, (_, i) => found(turn, { noise, gain, seed: i + 1 }));
    const off = Math.sqrt(all.reduce((sum, is) => sum + is.turn.reduce((q, a, k) => q + (a - turn[k]) ** 2, 0), 0) / all.length), sure = all.reduce((sum, is) => sum + is.sure, 0) / all.length;
    assert.ok(sure > 0.5 * off && sure < 2 * off, `noise of ${noise}: ${off} radians off, said ${sure}`);
    assert.ok(all.every((is) => is.off < 0.1), "noise is not something that does not fit");
  }
});

test("what a wide lens shows far out tells the turn too", () => {
  for (const [focal, out] of [[600, 1.1], [500, 1.3], [450, 1.45]]) {
    const [cells, off] = s.numbers("far", [focal, out, 0.03, -0.04, 0.05]);
    assert.ok(cells > 50, `${cells} cells`);
    assert.ok(off < 0.25 * DEGREE, `${off} radians off, by ${cells} cells further out than ${out} radians`);
  }
});

test("without anything to go by there is no answer", () => {
  assert.equal(align([0.03, -0.04, 0.05], { guess: [0, 2.4, 0] }), "none", "from a guess that leaves hardly anything in both pictures");
  assert.equal(align([0.03, -0.04, 0.05], { guess: [0, 1.6, 0] }), "none", "or less than a fifth of them");
  assert.equal(align([0, 0, 0], { without: 1 }), "none", "a wall of one colour");
  assert.equal(align([0, 0, 0], { without: 2 }), "none", "a lens that sees nothing");
});
