// flight.c and tubes.c: from a marker's corners to a gate over the picture.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import contract from "../../../contract.json" with { type: "json" };
import { Flight, LENS, near, rad } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
const GATE = "circle medium green right";
let MARK = 0;
before(() => { f = new Flight(); MARK = f.marker(GATE); });
const W = 1440, H = 1080, { gate: G } = contract;
const course = (): [string, number[]] => ["flight", [...LENS, W, H]];
type Cmd = [string, ...number[][]];
const see = (ms: number, turned: number, at: number[], number = MARK): Cmd => ["marker", [ms, 0, rad(turned), 0, ...at, number]];
/** gates drawn, and the middle, width and height of what is solid */
function draw(ms: number, before: Cmd[], [dx, dy] = [0, 0], canvas = [W, H]) {
  const [n, x0, y0, x1, y1, rgb] = f.ask(course(), ...before, ["draw", [ms, dx, dy, ...canvas]]).at(-1)!.split(" ").map(Number);
  return { n, x: (x0 + x1) / 2, y: (y0 + y1) / 2, w: x1 - x0, h: y1 - y0, rgb };
}
/** A marker at rest, followed until ms. */
const rest = (ms: number, at: number[]): Cmd[] => [see(ms - 30, 0, at), see(ms, 0, at)];
/** From the marker's middle to the gate's, on the sheet, mm. */
const BESIDE = Math.max(...contract.paper.width_mm) / 2 + G.clear_mm + 2 * G.tube_mm + G.openings_mm[1] / 2;

test("the gate stands beside its marker, at its size, in its colour", () => {
  const got = draw(0, [see(0, 0, [0, 0, 3000])]), [x, y] = f.numbers("pixel", [...LENS, BESIDE, 0, 3000]);
  assert.equal(got.n, 1);
  near([got.x, got.y], [x, y], 3);
  const [left] = f.numbers("pixel", [...LENS, BESIDE - G.openings_mm[1] / 2 - 2 * G.tube_mm, 0, 3000]), [right] = f.numbers("pixel", [...LENS, BESIDE + G.openings_mm[1] / 2 + 2 * G.tube_mm, 0, 3000]);
  near([got.w], [right - left], 4);
  assert.ok((got.rgb >> 8 & 255) > (got.rgb >> 16 & 255) + 60 && (got.rgb >> 8 & 255) > (got.rgb & 255) + 60, got.rgb.toString(16));
});

test("a gate above or below stands there, at its size", () => {
  const up = G.marker_top_mm + G.marker_mm / 2, off = G.clear_mm + 2 * G.tube_mm + G.openings_mm[1] / 2;      // from the marker's middle to the paper's top; from the paper's edge to the gate's middle
  for (const [side, y] of [["above", -up - off], ["below", Math.max(...contract.paper.height_mm) - up + off]] as const) {
    const got = draw(0, [see(0, 0, [0, 0, 3000], f.marker(`circle medium green ${side}`))]), r = G.openings_mm[1] / 2 + 2 * G.tube_mm;
    near([got.x, got.y], f.numbers("pixel", [...LENS, 0, y, 3000]), 3, side);
    near([got.h], [f.numbers("pixel", [...LENS, 0, y + r, 3000])[1] - f.numbers("pixel", [...LENS, 0, y - r, 3000])[1]], 4, side);
  }
});

test("a marker seen from the side has its gate turned as much", () => {
  const front = draw(0, [see(0, 0, [0, 0, 3000])]);
  for (const deg of [30, 60]) {
    const got = draw(0, [see(0, deg, [0, 0, 3000])]), mid = [BESIDE * Math.cos(rad(deg)), 0, 3000 - BESIDE * Math.sin(rad(deg))];
    near([got.x, got.y], f.numbers("pixel", [...LENS, ...mid]), 12);
    const far = mid[2] / 3000;
    near([got.w * far / front.w], [Math.cos(rad(deg))], 0.12, `turned ${deg}`);
    assert.ok(got.h > front.h, "and is as high as before, or higher where it is nearer");
  }
});

