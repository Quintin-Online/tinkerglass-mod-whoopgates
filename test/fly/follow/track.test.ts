// track.c: a gate that keeps its place between pictures and goes when its marker does.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight, near } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
type Pose = [number, number, number, number, number, number];
const FAR: Pose = [0, 0, 0, 9999, 9999, 9999];
/** what "at" says after markers seen at some times */
const after_ = (seen: { ms: number; pose: Pose; other?: Pose; errors?: [number, number] }[], ...at: number[]) =>
  f.ask(["forget"], ...seen.map((s) => ["see", [s.ms, ...s.pose, ...(s.other ?? FAR), ...(s.errors ?? [0.1, 9])]] as [string, number[]]), ...at.map((ms) => ["at", [ms]] as [string, number[]]))
    .slice(1 + seen.length).map((a) => a === "lost" ? a : a.split(" ").map(Number));

test("a marker never seen is nowhere", () => assert.deepEqual(after_([], 0), ["lost"]));

test("a marker at rest stays where it is", () => {
  const pose: Pose = [0, 0.5, 0, 100, 0, 2000];
  for (const got of after_([0, 30, 60].map((ms) => ({ ms, pose })), 60, 100)) near(got as number[], pose, 1e-6);
});

test("between pictures it goes on as it moved", () => {
  const seen = Array.from({ length: 20 }, (_, i) => ({ ms: i * 30, pose: [0, i * 0.03, 0, i * 30, 0, 3000 - i * 60] as Pose }));
  const [got] = after_(seen, 19 * 30 + 30);
  near((got as number[]).slice(0, 3), [0, 0.6, 0], 0.02, "turn");
  near((got as number[]).slice(3), [600, 0, 1800], 15, "place");
});

test("it is gone once it was not seen for the contract's time, and starts anew after", () => {
  const pose: Pose = [0, 0, 0, 0, 0, 1000], hold = contract.fly.hold_ms;
  const [still, gone] = after_([{ ms: -30, pose }, { ms: 0, pose }], hold, hold + 1);
  near(still as number[], pose, 1e-6);
  assert.equal(gone, "lost");
  const back: Pose = [0, 0, 0, 500, 0, 1500];
  near(after_([{ ms: 0, pose }, { ms: 5000, pose: back }], 5000)[0] as number[], back, 1e-6);
});

test("a marker seen only once is soon gone: how it moves is not known", () => {
  const pose: Pose = [0, 0, 0, 0, 0, 1000], [still, gone] = after_([{ ms: 0, pose }], 100, 101);
  near(still as number[], pose, 1e-6);
  assert.equal(gone, "lost");
});

test("of two tilts that fit about equally it keeps the one it had", () => {
  const a: Pose = [0, 0.6, 0, 0, 0, 4000], b: Pose = [0, -0.6, 0, 0, 0, 4000];
  const [got] = after_([{ ms: 0, pose: a, other: b, errors: [0.1, 0.9] }, { ms: 30, pose: b, other: a, errors: [0.20, 0.22] }], 30);
  near(got as number[], a, 0.01);
  const [worse] = after_([{ ms: 0, pose: a, other: b, errors: [0.1, 0.9] }, { ms: 30, pose: b, other: a, errors: [0.12, 1.0] }], 30);
  near(worse as number[], a, 0.01, "one picture that fits the other better");
  const [clear] = after_([{ ms: 0, pose: a, other: b, errors: [0.20, 0.22] }, ...[30, 60, 90, 120, 150, 180].map((ms) => ({ ms, pose: b, other: a, errors: [0.1, 2] as [number, number] }))], 180);
  near([(clear as number[])[1]], [-0.6], 0.15);
});

test("a tilt that fits more than a pixel worse than the other is not kept", () => {
  // before a gate in a recording of the goggles: 4.3 pixels off with the tilt it had, 1 with the other
  const a: Pose = [0, 0.1, 0, 0, 0, 1000], b: Pose = [0, -1.1, 0, 0, 0, 1000];
  const [got] = after_([{ ms: 0, pose: a, other: b, errors: [0.1, 0.9] }, ...[30, 60, 90, 120, 150, 180].map((ms) => ({ ms, pose: b, other: a, errors: [1, 4.3] as [number, number] }))], 180);
  near([(got as number[])[1]], [-1.1], 0.15);
});

