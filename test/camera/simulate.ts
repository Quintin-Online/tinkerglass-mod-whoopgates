// Builds the simulated cameras, sight.c and aired.c, and runs them.
import { execFile } from "node:child_process";
import { existsSync } from "node:fs";
import { join, resolve } from "node:path";
import { ccSanitized } from "../../../../host/testing.ts";
import type { CAMERAS } from "./cameras.ts";
import { buildNapa, CFLAGS, library, ROOT } from "../support/unit.ts";

type Camera = (typeof CAMERAS)[number];
// the Analog FPV mod's decoder, beside this mod where the platform keeps them
const ANALOG = resolve(ROOT, "../analog/view"), HAVE_ANALOG = existsSync(ANALOG);

/** Why a camera cannot be simulated here, or false. */
export const missing = (camera: Camera) => camera.args[0] === "analog" && !HAVE_ANALOG && "needs the Analog FPV mod's checkout beside this one";

/** sight.c, with that decoder built as the mod's own test builds it; returns its path in dir. */
export const buildSight = (dir: string) => build(dir, "sight", ["view.c", "../../src/see/find.c", "../../src/print/tag.c"]);
/** aired.c, the same way. */
export const buildAired = (dir: string) => build(dir, "aired");
function build(dir: string, name: string, more: string[] = []): string {
  const bin = join(dir, name), here = (f: string) => join(import.meta.dirname, f);
  const analog = HAVE_ANALOG ? ["-DCVBS_OUT_YUV", "-isystem", ANALOG, here("air.c"), "-Wl,--no-as-needed",
    library(dir, "libanalog.so", ["-O2", "-DCVBS_OUT_YUV", "-ffp-contract=off"], ["fm_cvbs_demod.c", "iqlp.c"].map((f) => join(ANALOG, f)))] : [];
  ccSanitized(bin, here(name + ".c"), ["-O2", ...CFLAGS, ...more.map(here), here("noise.c"), ...analog, "-Wl,--no-as-needed", buildNapa(dir), "-lm"]);
  return bin;
}

/** What sight.c answers; several can run beside each other. */
export function look(sight: string, marker: number, camera: Camera, quality: string, turn: string[], from: number, to: number): Promise<string> {
  return new Promise((done, failed) => {
    execFile(sight, [String(marker), ...camera.args, quality, ...turn, String(from), String(to)], (e, out) => e ? failed(e) : done(out.trimEnd()));
  });
}
