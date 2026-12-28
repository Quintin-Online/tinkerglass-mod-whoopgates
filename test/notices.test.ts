// THIRD-PARTY-NOTICES: what it says is in the mod is there.
import assert from "node:assert/strict";
import { existsSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { test } from "node:test";
import { ROOT } from "./support/unit.ts";

test("every file and folder with third-party code is where the notices say", () => {
  const named = [...readFileSync(join(ROOT, "THIRD-PARTY-NOTICES"), "utf8").matchAll(/^-+\n.+ \((.+)\)$/gm)].flatMap((m) => m[1].split(", "));
  assert.ok(named.length >= 5, named.join(" "));
  assert.deepEqual(named.filter((path) => !existsSync(join(ROOT, path))), []);
});
