// built.ts: what the tests run is compiled once for all of them.
import assert from "node:assert/strict";
import { execFile, spawnSync } from "node:child_process";
import { chmodSync, existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, utimesSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { promisify } from "node:util";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";

const { after, test } = hostC;
const TMP = tmpDir("whoopgates-built-");
after(() => rmSync(TMP, { recursive: true, force: true }));

/** A program of two files, and a compiler that notes each time it is asked to compile, and takes so many seconds longer. */
function sources(slow = 0) {
  const dir = mkdtempSync(join(TMP, "sources-")), src = join(dir, "src"), cache = join(dir, "cache"), notes = join(dir, "notes"), tools = join(dir, "tools");
  for (const d of [src, cache, tools]) mkdirSync(d);
  writeFileSync(notes, "");
  writeFileSync(join(src, "says.h"), '#define SAYS "one"\n');
  writeFileSync(join(src, "main.c"), '#include <stdio.h>\n#include "says.h"\nint main(void) { return puts(SAYS) < 0; }\n');
  const cc = spawnSync("sh", ["-c", "command -v cc"], { encoding: "utf8" }).stdout.trim();
  writeFileSync(join(tools, "cc"), `#!/bin/sh\ncase "$1" in --version) ;; *) echo asked >> '${notes}'; sleep ${slow} ;; esac\nexec '${cc}' "$@"\n`);
  chmodSync(join(tools, "cc"), 0o755);
  const env: Record<string, string | undefined> = { ...process.env, TG_ASAN: "", TG_TSAN: "", PATH: `${tools}:${process.env.PATH}` };
  const code = (flags: string[]) => `import { built } from ${JSON.stringify(join(import.meta.dirname, "built.ts"))};
    process.stdout.write(built("says", ${JSON.stringify(join(src, "main.c"))}, ${JSON.stringify(flags)}, [${JSON.stringify(src)}], ${JSON.stringify(cache)}));`;
  /** Another test file's process asks for it; the path it gets. */
  const ask = async (...flags: string[]) => (await promisify(execFile)(process.execPath, ["--input-type=module-typescript", "-e", code(flags)], { env })).stdout;
  return { src, cache, env, ask, compiled: () => readFileSync(notes, "utf8").split("\n").length - 1 };
}
const says = (bin: string) => spawnSync(bin, { encoding: "utf8" }).stdout.trim();

test("test files that ask at the same time get one program, compiled once, and so does the next run", async () => {
  const s = sources(0.3), bins = await Promise.all([s.ask(), s.ask(), s.ask(), s.ask()]);
  assert.equal(new Set(bins).size, 1);
  assert.equal(says(bins[0]), "one");
  assert.equal(await s.ask(), bins[0]);
  assert.equal(s.compiled(), 1);
});

test("a changed header or flag compiles it anew", async () => {
  const s = sources(), first = await s.ask();
  writeFileSync(join(s.src, "says.h"), '#define SAYS "two"\n');
  const second = await s.ask();
  assert.deepEqual([first, second].map(says), ["one", "two"]);
  assert.notEqual(await s.ask("-O1"), second);
  assert.equal(s.compiled(), 3);
});

test("with sanitizers it is another program", async () => {
  const s = sources(), plain = await s.ask();
  Object.assign(s.env, { TG_ASAN: "1" });
  const memory = await s.ask();
  Object.assign(s.env, { TG_ASAN: "", TG_TSAN: "1" });
  assert.equal(new Set([plain, memory, await s.ask()]).size, 3);
});

test("with TG_TSAN two threads that use something at a time without a lock end the program with an error", async () => {
  const s = sources(), run = async () => spawnSync(await s.ask("-lpthread"), { encoding: "utf8" });
  writeFileSync(join(s.src, "main.c"), `#include <pthread.h>
static int n;
static void *more(void *none) { for (int i = 0; i < 1000; i++) n++; return none; }
int main(void) { pthread_t t; pthread_create(&t, 0, more, 0); more(0); return pthread_join(t, 0); }
`);
  assert.equal((await run()).status, 0);
  Object.assign(s.env, { TG_TSAN: "1" });
  const found = await run();
  assert.notEqual(found.status, 0);
  assert.match(found.stderr, /ThreadSanitizer: data race/);
});

test("sources that do not compile are an error each time, and compile once they are right", async () => {
  const s = sources(), right = readFileSync(join(s.src, "main.c"), "utf8");
  writeFileSync(join(s.src, "main.c"), "wrong\n");
  for (let i = 0; i < 2; i++) await assert.rejects(s.ask(), /main\.c/);
  writeFileSync(join(s.src, "main.c"), right);
  assert.equal(says(await s.ask()), "one");
});

test("a run that was killed while it compiled does not hold up the next", async () => {
  const s = sources(), bin = await s.ask(), gone = spawnSync("true").pid;
  rmSync(bin);
  writeFileSync(join(bin, "../lock"), String(gone));
  assert.equal(says(await s.ask()), "one");
});

test("what no run has used for days is removed", async () => {
  const s = sources(), old = join(await s.ask(), ".."), days = new Date(Date.now() - 4 * 24 * 3600 * 1000);
  utimesSync(old, days, days);
  const now = join(await s.ask("-O1"), "..");
  assert.deepEqual([old, now].map((d) => existsSync(d)), [false, true]);
  assert.equal(readdirSync(s.cache).length, 1);
});
