// files.ts: a file that another program removes meanwhile is not there, and that is no error.
import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { after, test } from "node:test";
import { setImmediate as others } from "node:timers/promises";
import { killAll, tmpDir } from "../../../../host/leftovers.ts";
import { contentOf, textOf } from "./files.ts";

const TMP = tmpDir("whoopgates-files-");
after(() => rmSync(TMP, { recursive: true, force: true }));

test("what is in a file, and that there is none", () => {
  const file = join(TMP, "file");
  assert.deepEqual([contentOf(file), textOf(file)], [undefined, ""]);
  writeFileSync(file, "here");
  assert.deepEqual([contentOf(file)?.toString(), textOf(file)], ["here", "here"]);
});

test("what cannot be read for another reason is an error", () => {
  assert.throws(() => contentOf(TMP), /EISDIR/);
});

test("a file that another program makes and removes all the time is there whole or not at all", async () => {
  const file = join(TMP, "now-and-then"), SEEN = 3000;
  const other = spawn(process.execPath, ["-e", `const fs = require("node:fs"), [file] = process.argv.slice(1); const test = process.ppid; while (process.ppid === test) { fs.writeFileSync(file + ".part", "whole"); fs.renameSync(file + ".part", file); fs.rmSync(file); }`, file]);
  try {
    for (let there = 0, gone = 0; there < SEEN || gone < SEEN;) {
      if ((there + gone) % 100 === 0) {
        await others();
        assert.equal(other.exitCode, null, "the other program has ended");
      }
      const is = textOf(file);
      if (is) { assert.equal(is, "whole"); there++; } else gone++;
    }
  } finally { await killAll([other]); }
});
