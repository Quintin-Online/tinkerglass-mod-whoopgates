// Calibrate lens with an analog camera: the page in simulated pictures that went through the Analog FPV mod's decoder.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { rmSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { Flight, type Lens, near, pagePose, ROUND, TODO } from "../support/flight.ts";
import { CAMERAS } from "./cameras.ts";
import { buildAired, missing } from "./simulate.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-aired-");
const W = 1440, H = 1080;
const { CLOSER, FURTHER, SLOWER, TAKEN } = TODO;
const camera = CAMERAS.find((c) => c.args[0] === "analog")!, skip = missing(camera);
// an ideal fisheye, as view.c's
const FOCAL = Math.hypot(W, H) / (Number(camera.args[1]) * Math.PI / 180), LENS: Lens = [FOCAL, FOCAL, W / 2, H / 2, 0, 0];
const CAMERA = [1280, 240], [across, down] = [CAMERA[0] / W, CAMERA[1] / H];
let f: Flight, aired = "";
before(() => { f = new Flight(TMP); if (!skip) aired = buildAired(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));

type Look = [string, number[], string];
/** Two pictures of it, one after the other. */
function pictures(place: number, far: number): Look[] {
  const raw = join(TMP, "camera.raw"), seen = [0, 1].map((i) => join(TMP, `${place}-${far}-${i}.raw`));
  f.ask(["page_picture", [...CAMERA, FOCAL * across, FOCAL * down, CAMERA[0] / 2, CAMERA[1] / 2, 0, 0, ...pagePose(LENS, [W, H], place, far, 0.3)], raw]);
  execFileSync(aired, [raw, camera.good, ...seen]);
  return seen.map((file, i) => ["page_seen", [i * 100], file]);
}
const answers = (said: string[]) => said.map((s) => Number(s.split(" ")[0]));

test("wherever the page is near enough for the screen, an analog picture shows enough of it", { skip }, () => {
  const wrong: string[] = [];
  let taken = 0;
  for (const place of [0, 4]) for (const far of [560, 480, 400, 340, 300, 260, 220, 200, 180]) {
    const said = answers(f.ask(["begin", [W, H]], ...pictures(place, far)).slice(1)).join();
    if (said === [SLOWER, TAKEN].join()) taken++;
    else if (said !== [CLOSER, CLOSER].join() && said !== [FURTHER, FURTHER].join()) wrong.push(`place ${place}, ${far} mm: ${said}`);
  }
  assert.deepEqual(wrong, []);
  assert.ok(taken >= 6, `taken ${taken} times`);
});

test("an analog camera's lens comes back", { skip }, () => {
  const said = f.ask(["begin", [W, H]], ...ROUND.slice(0, 6).flatMap((p) => pictures(p, 270)), ["lens"]);
  const got = said.at(-1)!.split(" ").map(Number);
  near(got.slice(0, 2), LENS.slice(0, 2), 0.02 * FOCAL, `focal length, off by ${got[6]}`);
  // this link moves the picture some 12 pixels to the right and 4 down
  near(got.slice(2, 4), [W / 2 + 12, H / 2 + 4], 12, "middle");
});