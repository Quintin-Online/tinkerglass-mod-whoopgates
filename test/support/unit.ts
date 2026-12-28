// Shared by the tests: builds the mod's sources for this machine and asks them questions.
import { execFileSync } from "node:child_process";
import { globSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import device from "../../../../contract/device.json" with { type: "json" };
import contract from "../../contract.json" with { type: "json" };
import mod from "../../mod.json" with { type: "json" };
import { built } from "./built.ts";

const HERE = dirname(fileURLToPath(import.meta.url));
export const ROOT = resolve(HERE, "../..");
const SRC = join(ROOT, "src");
/** Stands in for Android and DJI's display library. */
const ANDROID = join(HERE, "android");
const NAPA = join(ROOT, "third_party/napa");
export const PLATFORM = resolve(ROOT, "../..");
const UI = ["device/lib/ui/ui.c", "device/lib/ui/draw.c", "device/runtime/common/tgc.c"].map((f) => join(PLATFORM, f));
const PLATFORM_DIRS = ["device/sdk", "device/lib/ui", "device/runtime/common"].map((d) => join(PLATFORM, d));
const PLATFORM_INCLUDES = PLATFORM_DIRS.flatMap((d) => ["-isystem", d]);
/** How the goggles' compiler is told to do arithmetic, in all that a program is made of (host/cli/src/build.ts): mod.json has the same for each. */
const MOD_FLAGS = mod.build.bins.fly.cflags;
export const CFLAGS = [...MOD_FLAGS, "-Wall", "-Wextra", "-Wformat-security", "-Werror", "-std=gnu11", "-DTG_HOST", "-I", join(ROOT, "gen"), "-I", SRC, "-isystem", NAPA, "-isystem", ANDROID,
                       ...PLATFORM_INCLUDES];
/** The folders with all that a program of the tests is made of. */
export const SOURCES = [SRC, join(ROOT, "gen"), NAPA, HERE, join(HERE, "../camera"), ...PLATFORM_DIRS];

/** Code that is not ours, for which our warning flags are not meant; inputs: the folders it is made of. */
export const library = (name: string, flags: string[], [first, ...rest]: string[], inputs: string[]) =>
  built(name, first, ["-w", "-std=gnu11", "-shared", "-fPIC", ...flags, ...rest, "-lm", "-lpthread"], inputs);

/** as its CMakeLists.txt and mod.json have it */
export const buildNapa = () => library("libnapa.so", ["-O2", ...MOD_FLAGS], [join(NAPA, "napa_core.c")], [NAPA]);

const WRAPPED = "-Wl," + ["fsync", "realloc", "calloc", "malloc", "pthread_create", "mmap", "alarm", "tgc_sleep_ms", "setpriority", "sched_setscheduler", "pthread_mutex_unlock", "tgc_read", "napa_create_family", "napa_set_threads", "napa_detect_options"].map((f) => "--wrap=" + f).join() + ",--no-as-needed";

/** main with the mod's sources, the platform's screen toolkit and faults.c's failures; returns its path. */
function build(name: string, main: string, more: string[] = []): string {
  const ui = library("libui.so", ["-O2", ...MOD_FLAGS, "-DTG_HOST", "-Wl,--wrap=fsync", ...PLATFORM_INCLUDES], UI, PLATFORM_DIRS), theirs = [WRAPPED, buildNapa(), ui, "-lm"];
  const units = globSync("*/**/*.c", { cwd: SRC }).map((f) => join(SRC, f));
  const mod = built("libmod.so", join(HERE, "faults.c"), ["-O2", "-shared", "-fPIC", ...CFLAGS, ...units, join(ANDROID, "android.c"), ...theirs], SOURCES);
  return built(name, main, ["-O2", ...CFLAGS, ...more, WRAPPED, mod, ...theirs], SOURCES);
}

/** A program behind one of the console's rows. */
export const buildProgram = (name: "setup" | "calibrate" | "fly" | "sheets") => build(name, join(SRC, name + ".c"));
export const buildDriver = () => build("driver", join(HERE, "driver.c"));
/** The driver of the flight tests, with the simulated camera. */
export const buildFlight = () => build("flight", join(HERE, "flight.c"), ["../camera/view.c", "../camera/noise.c", "looked.c"].map((f) => join(HERE, f)));
/** The driver of the tests of how the camera turned, in a made-up room. */
export const buildSwing = () => build("swing", join(HERE, "swing.c"), [join(HERE, "../camera/noise.c")]);

/** The folder with the stand-in for DJI's display library, for LD_LIBRARY_PATH; without: a call it does not have. */
export const buildDisplay = (without = "COMPLETE") => dirname(library("libduml_hal.so", ["-I", SRC, "-D" + without], [join(ANDROID, "duml_hal.c")], [ANDROID, SRC]));
/** DJI's AR service on the goggles below root: it runs, unless props say otherwise. */
export function putAr(root: string, props: Record<string, string> = {}): void {
  mkdirSync(join(root, "props"));
  for (const [name, value] of Object.entries({ "dji.arhome_service": "1", "init.svc.dji_arhome": "running", ...props })) writeFileSync(join(root, "props", name), value);
}

/** A setting of the mod on the goggles below root, as the console saves it. */
export function putSetting(root: string, key: string, value: string): void {
  mkdirSync(join(root, device.paths.config), { recursive: true });
  writeFileSync(join(root, device.paths.config, "whoopgates.conf"), `${key}=${value}\n`);
}

/** The mod's settings there are, as the goggles have them from mod.json; env: where. */
export function putSchema(root: string): { TG_CURRENT_DIR: string } {
  const { id, config } = JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8")), dir = "/current";
  mkdirSync(join(root, dir), { recursive: true });
  writeFileSync(join(root, dir, device.files.settings), Object.entries<{ type: string; default: boolean | string; options?: string[]; label: string; live?: boolean }>(config).map(([key, f]) =>
    [f.type, id, key, typeof f.default === "boolean" ? Number(f.default) : f.default, f.label, ...(f.options ? [f.options.join("|")] : [])].join("\t") + "\n" + (f.live ? `live\t${id}\t${key}\n` : "")).join(""));
  return { TG_CURRENT_DIR: dir };
}

/** What the kernel says of a thread on the goggles below root: how long it waited for a core, ns, and how many turns on one it had (clock.c). */
export function putWaited(root: string, waited: number, turns = 3): void {
  mkdirSync(join(root, "proc/thread-self"), { recursive: true });
  writeFileSync(join(root, "proc/thread-self/schedstat"), `${turns && 5e6} ${waited} ${turns}\n`);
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
export const TWO = { gates: ["square small green left", "circle medium orange right"], keys: "rdoddrrrbdordrddrbuu" };

/** The gates' sheets as the driver writes them; dir: where to. */
export function sheets(bin: string, dir: string, gates: string[], paper: string): string {
  const file = join(dir, "sheets.pdf");
  const [said] = ask(bin, {}, ["sheets", gatesField(gates), String(contract.paper.names.indexOf(paper)), file]);
  if (said !== "written") throw new Error(`no sheets: ${said}`);
  return readFileSync(file, "latin1");
}
