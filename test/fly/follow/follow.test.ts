// follow.c: the known markers read on the panel, each in its own small part of the picture.
import assert from "node:assert/strict";
import { mkdtempSync, readFileSync, rmSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { CAMERAS } from "../../camera/cameras.ts";
import { putVideo } from "../../support/display.ts";
import { Flight, type Lens, rad } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-follow-panel-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const W = 1440, H = 1080, MARK = 4, FOV = Number(CAMERAS[0].args[1]), FOCAL = Math.hypot(W, H) / rad(FOV), LENS: Lens = [FOCAL, FOCAL, W / 2, H / 2, 0, 0], MM = 2000;
type Cmd = [string, number[]];
/** Goggles that show the marker 2 m ahead, or a grey picture. */
function goggles(marker: boolean): { TG_ROOT: string } {
  const root = mkdtempSync(join(TMP, "goggles-")), file = join(root, "picture");
  if (marker) f.ask(["marker_picture", [MARK, FOV, 0, 0, 0, MM], file]);
  putVideo(root, {}, marker ? readFileSync(file) : Buffer.alloc(W * H, 120));
  return { TG_ROOT: root };
}
const begin: Cmd = ["flight", [...LENS, W, H]], seen = (number: number, x = 0, hint = 0): Cmd => ["marker", [1000, 0, 0, 0, x, 0, MM, number, hint]];
const followed = (env: { TG_ROOT: string }, cmds: Cmd[], ...ms: number[]) => f.ask(env, begin, ...cmds, ["followed", ms]).at(-1)!.split(" ");

test("a known marker is looked for in every picture, and counted when it is read", () => {
  assert.deepEqual(followed(goggles(true), [seen(MARK)], 1020, 1040, 1060).slice(0, 2), ["3", "3"]);
  assert.deepEqual(followed(goggles(false), [seen(MARK)], 1020, 1040, 1060).slice(0, 2), ["3", "0"]);
});

test("a marker looked for in two places counts once, and one more beside it for itself", () => {
  assert.deepEqual(followed(goggles(true), [seen(MARK), seen(MARK, 700, 1), ["marker", [1120, 0, 0, 0, 700, 0, MM, MARK, 1]]], 1125).slice(0, 3), ["1", "1", "2"]);
  assert.deepEqual(followed(goggles(true), [seen(MARK), seen(MARK + 1, 700)], 1020).slice(0, 3), ["2", "1", "2"]);
});

test("how much of the picture was looked at, and for how long, is what the windows hold", () => {
  const env = goggles(true), [n, x0, y0, x1, y1] = f.ask(begin, seen(MARK), ["windows", [1020]]).at(-1)!.split(" ").map(Number);
  assert.equal(n, 1);
  assert.deepEqual(followed(env, [seen(MARK)], 1020).slice(2), ["1", String((x1 - x0) * (y1 - y0)), "timed"]);
});

test("a picture that cannot be read is no look at a marker", () => {
  const env = { ...goggles(true), FAULT_MMAP: "1" };
  assert.deepEqual(followed(env, [seen(MARK)], 1020, 1040).slice(0, 2), ["0", "0"]);
});

test("without a known marker nothing is looked at", () => assert.deepEqual(followed(goggles(true), [], 1020).slice(0, 4), ["0", "0", "0", "0"]));
