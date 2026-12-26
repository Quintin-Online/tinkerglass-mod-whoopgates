// preview.c: the picture of a gate and its AprilTag on the gate's page.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight } from "../../support/flight.ts";
import { places } from "../../support/unit.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const { shapes, sizes, colours, sides, rgb } = contract.gate, W = 864, H = 280;
/** Where the gate's tube is, and its colour; tag: the marker read in the picture, from top to bottom. */
function drawn(gate: string) {
  const [tag, x0, y0, x1, y1, colour, top, bottom] = f.numbers("preview", places(gate));
  return { tag, x0, y0, x1, y1, colour, top, bottom };
}

test("every gate is drawn whole, in its colour, on its side of its own AprilTag", () => {
  for (const shape of shapes) for (const size of sizes) for (const side of sides) {
    const gate = `${shape} ${size} green ${side}`, { tag, x0, y0, x1, y1, top, bottom } = drawn(gate);
    assert.equal(tag, f.marker(gate), gate);
    assert.ok(x0 > 0 && y0 > 0 && x1 < W - 1 && y1 < H - 1, `${gate}: ${[x0, y0, x1, y1]}`);
    assert.ok({ left: x1 < W / 2, right: x0 > W / 2, above: y1 < top && Math.abs(x0 + x1 - W) < 3, below: y0 > bottom && Math.abs(x0 + x1 - W) < 3 }[side], `${gate}: ${[x0, y0, x1, y1]}, the marker ${top} to ${bottom}`);
  }
  colours.forEach((c, i) => assert.equal(drawn(`square small ${c} left`).colour, parseInt(rgb[i], 16), c));
});

test("a larger gate is drawn larger, as much as it is", () => {
  for (const side of sides) {
    const high = sizes.map((size) => { const { y0, y1 } = drawn(`circle ${size} red ${side}`); return y1 - y0; }), real = contract.gate.openings_mm.map((mm) => mm + 4 * contract.gate.tube_mm);
    high.forEach((h, i) => assert.ok(Math.abs(h / high[0] - real[i] / real[0]) < 0.04, `${side} ${sizes[i]}: ${high}`));
  }
});
