// flight.c: the simulated calibration page is as large as the printed one.
import assert from "node:assert/strict";
import { readFileSync, rmSync } from "node:fs";
import { join } from "node:path";
import { tmpDir } from "../../../../host/leftovers.ts";
import { hostC } from "../../../../host/testing.ts";
import contract from "../../contract.json" with { type: "json" };
import { Flight } from "./flight.ts";

const { after, test } = hostC;
const TMP = tmpDir("whoopgates-page-");
after(() => rmSync(TMP, { recursive: true, force: true }));

const FOCAL = 3000, FAR = 1000;         // pixels a radian; mm
/** How long the page is along the middle of a picture of w x h, pixels; up: so far above the page's middle, mm, where no marker is. */
function long(w: number, h: number, up: number): number {
  const file = join(TMP, `${w}.lum`), ROOM = 110, PAPER = 200;
  new Flight().ask(["page_picture", [w, h, FOCAL, FOCAL, w / 2, h / 2, 0, 0, 0, 0, 0, 0, up, FAR], file]);
  const lum = readFileSync(file), middle = w > h ? [...lum.subarray(h / 2 * w, (h / 2 + 1) * w)] : Array.from({ length: h }, (_, y) => lum[y * w + w / 2]);
  return middle.reduce((sum, l) => sum + (l - ROOM) / (PAPER - ROOM), 0);
}
const seen = (mm: number) => 2 * FOCAL * Math.atan(mm / 2 / FAR);

test("the simulated calibration page is an A4 sheet", () => {
  const { names, width_mm, height_mm } = contract.paper, a4 = names.indexOf("A4");
  for (const [w, h, mm, up] of [[1200, 20, width_mm[a4], contract.calibration.pitch_mm / 2], [20, 1200, height_mm[a4], 0]]) {
    const is = long(w, h, up), wanted = seen(mm);
    assert.ok(Math.abs(is - wanted) <= 1, `${is} pixels, wanted ${wanted}`);
  }
});