test("the drone turns: the gate moves over the picture with its marker", () => {
  const seen = Array.from({ length: 10 }, (_, i) => see(i * 33, i, [i * 60, 0, 3000]));
  const got = draw(330, seen), want = draw(0, [see(0, 10, [600, 0, 3000])]);
  near([got.x, got.y, got.w], [want.x, want.y, want.w], 6);
});

test("on the panel the gate is where the picture is", () => {
  const a = draw(0, [see(0, 0, [0, 0, 3000])]), b = draw(0, [see(0, 0, [0, 0, 3000])], [240, 10], [1920, 1080]);
  near([b.x, b.y], [a.x + 240, a.y + 10], 0.01);
});

test("a gate stops at the picture's edges, also where the panel goes on", () => {
  const [dx, dy] = [240, 100], edges = [dx, dy, dx + W - 1, dy + H - 1];
  for (const [edge, x, y] of [[0, -2190, 0], [1, 0, -1475], [2, 2190, 0], [3, 0, 1475]]) {
    const box = f.ask(course(), see(0, 0, [x - BESIDE, y, 2000]), ["draw", [0, dx, dy, W + 2 * dx, H + 2 * dy]]).at(-1)!.split(" ").map(Number).slice(1, 5);
    assert.equal(box[edge], edges[edge], `edge ${edge}: ${box}`);
    assert.ok(box[0] >= edges[0] && box[1] >= edges[1] && box[2] <= edges[2] && box[3] <= edges[3], `${box}`);
  }
});

test("a marker that is not a gate's has none drawn, nor one whose marker is long gone", () => {
  for (const number of [0, G.max + 1, contract.calibration.first]) assert.equal(draw(0, [see(0, 0, [0, 0, 3000], number)]).n, 0);
  assert.equal(draw(contract.fly.hold_ms + 1, [see(0, 0, [0, 0, 3000])]).n, 0);
});

test("flying past, only the part of a gate the lens can see is drawn", () => {
  // the sheet stands along the way, 30 cm to the left; the gate begins beside the drone and ends behind it
  const ahead = LENS[2] + 1270, wide: [string, number[]] = ["flight", [LENS[0], LENS[1], ahead, 1000, LENS[4], LENS[5], 3000, 2000]];
  for (const shape of ["circle", "arch", "square"]) {
    const [n, x0, , x1] = f.ask(wide, see(0, 90, [-300, 0, 150], f.marker(`${shape} small red right`)), ["draw", [0, 0, 0, 3000, 2000]]).at(-1)!.split(" ").map(Number);
    assert.ok(n === 1 && x1 - x0 > 100 && x1 < ahead, `${shape}: ${x0} to ${x1}`);
  }
});

test("a gate far away has a line of two pixels at least, and one right before the lens a line of 64 at most", () => {
  const solid = (at: number[]) => Number(f.ask(course(), see(0, 0, at), ["solid", [0, 0, 0, W, H]]).at(-1)), far = [0, 0, 20000], close = [-200, 0, 100];
  const round = Math.PI * draw(0, [see(0, 0, far)]).w;
  assert.ok(solid(far) > 2 * round, `${solid(far)} pixels on ${round}`);
  assert.ok(solid(close) > 0 && solid(close) < 1.1 * 64 * H, `${solid(close)} pixels from the top to the bottom`);
});

test("an arch is open at its feet", () => {
  const { x, y, h } = draw(0, [see(0, 0, [0, 0, 3000], f.marker("arch medium green right"))]);
  assert.equal(f.ask(course(), see(0, 0, [0, 0, 3000], f.marker("arch medium green right")), ["lit", [0, x, y + h / 2 - 3]]).at(-1), "0");
  assert.equal(f.ask(course(), see(0, 0, [0, 0, 3000], f.marker("arch medium green right")), ["lit", [0, x, y - h / 2 + 2]]).at(-1), "1");
});

