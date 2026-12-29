// menu.c: whether the tinkerglass menu is on the screen.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { popupAt } from "../../support/goggles.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-menu-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("the menu is open while there is a popup, as a file or as a link to one; one emptied by the platform is what a crash left", () => {
  const root = mkdtempSync(join(TMP, "goggles-")), popup = join(root, device.paths.run, device.files.popup), open = () => f.ask({ TG_ROOT: root }, ["menu"])[0].split(" ")[0];
  assert.equal(open(), "0", "not even its folder is there");
  mkdirSync(dirname(popup), { recursive: true });
  writeFileSync(popup, "a frame");
  assert.equal(open(), "1");
  rmSync(popup);
  assert.equal(open(), "0");
  writeFileSync(join(root, "frame"), "a frame");
  symlinkSync(join(root, "frame"), popup);
  assert.equal(open(), "1");
  writeFileSync(join(root, "frame"), "");
  assert.equal(open(), "0", "emptied");
  rmSync(join(root, "frame"));
  assert.equal(open(), "0", "a link to nothing");
});

test("it says where the menu is, unless its file does not tell", () => {
  const root = mkdtempSync(join(TMP, "goggles-")), popup = join(root, device.paths.run, device.files.popup), look = () => f.ask({ TG_ROOT: root }, ["menu"])[0];
  assert.equal(look(), "0 0 0 0 0");
  mkdirSync(dirname(popup), { recursive: true });
  const said = (frame: Buffer) => { writeFileSync(popup, frame); return look(); };
  assert.equal(said(popupAt(340, 70, 1240, 940)), "1 340 70 1580 1010");
  assert.equal(said(popupAt(372, 876, 1176, 168)), "1 372 876 1548 1044");
  const other = popupAt(340, 70, 1240, 940);
  other[0] ^= 1;
  for (const frame of [other, popupAt(340, 70, 1240, 940).subarray(0, 39), Buffer.from("x")]) assert.equal(said(frame), "1 0 0 0 0", `${frame.length} bytes`);
});
