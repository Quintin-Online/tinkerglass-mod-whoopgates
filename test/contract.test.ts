// contract.json: the choices are complete, and the C header is made from it.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { test } from "node:test";
import { genModHeader, modContractHeader } from "../../../host/cli/src/gen.ts";
import contract from "../contract.json" with { type: "json" };
import { ROOT } from "./support/unit.ts";

test("the C header is current", () => {
  assert.equal(readFileSync(join(ROOT, modContractHeader("whoopgates")), "utf8"), genModHeader("whoopgates", contract));
});

test("the gates' and the calibration sheet's markers are different ones, all in the family", () => {
  const { first, columns, rows } = contract.calibration;
  const { family } = contract.marker, codes = readFileSync(join(ROOT, `third_party/napa/families/${family}.h`), "utf8");
  const { shapes, sizes, colours, sides, alike, max } = contract.gate;
  assert.equal(max, shapes.length * sizes.length * colours.length * sides.length * alike);
  assert.ok(max < first);
  assert.equal(first + columns * rows, Number(new RegExp(` ([0-9]+), napa_${family}_x`).exec(codes)?.[1]));
});

test("every paper has its measures", () => {
  const { names, width_mm, height_mm } = contract.paper;
  assert.deepEqual([width_mm.length, height_mm.length], [names.length, names.length]);
});
