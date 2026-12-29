// mod.json: what the platform reads to build and list Whoop Gates.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { test } from "node:test";
import { satisfies } from "semver";
import { validateManifest } from "../../../host/core/src/mod/manifest.ts";
import { ROOT } from "./support/unit.ts";

test("the manifest is a valid mod with the ID and name the owner chose", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8")));
  assert.deepEqual([m.id, m.name], ["whoopgates", "Whoop Gates"]);
});

test("the page has Show gates first, then what is set up once, the status, and the choices, all off by default", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))), shown = (m.menu ?? []).filter((e) => e.kind !== "hidden");
  assert.deepEqual(shown.sort((a, b) => (a.priority ?? 0) - (b.priority ?? 0)).map((e) => e.label), ["Show gates", "Design gates", "Calibrate lens"]);
  assert.equal(m.menu?.find((e) => e.kind !== "hidden")?.label, "Show gates", "its row on Home");
  assert.equal(m.page?.status, true);
  assert.deepEqual(Object.values(m.config ?? {}).map((c) => [c.label, c.default, "live" in c && c.live]), [["Game", "Off", true], ["Laps", "3", true], ["Gate numbers", false, true], ["Learn track", false, true], ["Debug log", false, true]]);
  assert.deepEqual(m.config?.game.options, ["Off", "Practice", "Race", "Time Attack", "Chase the Gates"]);
  assert.deepEqual([m.config?.laps.options, m.config?.laps.when], [["3", "5", "10"], { game: "Race" }], "Laps shows for a race only");
});

test("all programs are compiled with the same flags, which the tests take from the first", () => {
  const { bins } = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))).build as { bins: Record<string, { cflags?: string[] }> };
  for (const [name, { cflags }] of Object.entries(bins)) assert.deepEqual(cflags, bins.fly.cflags, name);
});

test("every mod that Send over Wi-Fi tells the user to switch on is required", () => {
  const m = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8")));
  assert.deepEqual(Object.keys(m.requires ?? {}).sort(), ["airdrop", "core.display", "core.menu", "network"]);
});

test("it can be installed with the versions of Network and AirDrop there are, and their next ones before 1.0.0", () => {
  const requires = validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))).requires as Record<string, string>;
  for (const [id, versions] of Object.entries({ network: ["0.3.0", "0.4.0", "0.5.0"], airdrop: ["0.2.1", "0.3.0"] }))
    for (const v of versions) assert.ok(satisfies(v, requires[id]), `${id} ${v}, wanted ${requires[id]}`);
});

test("the licence and the notices of what is in the programs are in the package", () => {
  assert.deepEqual(validateManifest(JSON.parse(readFileSync(join(ROOT, "mod.json"), "utf8"))).assets, ["LICENSE", "NOTICE", "THIRD-PARTY-NOTICES"]);
  for (const file of ["LICENSE", "NOTICE", "THIRD-PARTY-NOTICES"]) assert.ok(readFileSync(join(ROOT, file)).length > 100, file);
});
