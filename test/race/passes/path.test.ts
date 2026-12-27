// path.c: where the drone meets a gate's plane, from its places before the camera lost the marker.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight, near } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
type Place = [ms: number, x: number, y: number, z: number];
const end = (places: Place[]) => f.ask(["trail_begin"], ...places.map((p) => ["sight", p] as [string, number[]]), ["path"]).at(-1)!;
const met = (places: Place[]) => { const said = end(places); assert.notEqual(said, "none"); return said.split(" ").map(Number); };
/** n pictures up to one 700 mm before the plane, at so many mm a ms. */
const straight = (n: number, [vx, vy, vz]: number[], [x, y] = [0, 0], every = 17): Place[] => Array.from({ length: n }, (_, i) => { const ms = (i + 1 - n) * every; return [ms + 5000, x + vx * ms, y + vy * ms, -700 + vz * ms]; });

test("straight at the gate it ends where it is", () => near(met(straight(30, [0, 0, 2], [40, -460])), [40, -460], 0.01));

test("of its way sideways and in height half is taken on: that is read badly", () => near(met(straight(30, [0.4, -0.2, 2], [100, -300])), [100 + 0.4 * 350 / 2, -300 - 0.2 * 350 / 2], 0.01));

test("some places read wrong do not turn the path", () => {
  const places = straight(30, [0, 0, 2], [0, -460]);
  for (const i of [6, 13, 20, 27]) places[i][2] += 900;
  near(met(places), [0, -460], 15);
});

test("some places read wrong do not turn a path that goes sideways", () => {
  const places = straight(30, [0.4, 0, 2], [0, -460]);
  for (const i of [6, 13, 20, 27]) places[i][1] += 900;
  near(met(places), [70, -460], 5);
});

test("only the last half second counts", () => {
  const places = straight(60, [0, 0, 2], [0, -460]);
  for (const p of places) if (p[0] < 5000 - 500) p[1] += 2000;
  near(met(places), [0, -460], 0.01);
  met(straight(5, [0, 0, 2], [0, 0], 120));
  assert.equal(end(straight(5, [0, 0, 2], [0, 0], 126)), "none", "the fifth is 504 ms old");
});

test("without enough places, or not coming nearer, or too slowly to know, there is none", () => {
  assert.equal(end([]), "none");
  assert.equal(end(straight(4, [0, 0, 2])), "none");
  met(straight(5, [0, 0, 2]));
  assert.equal(end(straight(30, [0, 0, -1])), "none");
  assert.equal(end(straight(30, [1, 0, 0])), "none");
  assert.equal(end(straight(30, [0, 0, 0.55])), "none", "1.3 s to go");
  met(straight(30, [0, 0, 0.62]));              // 1.13 s
});

test("places all read at one time say nothing of the way", () => assert.equal(end(straight(8, [0, 0, 2], [0, 0], 0)), "none"));
