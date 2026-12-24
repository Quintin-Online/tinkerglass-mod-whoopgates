// keep.c: the lens in its file.
import assert from "node:assert/strict";
import { chmodSync, mkdtempSync, readdirSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import contract from "../../contract.json" with { type: "json" };
import { Flight, LENS, near } from "../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-keep-");
let f: Flight;
before(() => { f = new Flight(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const W = 1440, H = 1080;

test("the saved lens comes back, for a picture of any size", () => {
  const dir = mkdtempSync(join(TMP, "data-"));
  assert.equal(f.ask(["load", [W, H], dir])[0], "0");
  assert.equal(f.ask(["save", [W, H, ...LENS], dir])[0], "0");
  assert.deepEqual(readdirSync(dir), [contract.store.lens]);
  near(f.numbers("load", [W, H], dir), [1, ...LENS], 1e-5);
  assert.equal(f.ask(["load", [1920, 1080], dir])[0], "-2", "another shape of picture is another lens");
  near(f.numbers("load", [W / 2, H / 2], dir), [1, ...LENS.map((v, i) => i < 4 ? v / 2 : v)], 1e-5);
});

test("a file that is no lens is refused", () => {
  for (const bad of ["", "rubbish\n", "1440 1080 860 850 730 530 0\n", "1440 1080 0 850 730 530 0 0\n", "0 1080 860 850 730 530 0 0\n", "1440 1080 nan 850 730 530 0 0\n", "1440 1080 860 850 inf 530 0 0\n", "1440 0 860 850 730 530 0 0\n", "1440 1080 860 0 730 530 0 0\n", "1440 1080 860 850 730 530 0 0 7\n"]) {
    const dir = mkdtempSync(join(TMP, "bad-"));
    writeFileSync(join(dir, contract.store.lens), bad);
    assert.equal(f.ask(["load", [W, H], dir])[0], "-1", JSON.stringify(bad));
  }
});

test("a lens that cannot be saved is said to be", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const dir = mkdtempSync(join(TMP, "locked-"));
  chmodSync(dir, 0o555);
  try { assert.equal(f.ask(["save", [W, H, ...LENS], dir])[0], "-1"); } finally { chmodSync(dir, 0o755); }
});

test("a file that cannot be opened is not taken for none", () => {
  const file = join(TMP, "file");
  writeFileSync(file, "");
  assert.equal(f.ask(["load", [W, H], file])[0], "-1");
});
