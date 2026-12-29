// look.c: one search in the whole picture.
import assert from "node:assert/strict";
import { mkdtempSync, rmSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { putVideo } from "../../support/display.ts";
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-look-"), W = 1440, H = 1080, ADDRESS = 0x100000;
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("a picture that is painted while it is copied is told as torn, one at rest is not", () => {
  const root = mkdtempSync(join(TMP, "goggles-"));
  putVideo(root, { address: ADDRESS }, Buffer.alloc(W * H, 120));
  assert.equal(f.ask({ TG_ROOT: root }, ["torn_look", [ADDRESS], join(root, "dev/mem")])[0], "1 0");
});

test("a panel that cannot be read is told from no memory", () => {
  const root = mkdtempSync(join(TMP, "goggles-"));
  assert.equal(f.ask({ TG_ROOT: root }, ["torn_look", [ADDRESS], "/dev/null"])[0], "-1");
  putVideo(root, { address: ADDRESS }, Buffer.alloc(W * H, 120));
  assert.equal(f.ask({ TG_ROOT: root, FAULT_FINDER: "1" }, ["torn_look", [ADDRESS], "/dev/null"])[0], "-2");
});