/** a drone that turns at rad a ms sees a marker 2 m ahead go by */
const turning = (rate: number, n: number) => Array.from({ length: n }, (_, i) => { const a = i * 30 * rate; return { ms: i * 30, pose: [0, a, 0, 2000 * Math.sin(a), 0, 2000 * Math.cos(a)] as Pose }; });

/** What a speed of 1 a ms still brings, ms after it was last seen, when it was seen every 30 ms: it fades between those too. */
const fades = (ms: number) => 1 - Math.exp(-ms / 1200), FADED = (ms: number) => 30 * fades(ms) / fades(30), LONG = contract.fly.hold_ms;

test("while it is not seen it goes on as it did, slower and slower", () => {
  const moving = Array.from({ length: 20 }, (_, i) => ({ ms: i * 30, pose: [0, 0, 0, 400, 0, 3000 - i * 30] as Pose }));
  for (const ms of [30, 300, LONG]) near((after_(moving, 570 + ms)[0] as number[]).slice(3), [400, 0, 3000 - 570 - FADED(ms)], 10, `${ms} ms`);
  const turned = turning(0.001, 20), got = after_(turned, 570 + LONG)[0] as number[];
  assert.ok(got[1] > 0.57 && got[1] < 0.57 + 0.3, `turn: that fades sooner: ${got[1]}`);
  near([Math.hypot(got[3] - turned[19].pose[3], got[5] - turned[19].pose[5])], [2 * FADED(LONG)], 60, "place: no further than its speed takes it");
});

test("flying on at a whoop's speed, the drone has passed the gate before it is gone", () => {
  // lost 45 cm before it at 1.3 m a second, as measured in a recording of the goggles (2026-12-09)
  const seen = Array.from({ length: 20 }, (_, i) => ({ ms: i * 30, pose: [0, 0, 0, 300, 0, 450 + 1.3 * (570 - i * 30)] as Pose }));
  assert.ok((after_(seen, 570 + 450)[0] as number[])[5] < 0);
});

test("flying straight through a gate beside its marker, the gate stays where it is and does not go aside with the marker", () => {
  // the marker leaves the picture 60 cm before the gate, as in a recording of the goggles (2026-12-10), where the gates went out of the way
  const SPEED = 1.5, at = (ms: number): Pose => [0, 0, 0, 500, 0, 600 + SPEED * (570 - ms)];
  const seen = Array.from({ length: 20 }, (_, i) => ({ ms: i * 30, pose: at(i * 30) }));
  for (const ms of [100, 200, 300]) {
    const [, turn, , x, , z] = after_(seen, 570 + ms)[0] as number[];
    near([x - 500 * Math.cos(turn), z + 500 * Math.sin(turn)], [0, 600 - FADED(ms) * SPEED], 25, `the gate's middle after ${ms} ms`);
  }
});

test("a marker read twice, its tilt badly, keeps about that tilt while it is not seen", () => {
  // as in a recording of the goggles (2026-12-09): two pictures 17 ms apart, then blur; its gate turned until it was seen from its edge
  for (const off of [0.15, -0.15]) for (const ms of [100, 300, LONG]) {
    const [got] = after_([{ ms: 0, pose: [0, 0.5, 0, 0, 0, 2000] }, { ms: 17, pose: [0, 0.5 + off, 0, 0, 0, 2000] }], 17 + ms);
    near([(got as number[])[1]], [0.5 + off], 0.25, `${off} rad off, ${ms} ms`);
  }
});

test("a marker at rest whose tilt is read badly stays where it is when it is lost", () => {
  let n = 1;
  const off = () => { n = n * 48271 % 2147483647; return (n / 2147483647 - 0.5) * 0.2; };              // up to 6 degrees either way, as far markers are read
  const seen = Array.from({ length: 25 }, (_, i) => ({ ms: i * 40, pose: [off(), off(), off(), 0, 0, 2500] as Pose }));
  for (let k = 10; k <= 25; k++) for (const ms of [300, LONG]) near((after_(seen.slice(0, k), (k - 1) * 40 + ms)[0] as number[]).slice(3), [0, 0, 2500], 1, `${k} pictures, ${ms} ms`);
});

