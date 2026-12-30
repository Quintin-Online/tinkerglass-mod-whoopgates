// route.c: a race track, learned by flying it once, and its file.
import assert from "node:assert/strict";
import { chmodSync, mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-route-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("each gate comes after the ones before, until the first one is flown again", () => {
  const learn = (...flown: number[]) => f.ask(["learn", flown])[0];
  assert.equal(learn(), "not yet");
  assert.equal(learn(7), "not yet 7");
  assert.equal(learn(7, 307, 823), "not yet 7 307 823");
  assert.equal(learn(7, 307, 823, 7), "known 7 307 823");
  assert.equal(learn(7, 7), "known 7", "a track of one gate");
  assert.equal(learn(7, 307, 307, 823, 307), "not yet 7 307 823", "a gate is in it once");
});

test("a track comes back as it was saved", () => {
  const dir = mkdtempSync(join(TMP, "data-"));
  assert.equal(f.ask(["route_load", [], dir])[0], "0");
  assert.equal(f.ask(["route_save", [7, 307, 823], dir])[0], "0");
  assert.deepEqual(readdirSync(dir), [contract.store.track]);
  assert.equal(f.ask(["route_load", [], dir])[0], "1 7 307 823");
});

test("a track of every gate there is comes back as it was saved, also over another one", () => {
  const dir = mkdtempSync(join(TMP, "whole-")), file = join(dir, contract.store.track), text = Array.from({ length: contract.gate.max }, (_, i) => i + 1).join(" ") + "\n";
  writeFileSync(file, text);
  assert.deepEqual(f.ask(["route_load", [], dir], ["route_load", [], dir], ["route_save", [], dir]).map((a) => a.split(" ")[0]), ["1", "1", "0"]);
  assert.equal(readFileSync(file, "utf8"), text);
});

test("a file that is no track is refused", () => {
  const max = contract.gate.max, all = Array.from({ length: max }, (_, i) => i + 1);
  for (const bad of ["", "\n", "rubbish\n", "7 x\n", "7 0\n", "-7\n", `${max + 1}\n`, "99999999999999999999\n", "4294967303\n", "7 307 7\n", all.join(" ") + " 1\n", "7".padEnd(12 * max), "7\0 8\n"]) {
    const dir = mkdtempSync(join(TMP, "bad-"));
    writeFileSync(join(dir, contract.store.track), bad);
    assert.equal(f.ask(["route_load", [], dir])[0], "-1", JSON.stringify(bad.slice(0, 40)) + ", and leaves no gate");
  }
  const none = mkdtempSync(join(TMP, "none-")), empty = mkdtempSync(join(TMP, "empty-"));
  writeFileSync(join(empty, contract.store.track), "");
  assert.deepEqual(f.ask(["route_load", [], none], ["route_load", [], empty]).map((s) => s.split(" ")[0]), ["0", "-1"], "an empty one is not taken for none, whatever was before it");
  const file = join(TMP, "file");
  writeFileSync(file, "");
  assert.equal(f.ask(["route_load", [], file])[0], "-1", "it cannot be opened");
});

test("a track that cannot be saved is said to be", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const dir = mkdtempSync(join(TMP, "locked-"));
  chmodSync(dir, 0o555);
  try { assert.equal(f.ask(["route_save", [7], dir])[0], "-1"); } finally { chmodSync(dir, 0o755); }
});
