// Shared by the tests: builds the mod's sources for this machine and asks them questions.
import { execFileSync } from "node:child_process";
import { existsSync, globSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { ccSanitized } from "../../../../host/testing.ts";
import contract from "../../contract.json" with { type: "json" };

const HERE = dirname(fileURLToPath(import.meta.url));
export const ROOT = resolve(HERE, "../..");
const SRC = join(ROOT, "src");
/** Stands in for Android and DJI's display library. */
const ANDROID = join(HERE, "android");
const NAPA = join(ROOT, "third_party/napa");
export const PLATFORM = resolve(ROOT, "../..");
const UI = ["device/lib/ui/ui.c", "device/lib/ui/draw.c", "device/runtime/common/tgc.c"].map((f) => join(PLATFORM, f));
const PLATFORM_INCLUDES = ["device/sdk", "device/lib/ui", "device/runtime/common"].flatMap((d) => ["-isystem", join(PLATFORM, d)]);
export const CFLAGS = ["-Wall", "-Wextra", "-Werror", "-std=gnu11", "-DTG_HOST", "-I", join(ROOT, "gen"), "-I", SRC, "-isystem", NAPA, "-isystem", ANDROID,
                       ...PLATFORM_INCLUDES];

/** Code that is not ours, for which our warning flags are not meant; compiled once for all programs in dir. */
export function library(dir: string, name: string, flags: string[], [first, ...rest]: string[]): string {
  const lib = join(dir, name);
  if (!existsSync(lib)) ccSanitized(lib, first, ["-w", "-std=gnu11", "-shared", "-fPIC", ...flags, ...rest, "-lm", "-lpthread"]);
  return lib;
}

/** as its CMakeLists.txt and mod.json have it */
export const buildNapa = (dir: string) => library(dir, "libnapa.so", ["-O1", "-ffp-contract=off"], [join(NAPA, "napa_core.c")]);

/** main with the mod's sources, the platform's screen toolkit and faults.c's failures; returns its path in dir. */
function build(dir: string, name: string, main: string, more: string[] = []): string {
  const bin = join(dir, name), units = globSync("*/*.c", { cwd: SRC }).map((f) => join(SRC, f));
  const ui = library(dir, "libui.so", ["-O0", "-DTG_HOST", "-Wl,--wrap=fsync", ...PLATFORM_INCLUDES], UI);
  ccSanitized(bin, main, ["-O0", ...CFLAGS, ...units, ...more, join(ANDROID, "android.c"), join(HERE, "faults.c"), "-Wl,--wrap=fsync,--wrap=realloc,--wrap=calloc,--wrap=malloc,--wrap=pthread_create,--wrap=mmap,--wrap=napa_create,--wrap=napa_set_threads,--wrap=napa_detect,--no-as-needed", buildNapa(dir), ui, "-lm"]);
  return bin;
}

/** A program behind one of the console's rows. */
export const buildProgram = (dir: string, name: "setup" | "calibrate" | "fly") => build(dir, name, join(SRC, name + ".c"));
export const buildDriver = (dir: string) => build(dir, "driver", join(HERE, "driver.c"));
/** The driver of the flight tests, with the simulated camera. */
export const buildFlight = (dir: string) => build(dir, "flight", join(HERE, "flight.c"), ["view.c", "noise.c"].map((f) => join(HERE, "../camera", f)));

/** The folder with the stand-in for DJI's display library, for LD_LIBRARY_PATH; without: a call it does not have. */
export function buildDisplay(dir: string, without = "COMPLETE"): string {
  const folder = join(dir, without);
  mkdirSync(folder, { recursive: true });
  library(folder, "libduml_hal.so", ["-I", SRC, "-D" + without], [join(ANDROID, "duml_hal.c")]);
  return folder;
}
/** DJI's AR service on the goggles below root: it runs, unless props say otherwise. */
export function putAr(root: string, props: Record<string, string> = {}): void {
  mkdirSync(join(root, "props"));
  for (const [name, value] of Object.entries({ "dji.arhome_service": "1", "init.svc.dji_arhome": "running", ...props })) writeFileSync(join(root, "props", name), value);
}

/** Which start of the goggles below root it is. */
export function putBoot(root: string, id: string): void {
  mkdirSync(join(root, "proc/sys/kernel/random"), { recursive: true });
  writeFileSync(join(root, "proc/sys/kernel/random/boot_id"), id + "\n");
}

/** One answer line per command; a command is its tab-separated fields. env: beside this process's own. */
export function ask(bin: string, env: Record<string, string>, ...cmds: string[][]): string[] {
  const out = execFileSync(bin, { env: { ...process.env, ...env }, input: cmds.map((c) => c.join("\t")).join("\n") + "\n" }).toString();
  return out.split("\n").slice(0, -1);
}

const LISTS = [contract.gate.shapes, contract.gate.sizes, contract.gate.colours, contract.gate.sides];
/** A gate, "circle medium green right", as the places of its words in the contract's lists. */
export const places = (gate: string) => gate.split(" ").map((w, i) => LISTS[i].indexOf(w));
export const gatesField = (gates: string[]) => gates.map((g) => places(g).join(" ") + ";").join("");

/** Two gates, and the joystick's way to them on the Gates screen and back to its first row: u d l r, o for OK, b for BACK. */
export const TWO = { gates: ["square small green left", "circle medium orange right"], keys: "rdoddrrrbdordrdrdrbuu" };

/** The gates' sheets as the driver writes them; dir: where to. */
export function sheets(bin: string, dir: string, gates: string[], paper: string): string {
  const file = join(dir, "sheets.pdf");
  const [said] = ask(bin, {}, ["sheets", gatesField(gates), String(contract.paper.names.indexOf(paper)), file]);
  if (said !== "written") throw new Error(`no sheets: ${said}`);
  return readFileSync(file, "latin1");
}
