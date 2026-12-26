// Builds the simulated cameras, sight.c and aired.c, and runs them.
import { execFile } from "node:child_process";
import { existsSync } from "node:fs";
import { join, resolve } from "node:path";
import { promisify } from "node:util";
import type { CAMERAS } from "./cameras.ts";
import { built } from "../support/built.ts";
import { buildNapa, CFLAGS, library, ROOT, SOURCES } from "../support/unit.ts";

type Camera = (typeof CAMERAS)[number];
// the Analog FPV mod's decoder, beside this mod where the platform keeps them
const ANALOG = resolve(ROOT, "../analog/view"), HAVE_ANALOG = existsSync(ANALOG), ANALOG_SOURCES = [ANALOG, resolve(ROOT, "../analog/gen")];

/** Why a camera cannot be simulated here, or false. */
export const missing = (camera: Camera) => camera.args[0] === "analog" && !HAVE_ANALOG && "needs the Analog FPV mod's checkout beside this one";

/** sight.c, with that decoder built as the mod's own test builds it; returns its path. */
export const buildSight = () => build("sight", ["view.c", "../../src/see/markers/find.c", "../../src/see/picture/half.c", "../../src/print/tag.c"]);
/** aired.c, the same way. */
export const buildAired = () => build("aired");
function build(name: string, more: string[] = []): string {
  const here = (f: string) => join(import.meta.dirname, f);
  const analog = HAVE_ANALOG ? ["-DCVBS_OUT_YUV", "-isystem", ANALOG, here("air.c"), "-Wl,--no-as-needed",
    library("libanalog.so", ["-O2", "-DCVBS_OUT_YUV", "-ffp-contract=off"], ["fm_cvbs_demod.c", "iqlp.c"].map((f) => join(ANALOG, f)), ANALOG_SOURCES)] : [];
  return built(name, here(name + ".c"), ["-O2", ...CFLAGS, ...more.map(here), here("noise.c"), ...analog, "-Wl,--no-as-needed", buildNapa(), "-lm"], HAVE_ANALOG ? [...SOURCES, ...ANALOG_SOURCES] : SOURCES);
}

/** raw, a camera's 1280 x 240 picture, as so many the panel shows after analog video (aired.c); several can run beside each other. */
export const air = (aired: string, raw: string, cnr: string, seen: string[]) => promisify(execFile)(aired, [raw, cnr, ...seen]);

/** What sight.c answers; several can run beside each other. */
export function look(sight: string, marker: number, camera: Camera, quality: string, turn: string[], from: number, to: number): Promise<string> {
  return new Promise((done, failed) => {
    execFile(sight, [String(marker), ...camera.args, quality, ...turn, String(from), String(to)], (e, out) => e ? failed(e) : done(out.trimEnd()));
  });
}
