// turning.c: the gates, where their markers are looked for and what these looked like turn with the camera.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight, LENS, near, rad } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight, MARK = 0;
before(() => { f = new Flight(); MARK = f.marker("circle medium green right"); });
const W = 1440, H = 1080, EVERY = 17, LONG = contract.fly.hold_ms;
type Cmd = [string, ...number[][]];
type Vec = [number, number, number];
const BEGIN: Cmd = ["flight", [...LENS, W, H]];

/** A drone in one place whose camera turns round an axis, degrees by a time in ms, before a marker that is read until some time: all that the flight is told, picture by picture. told: how much of the turn is measured, or null. */
interface Scene { axis?: number; turned: (ms: number) => number; at?: Vec; readUntil: number; until: number; told?: (turn: Vec, ms: number) => Vec | null }
const about = (axis: number, degrees: number): Vec => [0, 0, 0].with(axis, rad(degrees)) as Vec;
const AXES = [1, 2, 0].map((_, i) => i);
/** Where a point is seen after that turn. */
function seen([x, y, z]: Vec, axis: number, degrees: number): Vec {
  const p = [x, y, z], [j, k] = [(axis + 1) % 3, (axis + 2) % 3], c = Math.cos(rad(degrees)), s = Math.sin(rad(degrees)), out = [...p];
  out[j] = c * p[j] - s * p[k];
  out[k] = s * p[j] + c * p[k];
  return out as Vec;
}
const marker = (ms: number, axis: number, degrees: number, at: Vec): Cmd => ["marker", [ms, ...about(axis, degrees), ...seen(at, axis, degrees), MARK]];
function fly({ axis = 1, turned, at = [-300, 0, 2500], readUntil, until, told = (turn) => turn }: Scene): Cmd[] {
  const cmds: Cmd[] = [BEGIN];
  for (let ms = EVERY; ms <= until; ms += EVERY) {
    const turn = ms > EVERY ? told(about(axis, turned(ms) - turned(ms - EVERY)), ms) : null;
    cmds.push(["turn", [ms, Number(turn !== null), ...(turn ?? [])]]);
    if (ms <= readUntil) cmds.push(marker(ms, axis, turned(ms), at));
  }
  return cmds;
}
const LAST = (ms: number) => Math.floor(ms / EVERY) * EVERY;
/** The box of what is solid of a gate; none: nothing in the picture. */
function drawn(cmds: Cmd[], ms: number) {
  const [n, x0, y0, x1, y1] = f.ask(...cmds as [Cmd], ["draw", [ms, 0, 0, W, H]]).at(-1)!.split(" ").map(Number);
  return { n, none: x1 < x0, box: [x0, y0, x1, y1] };
}
/** The same gate drawn at its marker as it truly is by then. */
const truth = (ms: number, axis: number, degrees: number, at: Vec = [-300, 0, 2500]) => drawn([BEGIN, marker(ms - EVERY, axis, degrees, at), marker(ms, axis, degrees, at)], ms).box;

test("in a fast turn whose pictures are too smeared to read, a gate stays at its marker, whichever way the camera turns", () => {
  for (const axis of AXES) for (const rate of [150, 400, 700]) for (const way of [1, -1]) {
    // it stands for 0.2 s, turns 25 degrees and stands again; the marker is not read from the turn's beginning on
    const turned = (ms: number) => way * Math.min(Math.max(0, (ms - 204) * rate / 1000), 25);
    for (const after of [60, 150, 400]) {
      const ms = LAST(204 + after), got = drawn(fly({ axis, turned, readUntil: 204, until: ms }), ms);
      near(got.box, truth(ms, axis, turned(ms)), 12, `axis ${axis}, ${way * rate} degrees a second, ${after} ms after`);
    }
  }
});

test("a gate leaves the picture together with its marker, and does not come back into it", () => {
  for (const way of [1, -1]) {
    const turned = (ms: number) => way * Math.min(Math.max(0, (ms - 204) * 0.4), 120);
    const at = (after: number) => drawn(fly({ turned, readUntil: 238, until: LAST(204 + after) }), LAST(204 + after));
    assert.equal(at(50).none, false, "it is still there");
    for (const after of [250, 350, 500, 650]) assert.equal(at(after).none, true, `${way * 400} degrees a second, ${after} ms after`);
  }
});

test("turned away and back, a gate is at its marker again", () => {
  const turned = (ms: number) => ms < 204 ? 0 : ms < 404 ? (ms - 204) * 0.3 : Math.max(0, 60 - (ms - 404) * 0.3), ms = LAST(700);
  near(drawn(fly({ turned, readUntil: 204, until: ms }), ms).box, truth(ms, 1, turned(ms)), 12);
});

test("a marker is looked for where the turn took it", () => {
  const turned = (ms: number) => Math.min(Math.max(0, (ms - 204) * 0.4), 30), ms = LAST(204 + 150);
  const [n, x0, y0, x1, y1] = f.ask(...fly({ turned, readUntil: 204, until: ms }) as [Cmd], ["windows", [ms]]).at(-1)!.split(" ").map(Number);
  const [x, y] = f.numbers("pixel", [...LENS, ...seen([-300, 0, 2500], 1, turned(ms))]);
  assert.equal(n, 1);
  near([(x0 + x1) / 2, (y0 + y1) / 2], [x, y], 12);
});

