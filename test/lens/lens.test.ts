// lens.c: pixels and directions.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import { Flight, LENS, near, rad } from "../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-lens-");
let f: Flight;
before(() => { f = new Flight(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("what is straight ahead is at the lens's middle", () => near(f.numbers("pixel", [...LENS, 0, 0, 5]), [730, 530], 1e-6));

test("without bending terms a pixel's distance from the middle is the angle times the focal length", () => {
  const plain = [800, 800, 720, 540, 0, 0];
  for (const deg of [10, 45, 80, 100])
    near(f.numbers("pixel", [...plain, Math.sin(rad(deg)), 0, Math.cos(rad(deg))]), [720 + 800 * rad(deg), 540], 1e-3, `${deg} degrees`);
});

test("a pixel's direction leads back to that pixel, over the whole picture", () => {
  for (const x of [0, 400, 730, 1439]) for (const y of [0, 530, 1079]) {
    const ray = f.numbers("ray", [...LENS, x, y]);
    assert.ok(Math.abs(Math.hypot(...ray) - 1) < 1e-5);
    near(f.numbers("pixel", [...LENS, ...ray]), [x, y], 0.01);
  }
});

test("a pixel no direction leads to is refused", () => assert.deepEqual(f.ask(["ray", [800, 800, 720, 540, -0.2, 0, 720 + 5000, 540]]), ["none"]));

test("the widest angle is where the picture would fold back", () => {
  // 1 - 3 * 0.2 a^2 = 0 at a = 1.291; a lens that never folds is trusted as far as any lens sees
  near(f.numbers("widest", [800, 800, 720, 540, -0.2, 0]), [1.291], 0.06);
  assert.ok(f.numbers("widest", LENS)[0] > 1.5);
});

test("a lens fits a picture of another size", () =>
  {
  near(f.numbers("scale", [800, 900, 700, 500, 0.1, 0.2, 1440, 1080, 720, 540]), [400, 450, 350, 250, 0.1, 0.2], 1e-5);
  assert.deepEqual(f.ask(["scale", [800, 900, 700, 500, 0.1, 0.2, 1440, 1080, 1920, 1080]]), ["none"], "but not of another shape");
});