test("up, down, aside: every way goes on alike", () => {
  for (const [dx, dy, dz] of [[1, 0, 0], [0, 1, 0], [0, -1, 0], [0.5, -0.7, -1]]) {
    const at = (ms: number): Pose => [0, 0, 0, 100 + dx * ms, 50 + dy * ms, 4000 + dz * ms];
    near(after_(Array.from({ length: 20 }, (_, i) => ({ ms: i * 30, pose: at(i * 30) })), 570 + LONG)[0] as number[], at(570 + FADED(LONG)), 10, `${dx} ${dy} ${dz}`);
  }
});

test("nodding, turning and rolling, seen from the front or aside, bring it no further than its speed", () => {
  const RATE = 0.002;                   // rad a ms
  for (const aside of [0, Math.PI / 4]) for (const axis of [0, 1, 2]) {
    const start = [600, 300, 2000], [j, k] = [(axis + 1) % 3, (axis + 2) % 3];
    const at = (ms: number) => { const a = ms * RATE, p = [...start]; p[j] = start[j] * Math.cos(a) - start[k] * Math.sin(a); p[k] = start[j] * Math.sin(a) + start[k] * Math.cos(a); return p; };
    const seen = Array.from({ length: 20 }, (_, i) => { const turn = [0, aside, 0]; turn[axis] += i * 30 * RATE; return { ms: i * 30, pose: [...turn, ...at(i * 30)] as Pose }; });
    const got = (after_(seen, 570 + LONG)[0] as number[]).slice(3), last = at(570), gone = Math.hypot(...got.map((v, i) => v - last[i]));
    assert.ok(gone < Math.hypot(start[j], start[k]) * RATE * FADED(LONG) * 1.1, `axis ${axis}, ${aside}: ${gone}`);
  }
});

test("seen again after a while, it is where it is seen", () => {
  const back: Pose = [0, 0.3, 0, 900, 0, 1500];
  near(after_([...turning(0.001, 20), { ms: 570 + 400, pose: back }], 970, 1000)[0] as number[], back, 1e-6);
});

test("noise is smoothed", () => {
  const seen = Array.from({ length: 40 }, (_, i) => ({ ms: i * 30, pose: [0, 0, 0, i % 2 ? 10 : -10, 0, 2000] as Pose }));
  const xs = [30, 31, 32, 33, 34, 35, 36, 37, 38, 39].map((n) => (after_(seen.slice(0, n), (n - 1) * 30)[0] as number[])[3]);
  assert.ok(Math.max(...xs.map(Math.abs)) < 8, xs.join(" "));
});

test("a drone that rolls over keeps its gate with it, either way round and wherever the pictures fall", () => {
  for (const pictures of [40, 41, 42, 43.5, -41, -42]) {                                                                 // for a whole turn
    const turn = (i: number) => { const a = (i * 360 / pictures) % 360; return (Math.abs(a) > 180 ? a - Math.sign(a) * 360 : a) * Math.PI / 180; };      // the finder's names: up to half a turn
    const seen = Array.from({ length: 80 }, (_, i) => ({ ms: i * 30, pose: [0, 0, turn(i), 0, 0, 2000] as Pose }));
    for (let n = 5; n <= 80; n++) {
      const got = (after_(seen.slice(0, n), (n - 1) * 30)[0] as number[])[2], off = Math.atan2(Math.sin(got - turn(n - 1)), Math.cos(got - turn(n - 1)));
      assert.ok(Math.abs(off) < 0.1, `${pictures} a turn, picture ${n}: ${off * 180 / Math.PI} degrees off`);
    }
  }
});

test("a drone that flips over keeps its gate with it", () => {
  for (const axis of [0, 1]) for (const pictures of [80, 83, -81]) {
    const turn = (i: number) => { const a = (i * 360 / pictures) % 360; return (Math.abs(a) > 180 ? a - Math.sign(a) * 360 : a) * Math.PI / 180; };
    const seen = Array.from({ length: 120 }, (_, i) => { const pose: Pose = [0, 0, 0, 0, 0, 2000]; pose[axis] = turn(i); return { ms: i * 16, pose }; });
    for (let n = 30; n <= 120; n++) {
      const got = (after_(seen.slice(0, n), (n - 1) * 16)[0] as number[])[axis], off = Math.atan2(Math.sin(got - turn(n - 1)), Math.cos(got - turn(n - 1)));
      assert.ok(Math.abs(off) < 0.35, `axis ${axis}, ${pictures} a turn, picture ${n}: ${off * 180 / Math.PI} degrees off`);
    }
  }
});

