// pose.c: where a marker is and how it is turned, from its corners.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight, LENS, near, rad, Swing } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const HALF = contract.gate.marker_mm / 2;

test("a marker's place and turn come back from its corners", () => {
  for (const pose of [[0, 0, 0, 0, 0, 2000], [0, rad(30), 0, 300, -200, 1500], [rad(-20), rad(-60), rad(10), -900, 100, 1200], [0, rad(75), 0, 0, 0, 1000],
                      [0, rad(20), 0, 2500, 0, 600], [0, 0, rad(90), 0, 300, 3000], [0, 0, rad(170), 0, 300, 3000]]) {
    const got = f.numbers("pose", [...LENS, ...pose, HALF, 0]);
    near(got.slice(0, 3), pose.slice(0, 3), 1e-3, "turn");
    near(got.slice(3, 6), pose.slice(3, 6), 0.5, "place");
    assert.ok(got[12] < 1e-3 && got[12] <= got[13], `errors ${got[12]} ${got[13]}`);
  }
});

test("the second answer is the tilt the other way", () => {
  const got = f.numbers("pose", [...LENS, 0, rad(40), 0, 0, 0, 4000, HALF, 0]);
  near([got[7]], [rad(-40)], 0.1);
});

test("half a pixel of noise moves a marker two metres away by less than 2 %", () => {
  const got = f.numbers("pose", [...LENS, 0, rad(30), 0, 0, 0, 2000, HALF, 0.5]);
  near([got[5]], [2000], 40);
});
const PLAIN = [800, 800, 720, 540, 0, 0];               // a pixel's distance from 720, 540 over 800: its angle
const corners = (pixels: number[], lens = PLAIN, env = {}) => f.ask(env, ["corners", [...lens, HALF, ...pixels]])[0];
const angles = (...at: [number, number][]) => at.flatMap(([x, y]) => [720 + 800 * rad(x), 540 + 800 * rad(y)]);

test("two turns, one after the other, are one", () => {
  const s = new Swing();
  near(s.numbers("after", [0, 0.3, 0, 0, 0.2, 0]).slice(0, 4), [0, 0.5, 0, 0.5], 1e-6, "round the same axis");
  near(s.numbers("after", [0, 0, 0, 0.1, 0.2, 0.3]).slice(0, 3), [0.1, 0.2, 0.3], 1e-6, "with none");
  near(s.numbers("after", [0, 2, 0, 0, -2, 0]), [0, 0, 0, 0, 0], 1e-6, "there and back");
  for (const [by, turn] of [[[0.5, 0, 0], [0, 0.7, 0]], [[1, -2, 0.5], [0.3, 1.1, -2]], [[0, 0, 3], [0, 0, 2]], [[1e-10, 0, 0], [0, 1, 0]]]) {
    const [, , , size, off] = s.numbers("after", [...by, ...turn]);
    assert.ok(off < 1e-8, `${by} after ${turn}: ${off} off`);
    assert.ok(size > 0.5 && size < 2 * Math.PI, `${size} radians`);
  }
});

test("corners that no sheet can have give no pose", () => {
  for (const [why, pixels, lens] of [
    ["a pixel the lens has no direction for", angles([-5, 5], [5, 5], [5, -5], [-5, -5]).with(0, 720 + 5000), [800, 800, 720, 540, -0.2, 0]],
    ["all around the camera", angles([90, 0], [0, 90], [-90, 0], [0, -90])],
    ["straight below it", angles([0, 90], [0, 90], [0, 90], [0, 90])],
    ["wider apart than a flat thing is seen", angles([-88, 1], [88, 1], [88, -1], [-88, -1])],
    ["in one point", angles([3, 3], [3, 3], [3, 3], [3, 3])],
  ] as [string, number[], number[]?][]) assert.equal(corners(pixels, lens), "none", why);
});

test("the camera's place on the sheet's axes: in front of it, and round it when the sheet is turned", () => {
  near(f.numbers("camera", [0, 0, 0, 100, -50, 2000]), [-100, 50, -2000], 1e-6);
  near(f.numbers("camera", [0, rad(90), 0, 0, 0, 2000]), [2000, 0, 0], 1e-3, "seen from its side");
  near(f.numbers("camera", [0, 0, rad(90), 300, 0, 1000]), [0, 300, -1000], 1e-3, "rolled");
});

test("with memory for one of the two answers that is both, without any, or for the first guess, there is none", () => {
  const seen = angles([-5, 5], [5, 5], [5, -5], [-5, -5]), got = corners(seen, PLAIN, { FAULT_ALLOC: "2" }).split(" ");
  assert.equal(got.length, 14);
  assert.deepEqual(got.slice(0, 6), got.slice(6, 12));
  assert.equal(got[12], got[13]);
  for (const FAULT_ALLOC of ["1", "1+"]) assert.equal(corners(seen, PLAIN, { FAULT_ALLOC }), "none");
});
