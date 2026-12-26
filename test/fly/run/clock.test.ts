// clock.c: how long a thread has worked and waited.
import assert from "node:assert/strict";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { putWaited } from "../../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-clock-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("what a thread has waited for a core is what the kernel says", () => {
  const root = mkdtempSync(join(TMP, "goggles-")), waited = () => f.ask({ TG_ROOT: root }, ["waited", []])[0];
  assert.equal(waited(), "-1.00", "it does not tell");
  putWaited(root, 12345678);
  assert.equal(waited(), "12.35");
  putWaited(root, 0, 0);
  assert.equal(waited(), "-1.00", "it does not count");
  writeFileSync(join(root, "proc/thread-self/schedstat"), "0 0 1\n");
  assert.equal(waited(), "0.00", "it counts, and the thread has only just begun");
});

test("a thread's own time does not count what it waited", () => {
  const [slept, worked] = f.numbers("busy", [60]);
  assert.ok(slept < 20, `${slept} ms for sleeping 60`);
  assert.ok(worked >= 59, `${worked} ms for working 60`);
});
