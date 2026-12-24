// SPDX-License-Identifier: AGPL-3.0-or-later
// From where to where each simulated camera reads a gate's marker (sight.c), in metres: node test/camera/range.ts
import { rmSync } from "node:fs";
import { availableParallelism } from "node:os";
import { tmpDir } from "../../../../host/leftovers.ts";
import { CAMERAS } from "./cameras.ts";
import { buildSight, look, missing } from "./simulate.ts";

const PLACES = { "straight ahead": ["0", "0"], "40 degrees aside": ["40", "0"], "turned 45 degrees": ["0", "45"] };
const TMP = tmpDir("whoopgates-range-");
try {
  const sight = buildSight(TMP);
  const jobs = CAMERAS.filter((camera) => !missing(camera)).flatMap((camera) => [camera.good, ...camera.poor].flatMap((quality) =>
    Object.entries(PLACES).map(([place, turn]) => ({ camera, quality, place, turn }))));
  const answers: string[] = [];
  let next = 0;
  await Promise.all(Array.from({ length: availableParallelism() }, async () => {
    for (let i = next++; i < jobs.length; i = next++) answers[i] = await look(sight, 3, jobs[i].camera, jobs[i].quality, jobs[i].turn, 500, 20000);
  }));
  jobs.forEach(({ camera, quality, place }, i) => {
    const [first, last, others] = answers[i].split(" ").map(Number);
    console.log(`${camera.name}, ${quality}, ${place}: ${first ? `${first / 1000} to ${last / 1000} m` : "not read"}${others ? `, ${others} times as another marker` : ""}`);
  });
} finally { rmSync(TMP, { recursive: true, force: true }); }
