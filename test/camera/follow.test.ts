// Show gates with an analog camera: a gate's marker in simulated pictures that went through the Analog FPV mod's decoder
// is found by the search from two metres, and followed from there on.
import assert from "node:assert/strict";
import { readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import contract from "../../contract.json" with { type: "json" };
import { Flight, type Lens, rad } from "../support/flight.ts";
import { CAMERAS } from "./cameras.ts";
import { air, buildAired, missing } from "./simulate.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-follow-");
const W = 1440, H = 1080, MARK = 4, PICTURES = 4;
const camera = CAMERAS.find((c) => c.args[0] === "analog")!, skip = missing(camera), FOV = Number(camera.args[1]);
const FOCAL = Math.hypot(W, H) / rad(FOV), LENS: Lens = [FOCAL, FOCAL, W / 2, H / 2, 0, 0];
let f: Flight, aired = "";
before(() => { f = new Flight(); if (!skip) aired = buildAired(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("a marker on a dim sheet with something bright beside it is read when it is followed, as it is in the whole picture", () => {
  const file = join(TMP, "beside.raw"), missed: string[] = [];
  for (let mm = 500; mm <= 1500; mm += 100) {
    const size = FOCAL * contract.gate.marker_mm / mm, bright = W / 2 - 0.75 * size;      // the sheet ends a quarter of the marker beside it
    f.ask(["marker_picture", [MARK, FOV, 0, 0, 0, mm], file]);
    writeFileSync(file, readFileSync(file).map((v, i) => i % W < bright ? 200 : 20 + v * 50 / 255));
    const [n, x0, y0, x1, y1] = f.ask(["flight", [...LENS, W, H]], ["marker", [0, 0, 0, 0, 0, 0, mm, MARK]], ["windows", [40]]).at(-1)!.split(" ").map(Number);
    assert.equal(n, 1);
    const [whole, followed] = f.ask(["find", [W, H, 0, 0, W, H], file], ["find", [W, H, x0, y0, x1, y1], file]);
    assert.equal(whole, String(MARK), `${mm} mm`);
    if (followed !== whole) missed.push(`${mm} mm`);
  }
  assert.deepEqual(missed, []);
});

test("a gate's marker is found from two metres and followed all the way in, straight ahead and aside", { skip }, async () => {
  const missed: string[] = [];
  for (const cnr of [camera.good, "10"]) for (const aside of [0, 40]) await Promise.all([2000, 1750, 1500, 1250, 1000, 750, 500].map(async (mm) => {
    const raw = join(TMP, `${mm}.raw`), seen = Array.from({ length: PICTURES }, (_, i) => join(TMP, `${mm}-${i}.raw`));
    f.ask(["marker_picture", [MARK, FOV, 0, aside, 0, mm, 1280, 240], raw]);
    await air(aired, raw, cnr, seen);
    const [n, x0, y0, x1, y1] = f.ask(["flight", [...LENS, W, H]], ["marker", [0, 0, rad(aside), 0, mm * Math.sin(rad(aside)), 0, mm * Math.cos(rad(aside)), MARK]], ["windows", [40]]).at(-1)!.split(" ").map(Number);
    assert.equal(n, 1);
    for (const file of seen) {
      const [searched, followed] = f.ask(["find", [W, H, 0, 0, W, H], file], ["find", [W, H, x0, y0, x1, y1], file]);
      if (searched !== String(MARK) || followed !== String(MARK)) missed.push(`${cnr} dB, ${aside} degrees, ${mm} mm: "${searched}" "${followed}"`);
    }
  }));
  assert.deepEqual(missed, []);
});

test("a turned marker in an analog camera's picture is read turned as it is", { skip }, async () => {
  const wrong: string[] = [];
  await Promise.all([-45, -30, 30, 45].map(async (turned) => {
    const raw = join(TMP, `turned${turned}.raw`), seen = Array.from({ length: PICTURES }, (_, i) => join(TMP, `turned${turned}-${i}.raw`));
    f.ask(["marker_picture", [MARK, FOV, 0, 0, turned, 2250, 1280, 240], raw]);     // from further away its two tilts look the same
    await air(aired, raw, camera.good, seen);
    for (const file of seen) {
      const off = f.numbers("stands", [W, H, ...LENS], file)[1] / rad(1) - turned;
      if (!(Math.abs(off) < 10)) wrong.push(`${turned} degrees: ${off.toFixed(0)} off`);
    }
  }));
  assert.deepEqual(wrong, []);
});