test("the part of a gate the lens can see is in one piece, wherever its line begins", () => {
  // the sheet stands along the way, 30 cm to the right; the gate begins beside the drone and ends behind it
  const ahead = 1500, wide: [string, number[]] = ["flight", [LENS[0], LENS[1], ahead, 1000, LENS[4], LENS[5], 3000, 2000]];
  for (const shape of contract.gate.shapes) {
    const [box, pieces] = f.ask(wide, see(0, -90, [300, 0, 150], f.marker(`${shape} small red left`)), ["draw", [0, 0, 0, 3000, 2000]], ["pieces", [0, 0, 0, 3000, 2000]]).slice(-2);
    const [n, x0, , x1] = box.split(" ").map(Number);
    assert.ok(n === 1 && x1 - x0 > 100 && x0 > ahead, `${shape}: ${x0} to ${x1}`);
    assert.equal(pieces, "1", shape);
  }
});

test("a known marker is looked for around where it will be", () => {
  const [n, x0, y0, x1, y1] = f.ask(course(), see(0, 0, [0, 0, 2000]), see(100, 0, [100, 0, 2000]), ["windows", [120]]).at(-1)!.split(" ").map(Number);
  assert.equal(n, 1);
  const [x, y] = f.numbers("pixel", [...LENS, 120, 0, 2000]), size = LENS[0] * G.marker_mm / 2000;
  near([(x0 + x1) / 2, (y0 + y1) / 2], [x, y], 12);
  assert.ok(x1 - x0 > 1.5 * size + 60 && x1 - x0 < 1.5 * size + 120, `${x1 - x0} for a marker of ${size}`);
});

test("windows end with the picture, and there is none for a marker beside it or gone", () => {
  const [n, , , x1] = f.ask(course(), see(0, 0, [1500, 0, 1400]), ["windows", [0]]).at(-1)!.split(" ").map(Number).slice(0, 4);
  assert.deepEqual([n, x1 <= W], [1, true]);
  assert.equal(f.ask(course(), see(0, 0, [6000, 0, 1000]), ["windows", [0]]).at(-1), "0");
  assert.equal(f.ask(course(), see(0, 0, [0, 0, 1000]), ["windows", [contract.fly.hold_ms + 1]]).at(-1), "0");
  assert.equal(f.ask(course(), ["windows", [0]]).at(-1), "0");
});

test("a marker found some time ago is looked for in a larger part, and its gate drawn once it is there", () => {
  const hint: Cmd = ["marker", [5000, 0, 0, 0, 0, 0, 2000, MARK, 1]], wide = (w: string) => { const [n, x0, , x1] = w.split(" ").map(Number); return n && x1 - x0; };
  const [found, none] = f.ask(course(), hint, ["windows", [5000]], ["draw", [5000, 0, 0, W, H]]).slice(-2);
  const [sure] = f.ask(course(), see(5000, 0, [0, 0, 2000]), ["windows", [5000]]).slice(-1);
  assert.ok(wide(found) > 1.5 * wide(sure) && wide(sure) > 0, `${found}, ${sure}`);
  assert.match(none, /^0 /);
  assert.equal(draw(5000, [hint, see(5000, 0, [50, 0, 2000])]).n, 1);
  assert.equal(f.ask(course(), hint, ["windows", [5000 + 301]]).at(-1), "0", "soon it says nothing any more");
});

test("the longer a marker is not seen, the larger the part it is looked for in", () => {
  const wide = (ms: number) => { const [, x0, , x1] = f.ask(course(), ...rest(0, [0, 0, 2000]), ["windows", [ms]]).at(-1)!.split(" ").map(Number); return x1 - x0; }, long = contract.fly.hold_ms;
  assert.ok(wide(400) > wide(0) + 150 && wide(long) >= wide(400) && wide(long) < wide(0) + 400, [0, 400, long].map(wide).join(" "));
});

