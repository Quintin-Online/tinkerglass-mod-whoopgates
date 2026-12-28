// overlay.c: what is drawn goes to the panel, and what is told of a race fits what is beside the picture.
import assert from "node:assert/strict";
import { readFileSync, rmSync } from "node:fs";
import { linuxC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { onGoggles } from "../../support/layer.ts";
import { buildDisplay } from "../../support/unit.ts";

const { after, before, test } = linuxC;
const TMP = tmpDir("whoopgates-overlay-");
let f: Flight, display = "";
before(() => { f = new Flight(); display = buildDisplay(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("three races are told in the bar beside a 4:3 picture, one over a 16:9 picture", () => {
  const boxes = (from: number) => {
    const { said, pane } = onGoggles(f, TMP, { LD_LIBRARY_PATH: display }, [["overlay", [from]]]), px = readFileSync(pane), lit = (y: number) => px.readUInt32LE(4 * (y * 1920 + 120)) !== 0;
    assert.deepEqual(said, ["0"]);
    return Array.from({ length: 1079 }, (_, y) => y).filter((y) => !lit(y) && lit(y + 1)).length;
  };
  assert.deepEqual([boxes(240), boxes(0)], [3, 1]);
});
