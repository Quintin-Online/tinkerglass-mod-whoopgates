// course.c: what a printed marker says about its gate.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import contract from "../../contract.json" with { type: "json" };
import { ask, buildDriver, gatesField, places } from "../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-course-");
let bin = "";
before(() => { bin = buildDriver(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));

const G = contract.gate;
const ALL = G.shapes.flatMap((a) => G.sizes.flatMap((b) => G.colours.flatMap((c) => G.sides.map((d) => `${a} ${b} ${c} ${d}`))));
const markers = (gates: string[]) => ask(bin, {}, ["markers", gatesField(gates)])[0].split(" ").map(Number);
const looks = (numbers: number[]) => ask(bin, {}, ...numbers.map((n) => ["gate", String(n)]));

test("every gate there can be is read from its marker, also when others look the same", () => {
  const gates = Array(G.alike).fill(ALL).flat(), got = markers(gates);
  assert.deepEqual(looks(got), gates.map((g) => places(g).join(" ")));
  assert.equal(new Set(got).size, gates.length, "each has a marker of its own");
  assert.deepEqual([Math.min(...got), Math.max(...got)], [1, G.max]);
});

test("a gate's marker does not depend on the other gates", () => {
  const [alone] = markers(["circle medium green right"]);
  assert.equal(markers([ALL[0], ALL[5], "circle medium green right"])[2], alone);
});

test("more gates that look the same than there are markers for share them", () => {
  const got = markers(Array(G.alike + 1).fill(ALL[7]));
  assert.equal(got.at(-1), got[0]);
});

test("a marker that is not a gate's has none", () => {
  assert.deepEqual(looks([-1, 0, G.max + 1, contract.calibration.first]), Array(4).fill("none"));
});
