// What the tests run is compiled once: every test file's process, and the next run, gets the same program.
import { execFileSync } from "node:child_process";
import { createHash } from "node:crypto";
import { existsSync, globSync, linkSync, mkdirSync, readdirSync, readFileSync, renameSync, rmSync, statSync, utimesSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { ccSanitized } from "../../../../host/testing.ts";

const KEEP_MS = 3 * 24 * 3600 * 1000;
const wait = (ms: number) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
let compiler = "";
/** With TG_TSAN=1 ThreadSanitizer is in all of it: a program ends with an error when two of its threads use something at a time without a lock. */
const threads = () => process.env.TG_TSAN === "1" ? ["-fsanitize=thread", "-g"] : [];

/** src compiled with its flags as name; inputs: the folders with all that the compiler reads for it. Returns its path,
 *  alone in a folder named after the content of all that. */
export function built(name: string, src: string, its: string[], inputs: string[], cache = join(tmpdir(), "whoopgates-built")): string {
  const flags = [...threads(), ...its];
  compiler ||= execFileSync("cc", ["--version"], { encoding: "utf8" });
  const of = createHash("sha256").update(JSON.stringify([compiler, process.env.TG_ASAN, name, src, flags]));
  for (const dir of inputs) for (const f of globSync("**/*.*", { cwd: dir }).sort()) {
    const path = join(dir, f);
    if (!f.endsWith(".ts") && statSync(path).isFile()) of.update(JSON.stringify(path)).update(createHash("sha256").update(readFileSync(path)).digest());
  }
  const dir = join(cache, of.digest("hex").slice(0, 32)), bin = join(dir, name), mine = join(dir, String(process.pid)), lock = join(dir, "lock");
  mkdirSync(dir, { recursive: true });
  const now = new Date();
  utimesSync(dir, now, now);
  while (!existsSync(bin)) {
    if (!locked(lock, mine)) { wait(20); continue; }
    try {
      if (existsSync(bin)) break;
      ccSanitized(mine, src, flags);
      renameSync(mine, bin);
    } finally {
      rmSync(mine, { force: true });
      rmSync(lock, { force: true });
    }
    prune(cache);
  }
  return bin;
}

/** Whether this process is the one to compile. The lock of a process that is gone is taken away. Should two get it that
 *  way, both compile, and the program is whole all the same: it is renamed into place. */
function locked(lock: string, mine: string): boolean {
  writeFileSync(mine, String(process.pid));
  try {
    linkSync(mine, lock);
    return true;
  } catch (e) {
    if ((e as NodeJS.ErrnoException).code !== "EEXIST") throw e;
  } finally {
    rmSync(mine, { force: true });
  }
  try {
    process.kill(Number(readFileSync(lock, "utf8")), 0);
  } catch (e) {
    if ((e as NodeJS.ErrnoException).code === "ESRCH") rmSync(lock, { force: true });
    else if (!["ENOENT", "EPERM"].includes((e as NodeJS.ErrnoException).code ?? "")) throw e;
  }
  return false;
}

/** Removes what no run has asked for in days. */
function prune(cache: string): void {
  for (const d of readdirSync(cache)) {
    const dir = join(cache, d);
    if (Date.now() - (statSync(dir, { throwIfNoEntry: false })?.mtimeMs ?? Infinity) > KEEP_MS) rmSync(dir, { recursive: true, force: true });
  }
}
