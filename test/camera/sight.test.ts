// Can a drone's camera read a gate's marker? In simulated pictures (view.c; analog
// ones through the Analog FPV mod's decoder, air.c) with find.c, at a few distances.
// How far each camera reaches: node test/camera/range.ts, which takes over a minute.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { CAMERAS } from "./cameras.ts";
import { buildSight, look, missing } from "./simulate.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-sight-");
const NEAR = 1000, FAR = 20000;         // mm
let seen: { near: string; far: string }[] = [];
before(async () => {
  const sight = buildSight(TMP), at = (camera: (typeof CAMERAS)[number], i: number, mm: number) => look(sight, i + 1, camera, camera.good, ["0", "0"], mm, mm);
  // all beside each other: a picture takes a while
  seen = await Promise.all(CAMERAS.map(async (camera, i) => {
    if (missing(camera)) return { near: "", far: "" };
    const [near, far] = await Promise.all([at(camera, i, NEAR), at(camera, i, FAR)]);
    return { near, far };
  }));
});
after(() => rmSync(TMP, { recursive: true, force: true }));

CAMERAS.forEach((camera, i) => {
  const skip = missing(camera);
  test(`${camera.name}: reads a gate's marker from one metre`, { skip }, () => { assert.equal(seen[i].near, `${NEAR} ${NEAR} 0`); });
  test(`${camera.name}: from too far away a marker is not read, and not taken for another`, { skip }, () => { assert.equal(seen[i].far, "0 0 0"); });
});
