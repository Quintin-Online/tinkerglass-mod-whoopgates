// search.c: the whole picture searched on a thread of its own, at full size and at half.
import assert from "node:assert/strict";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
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

test("a picture larger than the one before is searched whole", () => {
  const root = goggles(100), larger = join(root, "larger");
  writeFileSync(larger, displayTexts({}).regcfg);
  putVideo(root, { w: 320, h: 240 });             // the same memory's upper left corner
  assert.equal(f.ask({ TG_ROOT: root }, ["searched", [320, W], larger])[0], "320 240 0 0 timed, 320 240 0 0 timed; " + FOUND + ", " + FOUND);
});
