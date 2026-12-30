// log.c and long_line.c: what the mod tells the goggles' log.
import assert from "node:assert/strict";
import { globSync, mkdirSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { constants } from "node:os";
import { join } from "node:path";
import device from "../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { textOf } from "../support/files.ts";
import { Flight } from "../support/flight.ts";
import { ROOT } from "../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-log-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const ROOM = device.limits.log_line;

test("a line has its level and the mod's name", () => {
  const root = mkdtempSync(join(TMP, "goggles-"));
  mkdirSync(join(root, device.paths.log), { recursive: true });
  f.ask({ TG_ROOT: root }, ["log", [], "i", "all is well"], ["log", [], "w", "look out"], ["log", [], "e", "it broke"]);
  const said = textOf(join(root, device.paths.log, device.files.log)).trimEnd().split("\n").map((l) => /^\S+ (.) (\w+)\[\d+\] (.*)$/.exec(l)?.slice(1));
  assert.deepEqual(said, [["I", "whoopgates", "all is well 1"], ["W", "whoopgates", "look out 2"], ["E", "whoopgates", "it broke 3"]]);
});

/** A text put into a line so many times, each with its number. */
const line = (piece: string, times: number) => { const [, n, text] = /^(\d+) (.*)$/s.exec(f.ask(["long_line", [times], piece])[0])!; return { n: Number(n), text }; };

test("pieces follow each other", () => {
  assert.deepEqual(line("ab", 3), { n: 9, text: "ab0ab1ab2" });
  assert.deepEqual(line("ab", 0), { n: 0, text: "" });
  assert.deepEqual(line("", 3), { n: 3, text: "012" }, "a single character too");
});

test("what has no room is cut off, however much comes after it", () => {
  for (const [piece, times] of [["x".repeat(99), 6], ["x".repeat(99), 50], ["x".repeat(2000), 1], ["x".repeat(2000), 9], ["x".repeat(ROOM - 1), 1], ["x".repeat(ROOM - 2), 3], ["x".repeat(ROOM - 3), 3]] as const) {
    const whole = Array.from({ length: times }, (_, i) => piece + i).join("");
    assert.deepEqual(line(piece, times), { n: ROOM - 1, text: whole.slice(0, ROOM - 1) }, `${piece.length} characters ${times} times`);
  }
  assert.deepEqual(line("x".repeat(ROOM - 2), 1), { n: ROOM - 1, text: "x".repeat(ROOM - 2) + "0" }, "it just fits");
});

test("a piece that cannot be written is left out", () => {
  assert.equal(f.ask(["long_line_broken", []])[0], "4 abcd");
});

test("why a call of the system failed is told behind what failed, in words, and errno stays", () => {
  const { ENOENT, EACCES } = constants.errno, root = mkdtempSync(join(TMP, "goggles-"));
  mkdirSync(join(root, device.paths.log), { recursive: true });
  assert.deepEqual(f.ask({ TG_ROOT: root }, ["log_why", [ENOENT], "e", "no file"], ["log_why", [EACCES], "w", "not allowed"], ["log_why", [99999], "e", "odd"], ["log_why", [ENOENT], "e", "x".repeat(2 * ROOM)]).map(Number), [ENOENT, EACCES, 99999, ENOENT]);
  const said = textOf(join(root, device.paths.log, device.files.log)).trimEnd().split("\n").map((l) => l.replace(/^\S+ (.) \w+\[\d+\]/, "$1"));
  assert.deepEqual(said.slice(0, 2), ["E no file 7: No such file or directory", "W not allowed 7: Permission denied"]);
  assert.equal(said[2], "E odd 7: 99999", "one that has no words");
  assert.match(said[3], /^E x+: No such file or directory$/, "the reason has room behind a text that is cut off");
  assert.equal(said.length, 4);
});

test("why a call failed is told also when what failed cannot be written", () => {
  const root = mkdtempSync(join(TMP, "goggles-"));
  mkdirSync(join(root, device.paths.log), { recursive: true });
  f.ask({ TG_ROOT: root }, ["log_why_broken", [constants.errno.ENOENT]]);
  assert.match(textOf(join(root, device.paths.log, device.files.log)), /\] : No such file or directory\n$/);
});

test("nothing else in the mod writes to the log", () => {
  const others = globSync("**/*.c", { cwd: join(ROOT, "src") }).filter((c) => c !== join("log", "log.c") && /\btgc_v?log\(/.test(readFileSync(join(ROOT, "src", c), "utf8")));
  assert.deepEqual(others, []);
});
