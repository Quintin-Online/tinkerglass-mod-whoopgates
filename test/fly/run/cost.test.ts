// cost.c: how long steps take, for the log and for drawing the gates where they will be.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { putWaited } from "../../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-cost-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
/** Goggles whose kernel says what a thread has waited for a core, ns; without: it does not. */
function goggles(waited?: number): string {
  const root = mkdtempSync(join(TMP, "goggles-"));
  mkdirSync(join(root, device.paths.log), { recursive: true });
  if (waited !== undefined) putWaited(root, waited);
  return root;
}
/** What a command of the driver writes to the log. */
function told(command: string, numbers: number[], root = goggles()): string[] {
  const file = join(root, device.paths.log, device.files.log);
  rmSync(file, { force: true });
  f.ask({ TG_ROOT: root }, [command, numbers]);
  return readFileSync(file, "utf8").trimEnd().split("\n");
}
/** what a step usually takes after it took so long, each time */
const usual = (...took: number[]) => f.ask(["usual", took])[0].split(" ").map(Number);

test("what a step usually takes: known from the first time on, and one slow time changes little", () => {
  assert.deepEqual(usual(12), [12]);
  assert.ok(Math.abs(usual(...Array(30).fill(12)).at(-1)! - 12) < 0.01);
  assert.ok(usual(...Array(30).fill(12), 100).at(-1)! < 25);
  assert.ok(usual(12, ...Array(30).fill(20)).at(-1)! > 19, "but it follows");
});

test("telling the log does not forget it", () => {
  const [before, after] = f.ask(["usual", [12, 12]], ["usual_told", []]).map(Number);
  assert.equal(before, 12);
  assert.equal(after, 12);
});

test("a marker looked for in two places counts once, and as read when it was in either", () => {
  const markers = (...places: [again: number, there: number][]) => f.ask(["markers", [places.length, ...places.flat()]])[0];
  assert.equal(markers([0, 1], [0, 0], [0, 1]), "3 2");
  assert.equal(markers([0, 1], [1, 1]), "1 1");
  assert.equal(markers([0, 0], [1, 1]), "1 1");
  assert.equal(markers([0, 1], [1, 0], [0, 0], [1, 0]), "2 1");
});

test("the log says of the longest following how long it took, how much of that was work, and on what, anew in every line", () => {
  const lines = told("follows", [2, 1, 1, 100, 98, 40, 3, 250000, 5, 4, 1, 100]);
  assert.deepEqual([...lines.join("\n").matchAll(/track ([\d.]+), at most (\d+) \((\d+) of work: (\d+) places, (\d+) thousand pixels\),/g)].map((m) => m.slice(1)), [["35.00", "98", "40", "3", "250"], ["1.00", "1", "1", "1", "0"]]);
});

test("the log says how many searches found a tag, and how many had rows of two pictures", () => {
  // tags found, torn; and three at half size, one with a tag
  assert.match(told("searches", [2, 0, 0, 1, 1, 1, 0, 1, 0, 0])[1], / searches at full size: [45]\.\d\/s of 90 ms, done after 120, copied in 30, tags in 2 of 5, rows of two pictures in 3, of these with tags 1; at half: [23]\.\d\/s of 40 ms, done after 50, copied in 10, tags in 1 of 3/);
});

test("the log says of pictures with a gate how many there were, how long they took, and how much of it was waiting for a core", () => {
  const gate = (...pictures: number[]) => {
    const lines = told("with_gate", pictures).filter((l) => l.includes("with a gate:"));
    assert.ok(lines.length < 2, "counted anew after a line");
    return lines[0]?.replace(/.* with a gate/, "with a gate");
  };
  assert.match(gate(10, 6, 3, 30, 8, 21) ?? "", /^with a gate: (2\.0|1\.9|1\.8) pictures\/s of 20\.00 ms, 7\.00 of work, 12\.00 waiting for a core, 1 longer than 17 ms$/);
  assert.match(gate(10, 6, 3, 30, 8, -1) ?? "", / 3\.00 waiting for a core/, "of the pictures it is known of");
  assert.match(gate(17, 6, 3) ?? "", / 0 longer than 17 ms$/);
  assert.match(gate(10, 6, -1) ?? "", /10\.00 ms, 6\.00 of work, 0 longer than 17 ms$/, "where the kernel does not tell what was waited");
  assert.equal(gate(), undefined);
});

/** A picture that takes so long, asleep: as the driver's round has it. */
const round = (gates: number, ms: number, env: Record<string, string>, debug = 1) => f.ask(env, ["round", [gates, ms, debug]])[0].split(" ").map(Number);

