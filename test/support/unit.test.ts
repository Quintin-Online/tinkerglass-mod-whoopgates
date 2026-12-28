// unit.ts: the tests run the mod as the goggles do.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { chmodSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { tmpDir } from "../../../../host/leftovers.ts";
import { hostC } from "../../../../host/testing.ts";
import mod from "../../mod.json" with { type: "json" };
import { Flight } from "./flight.ts";
import { ROOT } from "./unit.ts";

const { after, test } = hostC;
const TMP = tmpDir("whoopgates-unit-");
after(() => rmSync(TMP, { recursive: true, force: true }));

test("the mod's arithmetic rounds after each step, as mod.json has it compiled for the goggles", () => {
  // a point a quarter turn aside: its pixel is cx + fx * pi / 2, and cx is that product as it is rounded, the other way round
  const fx = 1e20 / 3, cx = -(fx * (Math.PI / 2));
  assert.deepEqual(new Flight().numbers("pixel", [fx, 1, cx, 0, 0, 0, 1, 0, 0]), [0, 0]);
});

test("whatever has the mod's sources, NAPA or the screen toolkit in it is compiled with mod.json's flags", () => {
  // a compiler that notes what it is asked and makes an empty file
  const notes = join(TMP, "notes"), cc = join(TMP, "cc");
  writeFileSync(cc, `#!/bin/sh\necho "$*" >> '${notes}'\nwhile [ $# -gt 0 ]; do [ "$1" = -o ] && : > "$2"; shift; done\n`);
  chmodSync(cc, 0o755);
  const all = `import { buildDriver, buildFlight, buildProgram, buildSwing } from ${JSON.stringify(join(import.meta.dirname, "unit.ts"))};
    import { buildAired, buildSight } from ${JSON.stringify(join(import.meta.dirname, "../camera/simulate.ts"))};
    for (const name of ["setup", "calibrate", "fly", "sheets"]) buildProgram(name);
    for (const build of [buildDriver, buildFlight, buildSwing, buildSight, buildAired]) build();`;
  execFileSync(process.execPath, ["--input-type=module-typescript", "-e", all], { env: { ...process.env, TMPDIR: TMP, PATH: `${TMP}:${process.env.PATH}` } });
  const ours = readFileSync(notes, "utf8").split("\n").filter((asked) => asked.includes(join(ROOT, "src/")) || /\/(napa_core|lib\/ui\/ui|driver|flight|swing|sight|aired)\.c( |$)/.test(asked));
  assert.equal(ours.length, 12, "the mod, NAPA, the toolkit and nine programs");
  for (const asked of ours) for (const flag of mod.build.bins.fly.cflags) assert.ok(asked.split(" ").includes(flag), `${flag} is not in: ${asked.slice(-300)}`);
});
