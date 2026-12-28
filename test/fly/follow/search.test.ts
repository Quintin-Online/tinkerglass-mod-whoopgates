// search.c: the whole picture searched on a thread of its own, at full size and at half.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import device from "../../../../../contract/device.json" with { type: "json" };
import contract from "../../../contract.json" with { type: "json" };
import { CAMERAS } from "../../camera/cameras.ts";
import { displayTexts, putVideo } from "../../support/display.ts";
import { Flight, rad } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-search-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const W = 1440, H = 1080, MARK = 4, FOV = Number(CAMERAS[0].args[1]), FOCAL = Math.hypot(W, H) / rad(FOV);

/** Goggles whose panel shows a marker so many pixels wide, in the middle of the picture. */
function goggles(side: number): string {
  const root = mkdtempSync(join(TMP, "goggles-")), file = join(root, "picture");
  f.ask(["marker_picture", [MARK, FOV, 0, 0, 0, FOCAL * contract.gate.marker_mm / side], file]);
  putVideo(root, {}, readFileSync(file));
  return root;
}
const FOUND = "1440 1080 1 4 timed";

test("a marker nearby is found at both sizes, one far away at full size alone", () => {
  assert.equal(f.ask({ TG_ROOT: goggles(100) }, ["searched", [W]])[0], FOUND + ", " + FOUND);
  assert.equal(f.ask({ TG_ROOT: goggles(14) }, ["searched", [W]])[0], FOUND + ", 1440 1080 0 0 timed");
});

test("the search leaves the core to others for most of the time, with a picture and without", () => {
  const share = (root: string) => f.ask({ TG_ROOT: root }, ["search_share", [1500]])[0].split(" ").map(Number), none = goggles(100);
  putVideo(none, { on: false });
  const [busy, seen] = share(goggles(100)), [idle, any] = share(none);
  assert.ok(busy <= contract.fly.search_pct + 10 && seen === 1, `${busy} %`);          // a machine with much to do only makes it less
  assert.ok(idle <= 15 && any === 0, `${idle} % without a picture`);
});

test("without a thread or memory for it there is no search, and the log says so once; without a panel it has said that", () => {
  const why = (root: string, env: Record<string, string> = {}) => {
    mkdirSync(join(root, device.paths.log), { recursive: true });
    assert.equal(f.ask({ TG_ROOT: root, ...env }, ["search_share", [1]])[0], "none");
    return readFileSync(join(root, device.paths.log, device.files.log), "utf8").trim().split("\n").map((l) => /\] (.*)/.exec(l)![1]);
  };
  for (const env of [{ FAULT_THREAD: "1" }, { FAULT_FINDER: "1" }]) assert.deepEqual(why(goggles(100), env), ["cannot search the picture: no memory or no thread"]);
  const no_memory = mkdtempSync(join(TMP, "none-"));
  putVideo(no_memory, { on: false });
  const none = why(no_memory);
  assert.ok(none.length === 1 && /cannot open the panel's memory/.test(none[0]), none.join());
});

test("a picture larger than the one before is searched whole", () => {
  const root = goggles(100), larger = join(root, "larger");
  writeFileSync(larger, displayTexts({}).regcfg);
  putVideo(root, { w: 320, h: 240 });             // the same memory's upper left corner
  assert.equal(f.ask({ TG_ROOT: root }, ["searched", [320, W], larger])[0], "320 240 0 0 timed, 320 240 0 0 timed; " + FOUND + ", " + FOUND);
});
