// find.c: markers in simulated pictures.
import assert from "node:assert/strict";
import { readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import contract from "../../../contract.json" with { type: "json" };
import { CAMERAS } from "../../camera/cameras.ts";
import { Flight, type Lens, near, rad } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-find-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const W = 1440, H = 1080, MARK = 4, FOV = Number(CAMERAS[0].args[1]), FOCAL = Math.hypot(W, H) / rad(FOV);

test("in a simulated picture a marker is found, and its distance and turn are right", () => {
  for (const turned of [0, 45, -60]) {
    const [n, number, , turn, , x, , z] = f.numbers("look", [3, 117.6, 1, 20, turned, 2000]);
    assert.deepEqual([n, number], [1, 3], `turned ${turned}`);
    near([Math.hypot(x, z)], [2000], 40, "distance");
    near([Math.atan2(x, z)], [rad(20)], rad(0.3), "direction");
    near([turn], [rad(20 + turned)], rad(4), "turn");
  }
});

test("every number there is a marker for is read, the last one of the calibration page too", () => {
  const { first, columns, rows } = contract.calibration;
  for (const number of [1, contract.gate.max, first, first + columns * rows - 1]) assert.deepEqual(f.numbers("look", [number, 117.6, 1, 0, 0, 1000]).slice(0, 2), [1, number]);
});

test("a turned marker in a DJI O4 Wide's picture, clean or poor, is read turned as it is", () => {
  const { args, good, poor } = CAMERAS.find((c) => c.name === "DJI O4 Wide")!, fov = Number(args[1]), focal = Math.hypot(W, H) / rad(fov);
  const lens: Lens = [focal, focal, W / 2, H / 2, 0, 0], file = join(TMP, "turned.raw");
  for (const noise of [good, ...poor]) for (const mm of [500, 4000]) for (const turned of [-45, 30]) {
    f.ask(["marker_picture", [MARK, fov, Number(noise), 0, turned, mm], file]);
    near([f.numbers("stands", [W, H, ...lens], file)[1]], [rad(turned)], rad(2), `noise ${noise}, ${mm} mm, ${turned} degrees`);
  }
});

test("a picture without a marker near enough has none", () => assert.equal(f.ask(["look", [3, 117.6, 1, 0, 0, 20000]])[0], "0"));

test("a marker of two pixels a cell is found, and where it is", () => {
  const file = join(TMP, "small.raw");
  f.ask(["marker_picture", [MARK, FOV, 0, 0, 0, FOCAL * contract.gate.marker_mm / 16], file]);      // 8 cells a side
  near(f.numbers("middle", [W, H], file), [MARK, W / 2, H / 2], 1, "number, x, y");       // the camera points up to a pixel beside it (view.c)
});

test("at half the picture's size a marker is found where it is at full size", () => {
  const file = join(TMP, "half.raw");
  for (const [aside, mm] of [[0, 1000], [25, 2000]]) {
    f.ask(["marker_picture", [MARK, FOV, 0, aside, 20, mm], file]);
    const [number, off] = f.numbers("find_half", [W, H], file);
    assert.ok(number === MARK && off < 0.3, `${aside} degrees aside, ${mm} mm: ${number}, corners ${off} pixels off`);
  }
});

test("a marker in a dim room is found, and in a grey picture none", () => {
  const file = join(TMP, "clear.raw"), dim = join(TMP, "dim.raw");
  f.ask(["marker_picture", [MARK, FOV, 0, 0, 0, 1000], file]);
  const clear = readFileSync(file), found = (range: number) => {
    writeFileSync(dim, clear.map((v) => 60 + v * range / 255));
    return f.ask(["find", [W, H, 0, 0, W, H], dim])[0];
  };
  assert.deepEqual([50, 40, 10].map(found), [String(MARK), String(MARK), ""]);
});

test("a marker with two of its cells wrong, or three beside each other, is read, with five it is not", () => {
  const file = join(TMP, "whole.raw"), spoilt = join(TMP, "spoilt.raw"), MM = 1000, CELL = FOCAL * contract.gate.marker_mm / MM / 8;
  f.ask(["marker_picture", [MARK, FOV, 0, 0, 0, MM], file]);
  const read = (wrong: number, cells = [[2, 2], [4, 3], [3, 5], [5, 5], [5, 1]]) => {
    const px = readFileSync(file);
    for (const [row, column] of cells.slice(0, wrong))
      for (let y = 0; y < CELL; y++) for (let x = 0; x < CELL; x++) {
        const at = Math.round(H / 2 + (row - 4) * CELL + y) * W + Math.round(W / 2 + (column - 4) * CELL + x);
        px[at] = 255 - px[at];
      }
    writeFileSync(spoilt, px);
    return f.ask(["find", [W, H, 0, 0, W, H], spoilt])[0];
  };
  assert.deepEqual([0, 1, 2, 5].map((wrong) => read(wrong)), [String(MARK), String(MARK), String(MARK), ""]);
  assert.equal(read(3, [[2, 2], [2, 3], [3, 3]]), String(MARK));
});

test("without memory for its work a picture has no markers", () => {
  const file = join(TMP, "there.raw");
  f.ask(["marker_picture", [MARK, FOV, 0, 0, 0, 1000], file]);
  const find = ["find", [W, H, 0, 0, W, H], file] as [string, number[], string];
  assert.deepEqual(([{}, { FAULT_FIND: "1" }] as Record<string, string>[]).map((env) => f.ask(env, find)[0]), [String(MARK), ""]);
});
