// setup.c: the program itself, with the keys a user would press.
import assert from "node:assert/strict";
import { mkdtempSync, readdirSync, rmSync } from "node:fs";
import { join } from "node:path";
import { linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";
import { allOff, Goggles } from "./support/goggles.ts";
import { buildProgram } from "./support/unit.ts";

const { after, afterEach, before, test } = linuxC;
const TMP = tmpDir("whoopgates-setup-");
let bin = "";
before(() => { bin = buildProgram(TMP, "setup"); });
afterEach(allOff);
after(() => rmSync(TMP, { recursive: true, force: true }));

test("the gates are chosen with the joystick, and nothing of them is saved", async () => {
  const data = mkdtempSync(join(TMP, "data-")), g = new Goggles(bin, TMP, { TG_DATA_DIR: data });
  g.press("RIGHT", "DOWN", "OK", "RIGHT");
  await g.shows("Circle");
  g.press("BACK");
  await g.shows("Circle · Small · Red · Left");
  g.press("BACK");
  assert.equal(await g.ended(), 0);
  assert.deepEqual(readdirSync(data), []);
});

test("gates that would share a marker are said to look the same", async () => {
  const g = new Goggles(bin, TMP, {});
  g.press("RIGHT", "RIGHT", "RIGHT");
  await g.shows("gates look the same");
});

test("without the screen it does not start", async () => {
  assert.equal(await new Goggles(bin, TMP, { TG_UI_FONTS: "/nowhere" }).ended(), 1);
});
