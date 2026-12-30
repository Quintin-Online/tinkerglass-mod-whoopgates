// write.c: a text in its place.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, rmSync } from "node:fs";
import { join } from "node:path";
import device from "../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { textOf } from "../support/files.ts";
import { Flight } from "../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-write-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
/** What stands in each place, and what the log has then. */
function written(...cmds: [string, number[], string?][]) {
  const root = mkdtempSync(join(TMP, "goggles-"));
  mkdirSync(join(root, device.paths.log), { recursive: true });
  const said = f.ask({ TG_ROOT: root }, ...cmds as [string, number[], string][]);
  return { said, log: textOf(join(root, device.paths.log, device.files.log)).split("\n").filter(Boolean).map((l) => l.replace(/^\S+ /, "").replace(/\[\d+\]/, "")) };
}

test("a text that has room is written, and nothing is said", () =>
  assert.deepEqual(written(["written", [10], "lap "], ["written", [7], "lap 1"], ["written", [2], ""]), { said: ["lap 10|1", "lap 17|1", "2|1"], log: [] }));

test("what has no room is cut off, and the log says it of the first such text", () =>
  assert.deepEqual(written(["written", [6], "lap 1"], ["written", [4], "later"], ["written", [1], "none"]), { said: ["lap 1|1", "lat|1", "|1"], log: ["W whoopgates a text is cut off: lap 1"] }));

test("a text that cannot be written is empty, and the log says so", () =>
  assert.deepEqual(written(["written_broken", []]), { said: ["|"], log: ["W whoopgates a text cannot be written: "] }));

