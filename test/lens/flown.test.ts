// flown.c: whose lens it is, by whether the Analog FPV mod runs.
import assert from "node:assert/strict";
import { mkdtempSync, rmSync } from "node:fs";
import { join } from "node:path";
import { linuxC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import contract from "../../contract.json" with { type: "json" };
import { Flight } from "../support/flight.ts";
import { analogOn } from "../support/goggles.ts";

const { after, test } = linuxC;
const TMP = tmpDir("whoopgates-flown-");
after(() => rmSync(TMP, { recursive: true, force: true }));

test("it is an analog drone's lens while the Analog FPV mod runs, else a digital one's", async () => {
  const f = new Flight(), root = mkdtempSync(join(TMP, "goggles-")), flown = () => f.ask({ TG_ROOT: root }, ["lens_flown"])[0];
  const { lens_digital: DIGITAL, lens_analog: ANALOG } = contract.store;
  assert.equal(flown(), DIGITAL, "it is not installed");
  const stop = await analogOn(root);
  try { assert.equal(flown(), ANALOG); } finally { await stop(); }
  assert.equal(flown(), DIGITAL, "it has stopped");
  const [before, , after] = f.ask({ TG_ROOT: root }, ["next_file"], ["lens_flown"], ["next_file"]);
  assert.equal(after, before, "a lock file left open would keep it from starting");
  const seen = await analogOn(root, "-s");
  try { assert.equal(flown(), DIGITAL, "its menu only looks whether it runs"); } finally { await seen(); }
});