test("a gate whose marker is lost stays, and the marker is looked for where the search finds it too", () => {
  const found: Cmd = ["marker", [400, 0, 0, 0, 900, 0, 2000, MARK, 1]], lost = rest(0, [-300, 0, 2000]);
  const [windows, drawn] = f.ask(course(), ...lost, found, ["windows", [400]], ["draw", [400, 0, 0, W, H]]).slice(-2);
  assert.equal(windows.split(" ")[0], "2");
  assert.deepEqual([5, 10].map((i) => Number(windows.split(" ")[i])), [MARK, MARK], "both for the same marker");
  assert.deepEqual(drawn, f.ask(course(), ...lost, ["draw", [400, 0, 0, W, H]]).at(-1));
  assert.deepEqual(draw(400, [...lost, found, see(400, 0, [900, 0, 2000])]), draw(400, [see(400, 0, [900, 0, 2000])]));
  assert.equal(f.ask(course(), ...lost, found, see(400, 0, [900, 0, 2000]), ["windows", [400]]).at(-1)!.split(" ")[0], "1");
});

test("what was found some time ago does not move a gate that is followed, nor is it looked for there", () => {
  const followed = [see(80, 0, [0, 0, 2000]), see(100, 0, [0, 0, 2000])], found = (ms: number): Cmd => ["marker", [ms, 0, 0, 0, 900, 0, 2000, MARK, 1]], windows = (ms: number) => f.ask(course(), ...followed, found(ms), ["windows", [ms]]).at(-1)!.split(" ")[0];
  assert.deepEqual([windows(200), windows(201)], ["1", "2"], "not read for more than 0.1 s it may be somewhere else");
  const now = draw(100, [see(100, 0, [0, 0, 2000]), ["marker", [100, 0, 0, 0, 900, 0, 2000, MARK, 1]]]), want = draw(100, [see(100, 0, [0, 0, 2000])]);
  assert.deepEqual(now, want);
});

test("the last of the gates' numbers has a gate too", () => assert.equal(draw(0, [see(0, 0, [0, 0, 3000], G.max)]).n, 1));

test("no more markers are looked for than there is room for", () => {
  const ten = Array.from({ length: 10 }, (_, i) => see(0, 0, [i * 100 - 500, 0, 3000], 1 + i));
  assert.equal(f.ask(course(), ...ten, ["windows", [0]]).at(-1)!.split(" ")[0], "8");
  assert.equal(f.ask(course(), ...ten.slice(0, 7), ["windows", [0]]).at(-1)!.split(" ")[0], "7");
});

test("a marker further aside than the lens sees is not looked for, nor its gate drawn, where the lens's formula would put it", () => {
  // the formula of this lens turns back 60 degrees aside: further out it leads into the picture again
  const bent = [860, 860, 720, 540, -0.3, 0], [widest] = f.numbers("widest", bent), begin: Cmd = ["flight", [...bent, W, H]];
  assert.ok(widest > rad(55) && widest < rad(65), String(widest));
  // flown past at 2 m a second, 60 cm aside: seen up to 40 degrees, and going on from there
  const seen = Array.from({ length: 10 }, (_, i) => see(i * 33, 0, [600, 0, 715 + 2 * 33 * (9 - i)])), later = (ms: number, what: Cmd) => f.ask(begin, ...seen, what).at(-1)!.split(" ")[0];
  assert.equal(later(297, ["windows", [297]]), "1");
  const [x] = f.numbers("pixel", [...bent, 600, 0, 100]);
  assert.ok(x > 0 && x < W, `the formula puts it at ${x}`);
  assert.equal(later(647, ["windows", [647]]), "0");
});

test("gates that look the same are drawn each at its own marker", () => {
  assert.equal(draw(0, [see(0, 0, [-500, 0, 3000]), see(0, 0, [500, 0, 3000], MARK + 1)]).n, 2);
});

test("a marker read once is looked for longer than its gate is drawn, so that a slow second look still finds it", () => {
  const once = see(0, 0, [0, 0, 2000]), windows = (ms: number) => f.ask(course(), once, ["windows", [ms]]).at(-1)!.split(" ")[0];
  assert.equal(windows(150), "1");
  assert.equal(draw(150, [once]).n, 0, "how it moves is not known: its gate would stand still");
  assert.equal(windows(301), "0");
  assert.equal(draw(500, [once, see(150, 0, [0, 0, 2000])]).n, 1, "read twice, it is followed");
});