test("a picture's time is counted in all, and with a gate for itself too", () => {
  const [none, whole, work] = round(0, 30, { TG_ROOT: goggles() });
  assert.ok(none === 0 && whole >= 30 && work < 15, `${none} ${whole} ${work}`);
  const [one, all, busy, ms, of, known] = round(1, 30, { TG_ROOT: goggles() });
  assert.deepEqual([one, ms, of, known], [1, all, busy, 0], "what it waited is not known");
  assert.deepEqual(round(1, 1, { TG_ROOT: goggles(12e6) }).slice(-2), [1, 0], "only what it waited meanwhile");
  assert.deepEqual(round(1, 1, { TG_ROOT: goggles(12e6) }, 0).slice(-2), [0, 0], "not asked for without the setting Debug log: it takes time");
});

test("a picture's time holds all that is counted as work or waiting", () => {
  const [, whole] = round(1, 1, { TG_ROOT: goggles(), SLOW_SCHEDSTAT: "30" });
  assert.ok(whole >= 60, `${whole} ms, though reading what was waited took 30 at its begin and 30 at its end`);
});

test("the log says how long the thread waited for a core in all, also between pictures", () => {
  const each = (before: number, root: string, seconds = 1) => told("queued", [before, seconds], root).filter((l) => l.includes("pictures/s,")).map((l) => /; waited for a core ([\d.]+) ms\/s/.exec(l)?.[1]).map((ms) => ms && Math.round(Number(ms) / 10));
  assert.deepEqual(each(100, goggles()), [undefined, undefined], "the kernel does not tell");
  assert.deepEqual(each(100, goggles(600e6)), [50, 0]);
  assert.deepEqual(each(100, goggles(600e6), 5), [10, 0], "a second");
  assert.deepEqual(each(-1, goggles(600e6)), [undefined, 0], "not known before");
});

test("with the setting Debug log it says what the work on a picture with a gate went into", () => {
  const parts = (debug: number, gates: number) => told("parts", [debug, gates, 20]).filter((l) => l.includes("ms of work")).map((l) => l.replace(/.* with a gate, /, ""));
  const [line, ...more] = parts(1, 1), ms = [...(line ?? "").matchAll(/([a-z ]+) (\d+\.\d\d)[,;]/g)].map((m) => [m[1].replace(/^ms of work: /, "").trim(), Number(m[2])] as const);
  assert.deepEqual([more, ms.map(([name]) => name)], [[], ["turn", "copy in", "read", "hold", "wipe", "tubes", "copy out", "push"]], line);
  for (const [name, took] of ms) assert.ok(name === "tubes" ? took >= 19 && took < 25 : took < 1, `${name} ${took}`);       // the driver works 20 ms on the tubes of each of two pictures
  assert.match(line, /push \d\.\d\d; memory fetched \d{1,3} times, 0 of them from storage$/, "since the last line, not since the program began");
  assert.deepEqual([parts(1, 0), parts(0, 1)], [[], []]);
  const turns = (debug: number, gates: number) => told("parts", [debug, gates, 20]).filter((l) => l.includes("camera's turn")).map((l) => l.replace(/.*the camera/, "the camera"));
  assert.deepEqual([turns(1, 1), turns(1, 0), turns(0, 1)], [["the camera's turn was not known in 1 of 2 pictures"], ["the camera's turn was not known in 1 of 2 pictures"], []], "of all pictures, with a gate or not");
});

test("the log begins to count at the start, then has a line a minute, or every ten seconds with the setting Debug log", () => {
  const due = (since: number, now: number, debug: number) => f.ask(["due", [since, now, debug]])[0];
  assert.deepEqual([due(0, 70000, 0), due(0, 70000, 1)], ["1", "1"]);
  assert.deepEqual([59999, 60000].map((ms) => due(5000, 5000 + ms, 0)), ["0", "1"]);
  assert.deepEqual([9999, 10000].map((ms) => due(5000, 5000 + ms, 1)), ["0", "1"]);
});

test("no line of the log is so long that it is cut", () => {
  const root = goggles(9e12);
  writeFileSync(join(root, "proc/stat"), "cpu 1 0 0 9 0 0 0\n");
  const lines = told("most", [], root);
  assert.equal(lines.length, 5);
  for (const l of lines) assert.ok(l.length < device.limits.log_line - 1 && /cores idle 100 %; waited for a core [\d.]+ ms\/s$|longer than 17 ms$|from storage$|not known in 0 of 600 pictures$|at half: .* tags in 600 of 600$/.test(l), `${l.length}: ${l}`);
});
