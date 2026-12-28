// menu.c: whether the tinkerglass menu is on the screen.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-menu-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("the menu is open while there is a popup, as a file or as a link to one; one emptied by the platform is what a crash left", () => {
  const root = mkdtempSync(join(TMP, "goggles-")), popup = join(root, device.paths.run, device.files.popup), open = () => f.ask({ TG_ROOT: root }, ["menu"])[0];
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
