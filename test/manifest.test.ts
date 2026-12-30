// mod.json: what the platform reads to build and list Whoop Gates.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { test } from "node:test";
import { validateManifest } from "../../../host/core/src/mod/manifest.ts";
import { ROOT } from "./support/unit.ts";

test("the manifest is a valid mod with the ID and name the owner chose", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8")));
  assert.deepEqual([m.id, m.name], ["whoopgates", "Whoop Gates"]);
});

test("it installs on the Goggles 3 and the Goggles N3, each with the firmware it was tried on", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8")));
  assert.deepEqual(m.platforms, { zv902: "1.0.1600", zv300: "1.0.900" });
});

test("the page has Show gates first, then what is set up once, the status, and the choices, all off by default", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))), shown = (m.menu ?? []).filter((e) => e.kind !== "hidden");
  assert.deepEqual(shown.sort((a, b) => (a.priority ?? 0) - (b.priority ?? 0)).map((e) => e.label), ["Show gates", "Design gates", "Calibrate lens"]);
  assert.equal(m.menu?.find((e) => e.kind !== "hidden")?.label, "Show gates", "its row on Home");
  assert.equal(m.page?.status, true);
  assert.deepEqual(Object.values(m.config ?? {}).map((c) => [c.label, c.default, "live" in c && c.live]), [["Game", "Off", true], ["Laps", "3", true], ["Time", "60", true], ["Gate numbers", false, true], ["Learn track", false, true], ["Debug log", false, true]]);
  assert.deepEqual(m.config?.game.options, ["Off", "Practice", "Race", "Time Attack", "Chase the Gates"]);
  assert.deepEqual([m.config?.laps.options, m.config?.laps.when], [["3", "5", "10"], { game: "Race" }], "Laps shows for a race only");
  assert.deepEqual([m.config?.time.options, m.config?.time.when], [["30", "60", "90"], { game: ["Time Attack", "Chase the Gates"] }], "Time shows for the games against the clock only");
});

test("all programs are compiled with the same flags, which the tests take from the first", () => {
  const { bins } = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))).build as { bins: Record<string, { cflags?: string[] }> };
  for (const [name, { cflags }] of Object.entries(bins)) assert.deepEqual(cflags, bins.fly.cflags, name);
});

test("it needs no other mod", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8")));
  assert.deepEqual(Object.keys(m.requires ?? {}).filter((id) => !id.startsWith("core.")), []);
});

test("the licence and the notices of what is in the programs are in the package", () => {
  assert.deepEqual(validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))).assets, ["LICENSE", "NOTICE", "THIRD-PARTY-NOTICES"]);
  for (const file of ["LICENSE", "NOTICE", "THIRD-PARTY-NOTICES"]) assert.ok(readFileSync(join(ROOT, file)).length > 100, file);
});

test("it is stable, and the change log and the README say the same version and status", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))), text = (name: string) => readFileSync(join(ROOT, name), "utf8");
  assert.equal(m.maturity, "stable");
  assert.equal(text("CHANGELOG.md").split("\n")[0], `# ${m.version}`);
  assert.ok(text("README.md").includes(`**Status: ${m.maturity}.**`));
});
