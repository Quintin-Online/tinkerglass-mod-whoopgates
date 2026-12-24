// pdf.c: what it writes is a PDF file (ISO 32000-1: 7.5 file structure, 7.7.3 page tree).
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { pages, streams } from "../support/pages.ts";
import { buildDriver, sheets } from "../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-pdf-");
let file = "";
before(() => { file = sheets(buildDriver(TMP), TMP, ["square small red left", "arch large blue right"], "A4"); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("every object is where the file's table says", () => {
  assert.match(file, /^%PDF-1\.4\n/);
  assert.match(file, /%%EOF\n$/);
  const table = Number(/startxref\n(\d+)\n/.exec(file)?.[1]);
  assert.equal(file.slice(table, table + 5), "xref\n");
  const entries = [...file.slice(table).matchAll(/^(\d{10}) 00000 n $/gm)].map((m) => Number(m[1]));
  assert.equal(entries.length, 3 + 2 * 3);
  entries.forEach((at, i) => assert.equal(file.slice(at).split("\n")[0], `${i + 1} 0 obj`));
  assert.ok(file.includes(`xref\n0 ${entries.length + 1}\n`) && file.includes(`/Size ${entries.length + 1} `));
});

test("every stream has the length it says", () => {
  assert.equal(streams(file).length, 3);
  for (const { says, body } of streams(file)) assert.equal(body.length, says);
});

test("the page tree names each page, in order", () => {
  const kids = /\/Count 3 \/Kids \[([^\]]+)\]/.exec(file)?.[1].match(/\d+ 0 R/g) ?? [];
  assert.equal(kids.length, 3);
  for (const kid of kids) assert.match(file, new RegExp(`^${kid.replace("R", "obj")}\n<< /Type /Page /Parent 2 0 R `, "m"));
  assert.equal(pages(file).length, 3);
});

test("boxes that touch are filled together, and none is left unfilled", () => {
  assert.ok(streams(file).length);
  for (const { body } of streams(file)) {
    const drawing = body.split("\n").map((l) => l.endsWith(" re") ? "b" : l === "f" ? "f" : "t").join("");
    assert.match(drawing, /^(b+f|t)+$/);
    assert.match(drawing, /b{10,}f/);
  }
});