/** The tilt taken from a second picture, whose two answers are these, after one of 0.6 rad: the second picture is taken as it is. */
function second(answers: [number, number], errors: [number, number]) {
  const pose = (tilt: number): Pose => [0, tilt, 0, 0, 0, 4000];
  const [got] = after_([{ ms: 0, pose: pose(0.6), other: pose(-0.6), errors: [0.1, 0.9] }, { ms: 30, pose: pose(answers[0]), other: pose(answers[1]), errors }], 30);
  return Math.round((got as number[])[1] * 10) / 10;
}
test("the tilt it had is kept only while it fits less than ten times worse", () => {
  assert.equal(second([-0.6, 0.6], [0.02, 0.19]), 0.6);
  assert.equal(second([-0.6, 0.6], [0.02, 0.21]), -0.6);
});

test("and less than a pixel worse", () => {
  assert.equal(second([-0.6, 0.6], [1, 1.98]), 0.6);
  assert.equal(second([-0.6, 0.6], [1, 2.02]), -0.6);
});

test("when the better answer is the tilt it had, the other one is not taken", () => {
  assert.equal(second([0.6, -0.6], [0.2, 0.22]), 0.6);
  assert.equal(second([0.5, -0.6], [0.2, 0.22]), 0.5);
});

test("seen twice, it goes on at the speed between the two, however far apart they are", () => {
  for (const gap of [10, 17, 100]) {
    const [got] = after_([{ ms: 0, pose: [0, 0, 0, 0, 0, 3000] }, { ms: gap, pose: [0, 0, 0, 0, 0, 3000 - 2 * gap] }], gap + 50);
    near([(got as number[])[5]], [3000 - 2 * gap - 2 * 50], 6, `${gap} ms`);
  }
});

test("seen twice, it goes on rolling as it did, and tilting by the part of 30 ms in 230: a tilt is read badly", () => {
  const goes = 300 * (1 - Math.exp(-30 / 300)) / 30;            // so many times what it did in 30 ms, in the next 30
  for (const [axis, part] of [[2, 1], [0, 30 / 230], [1, 30 / 230]]) {
    const pose: Pose = [0, 0, 0, 0, 0, 2000], turned: Pose = [...pose];
    turned[axis] = 0.1;
    const wanted = pose.slice(0, 3);
    wanted[axis] = 0.1 + 0.1 * part * goes;
    near((after_([{ ms: 0, pose }, { ms: 30, pose: turned }], 60)[0] as number[]).slice(0, 3), wanted, 1e-6, `axis ${axis}`);
  }
});

test("a roll goes on longer than a nod: it is read well", () => {
  const rolls = Array.from({ length: 20 }, (_, i) => ({ ms: i * 30, pose: [0, 0, i * 0.03, 0, 0, 2000] as Pose })), got = after_(rolls, 570 + LONG)[0] as number[];
  near([got[2]], [0.57 + 0.001 * 300 * (1 - Math.exp(-LONG / 300))], 0.03);
});

test("a nod goes on like a turn", () => {
  const nods = turning(0.001, 20).map(({ ms, pose }) => ({ ms, pose: [pose[1], 0, 0, 0, -pose[3], pose[5]] as Pose })), got = after_(nods, 570 + LONG)[0] as number[];
  assert.ok(got[0] > 0.57 && got[0] < 0.57 + 0.3, `${got[0]}`);
});

test("after 0.3 s without it the next sight counts alone, before that it is weighed against what was expected", () => {
  const at = (ms: number) => (after_([{ ms: -30, pose: [0, 0, 0, 0, 0, 2000] }, { ms: 0, pose: [0, 0, 0, 0, 0, 2000] }, { ms, pose: [0, 0, 0, 100, 0, 2000] }], ms)[0] as number[])[3];
  near([at(300), at(301)], [60, 100], 1e-6);
});
