// records.c: the file with the record of each game.
import assert from "node:assert/strict";
import { chmodSync, mkdtempSync, readdirSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-records-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const folder = () => mkdtempSync(join(TMP, "data-"));
const load = (dir: string) => f.ask(["records_load", [], dir])[0].split(" ").map(Number);
/** The number of the games there are: each has its place. */
const GAMES = 4;

test("records come back as they were saved, each game's its own", () => {
  const dir = folder(), gates = Array.from({ length: GAMES }, (_, i) => 10 + i);
  assert.equal(load(dir).length, 1 + GAMES);
  assert.deepEqual(load(dir), [0, ...gates.fill(0)], "none yet");
  const some = gates.map((_, i) => 10 + i);
  assert.equal(f.ask(["records_save", some, dir])[0], "0");
  assert.deepEqual(readdirSync(dir), [contract.store.records]);
  assert.deepEqual(load(dir), [1, ...some]);
});

test("a game that the file does not have yet has no record", () => {
  const dir = folder();
  writeFileSync(join(dir, contract.store.records), "0 0\n");
  assert.deepEqual(load(dir), [1, 0, 0, 0, 0]);
});

test("a file that has no records is refused, and there are none", () => {
  for (const bad of ["", "\n", "rubbish\n", "0 0 x\n", "0 0 -1\n", "0 0 99999999999\n", "1 2 3 4 5 6 7 8 9\n"]) {
    const dir = folder();
    writeFileSync(join(dir, contract.store.records), bad);
    assert.deepEqual(load(dir), [-1, 0, 0, 0, 0], JSON.stringify(bad));
  }
  const file = join(TMP, "file");
  writeFileSync(file, "");
  assert.equal(load(file)[0], -1, "it cannot be opened");
});

test("records that cannot be saved are said to be", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const dir = folder();
  chmodSync(dir, 0o555);
  try { assert.equal(f.ask(["records_save", [0, 0, 5, 0], dir])[0], "-1"); } finally { chmodSync(dir, 0o755); }
});
