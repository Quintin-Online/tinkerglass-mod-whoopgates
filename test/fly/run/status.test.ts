// status.c: what Home and the mod's page say.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, rmSync } from "node:fs";
import { join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { textOf } from "../../support/files.ts";
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-status-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
type Said = [value: string, detail: string, ended?: number];

/** Says one after another: whether each was written, what is in the file then, and what the log was told. */
function say(...all: Said[]) {
  const root = mkdtempSync(join(TMP, "goggles-")), file = join(root, "status");
  mkdirSync(join(root, device.paths.log), { recursive: true });
  const written = f.ask({ TG_ROOT: root }, ...all.map(([value, detail, ended = 0]) => ["status", [ended], file, value, detail] as [string, number[], string, string, string]));
  return { written, file: textOf(file), log: [...textOf(join(root, device.paths.log, device.files.log)).matchAll(/Show gates: (.*)/g)].map((m) => m[1]) };
}

test("it is written only when something in it is new: it is on flash, and said for every picture", () => {
  assert.deepEqual(say(["On", "a"], ["On", "a"], ["On", "b"], ["On", "b"], ["Off", "b"], ["On", "b"]).written, ["written", "not written", "written", "not written", "written", "written"]);
});

test("the log is told of another value, not of another detail", () => assert.deepEqual(say(["On", "a"], ["On", "b"], ["No picture", "b"], ["On", "b"]).log, ["On", "No picture", "On"]));

test("a text that is too long is cut off, not written past its room", () => {
  const { file } = say(["On", "x".repeat(2000)]);
  assert.equal(file.length, 511);
  assert.match(file, /tone=green\nvalue=On\ndetail=x+$/);
});

test("it counts while this program runs, or stays after its end", () => {
  assert.match(say(["On", "a"]).file, /^pid=\d+\n(start=\d+\n)?tone=green\nvalue=On\ndetail=a\nshort=On\n$/);
  const ended = say(["Not enough memory", "See the log", 1]);
  assert.equal(ended.file, "tone=green\nvalue=Not enough memory\ndetail=See the log\nshort=Not enough memory\n");
  assert.deepEqual(ended.log, []);
});
