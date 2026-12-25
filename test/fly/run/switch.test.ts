// switch.c: one Show gates at a time, and what a killed one left behind.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { linuxC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { putBoot } from "../../support/unit.ts";

const { after, before, test } = linuxC;
const TMP = tmpDir("whoopgates-switch-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const GONE = 999999999;          // over the kernel's highest pid (proc(5), pid_max)
function goggles(boot?: string) {
  const root = mkdtempSync(join(TMP, "goggles-")), file = join(root, "state");
  if (boot) putBoot(root, boot);
  return { root, file, says: () => f.ask({ TG_ROOT: root }, ["switch", file])[0], on: () => f.ask({ TG_ROOT: root }, ["switch_on", file])[0] };
}

test("without the file none runs and none was killed", () => assert.equal(goggles("one").says(), "0 0"));

test("a program that runs is found, and is not a killed one", () => {
  const g = goggles("one");
  writeFileSync(g.file, `pid=${process.pid}\nboot=one\n`);
  assert.equal(g.says(), `${process.pid} 0`);
});

test("one that left its file was killed, until the goggles are started again", () => {
  const g = goggles("one");
  assert.equal(g.on(), "0");
  assert.match(readFileSync(g.file, "utf8"), /^pid=\d+\nstart=\d+\nboot=one\n$/);
  assert.equal(g.says(), "0 1");
  putBoot(g.root, "two");
  assert.equal(g.says(), "0 0");
});

test("when it cannot be told in which start of the goggles, none was killed", () => {
  const g = goggles();
  assert.equal(g.on(), "0");
  assert.equal(g.says(), "0 0");
  writeFileSync(g.file, `pid=${GONE}\n`);
  putBoot(g.root, "one");
  assert.equal(g.says(), "0 0");
});

test("a file that cannot be written is said to be", () => {
  const g = goggles("one");
  mkdirSync(g.file);
  assert.equal(g.on(), "-1");
  assert.equal(g.says(), "0 0");
});
