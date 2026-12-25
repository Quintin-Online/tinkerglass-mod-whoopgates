// torn.c: whether a copy of the panel's picture holds rows of two pictures.
import assert from "node:assert/strict";
import { mkdtempSync, rmSync } from "node:fs";
import { join } from "node:path";
import { linuxC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { putVideo } from "../../support/display.ts";

const { after, before, test } = linuxC;
const TMP = tmpDir("whoopgates-torn-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
/** Each row's brightness in the memory before the copy, in the copy, and in the memory after it. */
const torn = (...rows: [number, number, number][]) => f.ask(["torn", rows.flat()])[0];

test("a copy with rows of the old and of the new picture is torn", () => {
  assert.equal(torn([1, 1, 2], [1, 1, 2], [1, 2, 2]), "1");
  assert.equal(torn([1, 2, 2], [1, 1, 2]), "1");
});

test("a copy of one whole picture is not, whenever the next one came", () => {
  assert.equal(torn([1, 1, 1], [1, 1, 1]), "0", "no other came");
  assert.equal(torn([1, 1, 2], [1, 1, 2]), "0", "after the copy, or behind it");
  assert.equal(torn([1, 2, 2], [1, 2, 2]), "0", "before it");
});

test("rows that are the same in both pictures tell nothing", () => {
  assert.equal(torn([1, 1, 1], [1, 2, 2]), "0");
  assert.equal(torn([1, 1, 1], [1, 1, 2]), "0");
});

test("the rows looked at are one of so many", () => {
  const root = mkdtempSync(join(TMP, "rows-")), w = 8, h = 80;
  putVideo(root, { w, h, stride: 64 }, Buffer.concat(Array.from({ length: h }, (_, y) => Buffer.alloc(w, y))));
  assert.equal(f.ask({ TG_ROOT: root }, ["torn_rows"])[0], "0 16 32 48 64");
  assert.equal(f.ask({ TG_ROOT: root, FAULT_MMAP: "1" }, ["torn_rows"])[0], "unread");
});
