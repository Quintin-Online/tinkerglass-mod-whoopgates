// sheet.c, tag.c: find.c finds the right markers on the printed pages, at their true size.
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import contract from "../../contract.json" with { type: "json" };
import { type Page, pages } from "../support/pages.ts";
import { ask, buildDriver, gatesField, sheets } from "../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-sheet-");
let bin = "";
before(() => { bin = buildDriver(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

const { gate: G, calibration: C, paper: P } = contract;
const PX = 3;           // pixels per millimetre of the pictures below
const near = (a: number, b: number) => Math.abs(a - b) < 0.5;       // mm

interface Found { marker: number; left: number; top: number; right: number; bottom: number; upright: boolean }
/** The page as a printer would draw it, and what is found on it, in millimetres. */
function find(page: Page): Found[] {
  const w = Math.round(page.width * PX), h = Math.round(page.height * PX), pixels = Buffer.alloc(w * h, 255);
  for (const b of page.boxes)
    for (let y = Math.round(b.y * PX); y < Math.round((b.y + b.h) * PX); y++) pixels.fill(0, y * w + Math.round(b.x * PX), y * w + Math.round((b.x + b.w) * PX));
  const file = join(TMP, "page.raw");
  writeFileSync(file, pixels);
  return ask(bin, {}, ["find", String(w), String(h), file])[0].split(" ").filter(Boolean).map((t) => {
    const [marker, ...px] = t.split(/[:,]/).map(Number), [left, top, right, bottom, x, y] = px.map((v) => v / PX);
    return { marker, left, top, right, bottom, upright: near(x, left) && near(y, bottom) };
  }).sort((a, b) => a.marker - b.marker);
}
const text = (page: Page) => page.texts.map((t) => t.text).join("\n");
const make = (gates: string[], paper: string) => pages(sheets(bin, TMP, gates, paper));
const plain = (n: number) => Array<string>(n).fill("square small red left");
const LOOKS = G.shapes.flatMap((a) => G.sizes.flatMap((b) => G.colours.flatMap((c) => G.sides.map((d) => `${a} ${b} ${c} ${d}`))));
const markers = (gates: string[]) => ask(bin, {}, ["markers", gatesField(gates)])[0].split(" ").map(Number);

test("a marker is drawn as AprilTag has it (tag36h10.c at 8948f956: its code's bits at bit_x, bit_y, a set one white)", () => {
  assert.deepEqual(ask(bin, {}, ["tag", "1261"])[0].split(" "), ["########", "#.#.#..#", "#....#.#", "#.#.#..#", "##....##", "##..#..#", "##.##..#", "########"]);
});

test("every marker the pages can have is drawn as AprilTag has it (the same, each on a line, as SHA-256)", () => {
  const numbers = Array.from({ length: C.first + C.columns * C.rows - 1 }, (_, i) => String(i + 1));
  const drawn = ask(bin, {}, ...numbers.map((n) => ["tag", n]));
  assert.equal(createHash("sha256").update(drawn.map((l) => l + "\n").join("")).digest("hex"), "89e42af2c4b9995750134d10754c854e322bd065b93495bbb1fcadfdc08981b3");
});

test("a page for each gate, with that gate's marker at its size and in the middle, on every paper", () => {
  const gates = LOOKS.filter((_, i) => i % 11 === 3).slice(0, 15).concat(LOOKS[3], LOOKS[3]), marker = markers(gates);
  for (const paper of P.names) {
    const all = make(gates, paper);
    assert.equal(all.length, 18);
    for (const gate of [1, 2, 10, 16, 17]) {
      const page = all[gate - 1], found = find(page);
      assert.deepEqual(found.map((f) => f.marker), [marker[gate - 1]], `${paper}, gate ${gate}`);
      const [{ left, right, top, bottom, upright }] = found;
      assert.ok(upright, `gate ${gate} is turned`);
      assert.ok(near(right - left, G.marker_mm) && near(bottom - top, G.marker_mm), `${right - left} x ${bottom - top}`);
      assert.ok(near(left + right, page.width) && near(top, G.marker_top_mm), `${left} ${right} ${top}`);
      assert.match(text(page), /^Gate$/m, "without a number: the goggles count them as they are flown");
    }
  }
});

test("as many gates as there are markers get their pages", () => {
  const gates = Array(G.alike).fill(LOOKS).flat(), all = make(gates, "A4");
  assert.equal(all.length, G.max + 1);
  assert.deepEqual(find(all[G.max - 1]).map((f) => f.marker), [markers(gates)[G.max - 1]]);
});

test("the last page is the calibration: its markers in rows, at their size and distance, on every paper", () => {
  for (const paper of P.names) {
    const found = find(make(plain(1), paper)[1]);
    assert.deepEqual(found.map((f) => f.marker), Array.from({ length: C.columns * C.rows }, (_, i) => C.first + i), paper);
    found.forEach((f, i) => {
      assert.ok(near(f.right - f.left, C.marker_mm) && near(f.bottom - f.top, C.marker_mm), `marker ${f.marker}`);
      assert.ok(f.upright, `marker ${f.marker} is turned`);
      assert.ok(near(f.left - found[0].left, i % C.columns * C.pitch_mm), `marker ${f.marker}`);
      assert.ok(near(f.top - found[0].top, Math.floor(i / C.columns) * C.pitch_mm), `marker ${f.marker}`);
    });
  }
});

test("a page is the paper's size, with nothing where printers cannot print", () => {
  P.names.forEach((paper, i) => {
    const all = make(plain(1), paper);
    assert.equal(all.length, 2);
    for (const page of all) {
      assert.ok(Math.abs(page.width - P.width_mm[i]) < 0.01 && Math.abs(page.height - P.height_mm[i]) < 0.01, `${page.width} x ${page.height}`);
      const points = [...page.boxes.flatMap((b) => [[b.x, b.y], [b.x + b.w, b.y + b.h]]), ...page.texts.map((t) => [t.x, t.y])];
      for (const [x, y] of points) assert.ok(x >= 7 && x <= page.width - 7 && y >= 7 && y <= page.height - 7, `${paper}: ${x}, ${y}`);
    }
  });
});

test("every page has a line to check the printed size with", () => {
  const all = make(plain(1), "A4");
  assert.equal(all.length, 2);
  for (const page of all) {
    assert.match(text(page), /100 mm/);
    assert.equal(page.boxes.filter((b) => near(b.w, 100) && b.h <= 1).length, 1);
  }
});

test("a gate's page says what it looks like, how to put it up and on which side the gate appears", () => {
  const all = make(["square small red left", "octagon large purple right", "circle small red above", "circle small red below"], "A4");
  assert.match(text(all[0]), /^square, small, red$/m);
  assert.match(text(all[1]), /^octagon, large, purple$/m);
  assert.equal(all.length, 5);
  ["to the LEFT of", "to the RIGHT of", "ABOVE", "BELOW"].forEach((where, i) => {
    assert.match(text(all[i]), /upright/);
    assert.match(text(all[i]), new RegExp(`^The gate appears ${where} this sheet\\.$`, "m"));
  });
});
