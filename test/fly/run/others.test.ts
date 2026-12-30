// others.c: what the goggles' real-time threads do meanwhile.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { availableParallelism, cpus } from "node:os";
import { join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-others-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

/** proc(5), /proc/pid/task/tid/stat: 14 and 15 are its time, in hundredths of a second, 40 its real-time priority, 41 its policy. */
const stat = (tid: number, name: string, ticks: number, priority: number, policy: number) =>
  name.endsWith("\n") ? `${tid} (${name}` : `${tid} (${name}) S ${Array(10).fill(0).join(" ")} ${ticks - Math.floor(ticks / 3)} ${Math.floor(ticks / 3)} ${Array(24).fill(0).join(" ")} ${priority} ${policy} 0\n`;
type Thread = [pid: number, tid: number, name: string, before: number, after: number, priority: number, policy: number];
const told = (...threads: Thread[]) => timed(...threads).line;
/** The line, and the longest it can have been between the two looks, ms: at least 200. */
function timed(...threads: Thread[]): { line: string; most: number } {
  const root = mkdtempSync(join(TMP, "goggles-")), log = join(root, device.paths.log), then = join(root, "then");
  mkdirSync(log, { recursive: true });
  for (const [pid, tid, name, was, is, priority, policy] of threads) for (const [at, ticks] of [[join(root, "proc"), was], [then, is]] as const) {
    if (ticks < 0) continue;
    mkdirSync(join(at, String(pid), "task", String(tid)), { recursive: true });
    writeFileSync(join(at, String(pid), "task", String(tid), "stat"), stat(tid, name, ticks, priority, policy));
  }
  const most = Number(f.ask({ TG_ROOT: root }, ["others", [200], join(root, "proc"), then])[0]);         // a fifth of a second goes by, and proc says what then holds
  return { line: readFileSync(join(log, device.files.log), "utf8").trimEnd().replace(/^.*?\] /, ""), most };
}

test("the log says which real-time threads worked most meanwhile, with their priority, the first two scheduling policies of that kind alone", () => {
  const { line, most } = timed([10, 10, "radio", 100, 130, 40, 1], [10, 11, "work (2)", 5, 15, 36, 2], [20, 20, "ordinary", 0, 90, 0, 0], [30, 30, "idle", 7, 7, 50, 1]);
  const [, radio, work] = (/^real-time threads, ms\/s: radio 40 (\d+), work \(2\) 36 (\d+); may use \d+ of \d+ cores$/.exec(line) ?? assert.fail(line)).map(Number);
  for (const [rate, did] of [[radio, 300], [work, 100]]) assert.ok(rate <= did / 0.2 && rate >= Math.floor(did / (most / 1000)), `${line}, in at most ${most} ms`);
});

test("of a thousand real-time threads the busiest are told of, wherever proc has them", () => {
  const line = told(...Array.from({ length: 1000 }, (_, i): Thread => [1, i + 1, `t${i}`, 5, 5 + i, 50, 1]));
  assert.deepEqual([...line.matchAll(/t(\d+) 50/g)].map((m) => Number(m[1])), [999, 998, 997, 996, 995, 994, 993, 992]);
});

test("it says how many of the cores this program may use", () => {
  assert.match(told([10, 10, "radio", 100, 130, 40, 1]), new RegExp(`; may use ${availableParallelism()} of ${cpus().length} cores$`));
});

test("of more threads than there is room for, the rest is left out", () => {
  assert.match(told(...Array.from({ length: 2100 }, (_, i): Thread => [1, i + 1, "t", 5, 9, 50, 1])), /^real-time threads, ms\/s: (t 50 \d+, ){7}t 50 \d+; may use/);
});

test("nothing stays open or in memory after the line", () => {
  const root = mkdtempSync(join(TMP, "goggles-"));
  mkdirSync(join(root, "proc/10/task/10"), { recursive: true });
  writeFileSync(join(root, "proc/10/task/10/stat"), stat(10, "radio", 5, 40, 1));
  assert.equal(f.ask({ TG_ROOT: root }, ["others_left", []])[0], "0 0");
});

test("a thread's name is told as it is, whatever is in it", () => {
  assert.match(told([10, 10, "100%d %s", 100, 130, 40, 1]), /^real-time threads, ms\/s: 100%d %s 40 \d+; may use/);
});

test("of a long name the first 16 characters are told, and nothing else is said", () => {
  for (const [name, is] of [["exactly16letters", "exactly16letters"], ["kworker/u9:2-events_unbound", "kworker/u9:2-eve"]])
    assert.match(told([10, 10, name, 100, 130, 40, 1]), new RegExp(`^real-time threads, ms/s: ${is} 40 \\d+; may use [^\\n]*$`));
});

test("a thread whose line is cut short is left out", () => {
  assert.match(told([10, 10, "cut) S 0\n", 0, 90, 40, 1]), /^real-time threads, ms\/s: none; may use/);
});

test("threads that came or went are left out", () => {
  assert.match(told([10, 10, "went", 100, -1, 40, 1], [10, 12, "came", -1, 50, 40, 1]), /^real-time threads, ms\/s: none; may use/);
});