test("where a search found one some time ago turns too", () => {
  const cmds: Cmd[] = [BEGIN, ["turn", [100, 0]], ["marker", [100, 0, 0, 0, 0, 0, 2000, MARK, 1]], ["turn", [117, 1, ...about(1, 20)]], ["windows", [117]]];
  const [n, x0, , x1] = f.ask(...cmds as [Cmd]).at(-1)!.split(" ").map(Number), [x] = f.numbers("pixel", [...LENS, ...seen([0, 0, 2000], 1, 20)]);
  assert.equal(n, 1);
  near([(x0 + x1) / 2], [x], 12);
});

test("a turn that is not known goes on as it did, slower and slower, and none that never was", () => {
  const RATE = 0.2, turned = (ms: number) => Math.max(0, (ms - 204) * RATE), from = LAST(304), told = (turn: Vec, ms: number) => ms <= from ? turn : null;
  const ms = from + 4 * EVERY, on = turned(from) + RATE * 1200 * (1 - Math.exp(-4 * EVERY / 1200));
  near(drawn(fly({ turned, readUntil: 204, until: ms, told }), ms).box, truth(ms, 1, on), 12, "after four pictures");
  const RATE2 = 0.05, turned2 = (ms: number) => Math.max(0, (ms - 204) * RATE2), far = from + 20 * EVERY, by = turned2(from) + RATE2 * 1200 * (1 - Math.exp(-20 * EVERY / 1200));
  near(drawn(fly({ turned: turned2, readUntil: 204, until: far, told }), far).box, truth(far, 1, by), 10, "after twenty");
  const long = from + 34 * EVERY, slow = fly({ turned, readUntil: from, until: long, told });
  const middle = (cmds: Cmd[], at: number) => { const [x0, , x1] = drawn(cmds, at).box; return (x0 + x1) / 2; };
  assert.ok(middle(slow, long) > middle(slow, from + EVERY) - 1, "never back");
  const never = fly({ turned: () => 0, readUntil: 204, until: 408, told: () => null });
  assert.deepEqual(drawn(never, 408), drawn(never.filter(([name]) => name !== "turn"), 408));
});

test("the first turn told is not taken: nothing says since when", () => {
  const cmds: Cmd[] = [BEGIN, marker(100, 1, 0, [0, 0, 2500]), marker(117, 1, 0, [0, 0, 2500])];
  assert.deepEqual(drawn([...cmds, ["turn", [117, 1, ...about(1, 20)]]], 117), drawn(cmds, 117));
  assert.deepEqual(drawn([...cmds, ["turn", [117, 0]], ["turn", [117, 1, ...about(1, 20)]]], 117), drawn(cmds, 117), "nor one of the same picture");
  assert.deepEqual(drawn([...cmds, ["turn", [117, 0]], ["turn", [110, 1, ...about(1, 20)]]], 117), drawn(cmds, 117), "nor one of an earlier one");
});

test("a gate is drawn ahead with the turn: where it will be when it is seen", () => {
  const RATE = 0.15, turned = (ms: number) => Math.max(0, (ms - 204) * RATE), now = LAST(204 + 150), got = drawn(fly({ turned, readUntil: now, until: now }), now + 33);
  assert.equal(got.none, false);
  near(got.box, truth(now + 33, 1, turned(now + 33)), 10);
});

test("pictures that come at another pace: what counts is how fast the camera turns", () => {
  const cmds: Cmd[] = [BEGIN, marker(100, 1, 0, [0, 0, 2500]), marker(150, 1, 0, [0, 0, 2500]), ["turn", [150, 0]], ["turn", [200, 1, ...about(1, 3)]], ["turn", [250, 1, ...about(1, 3)]], ["turn", [300, 1, ...about(1, 3)]], ["turn", [350, 0]]];
  near(drawn(cmds, 350).box, truth(350, 1, 9 + 3 * Math.exp(-50 / 1200), [0, 0, 2500]), 6, "one not known after three of 50 ms");
});

test("a camera that trembles does not make a gate tremble as much ahead", () => {
  const tremble = 0.15, turned = (ms: number) => ms < 204 ? 0 : (Math.round(ms / EVERY) % 2 ? tremble : -tremble), xs = [30, 31, 32, 33, 34, 35].map((n) => {
    const [x0, , x1] = drawn(fly({ turned, readUntil: n * EVERY, until: n * EVERY }), n * EVERY + 33).box;
    return (x0 + x1) / 2;
  });
  const steps = xs.slice(1).map((x, i) => Math.abs(x - xs[i])), itself = 2 * rad(tremble) * LENS[0];
  assert.ok(Math.max(...steps) < 2.6 * itself, `${steps.join(" ")} pixels, the camera itself ${itself}`);
});

test("flying straight on, told that the camera does not turn, a gate is drawn as when nothing is told", () => {
  const at = (ms: number): Vec => [200, 0, 2500 - 3 * ms], cmds: Cmd[] = [BEGIN];
  for (let ms = EVERY; ms <= 500; ms += EVERY) cmds.push(["turn", [ms, 1, 0, 0, 0]], marker(ms, 1, 0, at(ms)));
  for (const later of [0, 100, 300, LONG]) assert.deepEqual(drawn(cmds, LAST(500) + later), drawn(cmds.filter(([name]) => name !== "turn"), LAST(500) + later), `${later} ms`);
});
