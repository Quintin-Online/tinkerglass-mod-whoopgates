// setup.c: the program itself, with the keys a user would press.
import assert from "node:assert/strict";
import { existsSync, mkdtempSync, readdirSync, readFileSync, rmSync } from "node:fs";
import { join } from "node:path";
import device from "../../../contract/device.json" with { type: "json" };
import { linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";
import { allOff, Goggles } from "./support/goggles.ts";
import { buildProgram } from "./support/unit.ts";

const { after, afterEach, before, test } = linuxC;
const TMP = tmpDir("whoopgates-setup-");
let bin = "";
before(() => { bin = buildProgram("setup"); });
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

test("gates that would share a marker are said to be too much alike", async () => {
  const g = new Goggles(bin, TMP, {});
  for (const more of [1, 2, 3]) g.press("RIGHT", ...Array(more + 1).fill("DOWN"), "OK", "DOWN", "DOWN", ...Array(more).fill("LEFT"), "BACK", ...Array(more + 1).fill("UP"));
  await g.shows("Too many alike");
});

test("BACK from the gates opens the console again, once the screen is gone", async () => {
  const g = new Goggles(bin, TMP, {});
  await g.shows("Number of gates");
  assert.deepEqual(g.asked(), []);
  g.press("BACK");
  assert.equal(await g.ended(), 0);
  assert.deepEqual(g.asked(), ["core.settings\n"]);
  assert.ok(!existsSync(join(g.root, device.paths.run, device.files.popup)));
});

test("holding BACK leaves the console closed", async () => {
  const g = new Goggles(bin, TMP, {});
  await g.shows("Number of gates");
  g.press("EXIT");
  assert.equal(await g.ended(), 0);
  assert.deepEqual(g.asked(), []);
});

test("when the console cannot be asked to open, the log says so", async () => {
  const g = new Goggles(bin, TMP, {});
  await g.shows("Number of gates");
  rmSync(g.menu, { recursive: true });
  g.press("BACK");
  assert.equal(await g.ended(), 0);
  assert.match(readFileSync(join(g.root, device.paths.log, device.files.log), "utf8"), /cannot open the console again: No such file/);
});

test("without the screen it does not start", async () => {
  assert.equal(await new Goggles(bin, TMP, { TG_UI_FONTS: "/nowhere" }).ended(), 1);
});