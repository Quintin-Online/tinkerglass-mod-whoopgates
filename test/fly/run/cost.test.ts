// cost.c: how long steps take, for the log and for drawing the gates where they will be.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-cost-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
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
  const root = mkdtempSync(join(TMP, "longest-")), log = join(root, device.paths.log);
  mkdirSync(log, { recursive: true });
  f.ask({ TG_ROOT: root }, ["follows", [2, 1, 1, 100, 98, 40, 3, 250000, 5, 4, 1, 100]]);
  assert.deepEqual([...readFileSync(join(log, device.files.log), "utf8").matchAll(/track ([\d.]+), at most (\d+) \((\d+) of work: (\d+) places, (\d+) thousand pixels\),/g)].map((m) => m.slice(1)), [["35.00", "98", "40", "3", "250"], ["1.00", "1", "1", "1", "0"]]);
});

test("the log says how many searches found a tag, and how many had rows of two pictures", () => {
  const root = mkdtempSync(join(TMP, "told-")), log = join(root, device.paths.log);
  mkdirSync(log, { recursive: true });
  // tags found, torn; each copied in 30 ms
  f.ask({ TG_ROOT: root }, ["searches", [2, 0, 0, 1, 1, 1, 0, 1, 0, 0]]);
  assert.match(readFileSync(join(log, device.files.log), "utf8"), /search 90 ms, [\d.]+\/s, each done after 120 ms, copied in 30 ms, tags in 2 of 5; rows of two pictures in 3, tags in 1/);
});

test("a thread's own time does not count what it waited", () => {
  const [slept, worked] = f.numbers("busy", [60]);
  assert.ok(slept < 20, `${slept} ms for sleeping 60`);
  assert.ok(worked >= 59, `${worked} ms for working 60`);
});
