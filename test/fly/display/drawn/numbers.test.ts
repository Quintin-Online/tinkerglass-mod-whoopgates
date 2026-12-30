// numbers.c: the gates' numbers in the track, each above its gate.
import assert from "node:assert/strict";
import { hostC } from "../../../../../../host/testing.ts";
import contract from "../../../../contract.json" with { type: "json" };
import { Flight, LENS, rad } from "../../../support/flight.ts";

const { before, test } = hostC;
const W = 1440, H = 1080, G = contract.gate, HOLD = contract.fly.hold_ms;
let f: Flight, red: number, blue: number;
before(() => { f = new Flight(); red = f.marker("square small red above"); blue = f.marker("circle large blue left"); });
type Seen = [number: number, x: number, y: number, z: number];
interface Look { next?: number; finish?: boolean; numbers?: number; ms?: number; at?: [number, number]; canvas?: [number, number]; hint?: boolean }
/** The numbers of a track over a picture with these markers. */
function look(track: number[], seen: Seen[], { next = 0, finish = false, numbers = track.length, ms = 0, at = [0, 0], canvas = [W, H] }: Look = {}) {
  const [n, untold, x0, y0, x1, y1, most] = f.ask(["flight", [...LENS, W, H]], ...seen.map(([number, ...place]) => ["marker", [0, 0, 0, 0, ...place, number]] as [string, number[]]),
    ["numbers", [ms, ...at, ...canvas, next, +finish, numbers], track.join(" ")]).at(-1)!.split(" ").map(Number);
  return { n, untold, x0, y0, x1, y1, most };
}
/** The top of a gate's tube in the middle, and the middle, in the picture. */
function gate(shape: number[], [x, y, z]: number[]) {
  const [mx, my, half] = f.numbers("opening", shape);
  return f.numbers("pixel", [...LENS, x + mx, y + my - half - 2 * G.tube_mm, z]);
}
const RED = [0, 0, 0, 2], BLUE = [1, 2, 0, 0], HERE = [0, 500, 3000] as const;

test("a number is as large as its gate is far away, straight ahead or aside", () => {
  const [mx, my, half] = f.numbers("opening", RED), top = my - half - 2 * G.tube_mm;
  const high = (x: number, y: number, z: number) => { const got = look([red], [[red, x - mx, y - top, z]]); return got.y1 - got.y0; };
  const ahead = high(0, 0, 1500);
  assert.ok(ahead > high(0, 0, 1700), "further away it is smaller");
  assert.deepEqual([high(900, 0, 1200), high(-900, 0, 1200), high(0, 600, Math.sqrt(1500 ** 2 - 600 ** 2))], [ahead, ahead, ahead]);
});

test("a gate's number stands just above it", () => {
  for (const [number, shape] of [[red, RED], [blue, BLUE]] as const) {
    const got = look([number], [[number, 700, 500, 3000]]), [x, top] = gate(shape, [700, 500, 3000]);
    assert.ok(Math.abs((got.x0 + got.x1) / 2 - x) < 15, `${got.x0} to ${got.x1}, the gate at ${x}`);
    assert.ok(got.y1 < top && got.y1 > top - 20, `down to ${got.y1}, the gate from ${top}`);
    assert.equal(got.untold, 0);
  }
});

test("when the camera turns, a gate's number stays above it", () => {
  const [mx, my, half] = f.numbers("opening", RED), a = rad(15), [x, y, z] = [mx - 300, my + 500 - half - 2 * G.tube_mm, 3000];
  const at = f.numbers("pixel", [...LENS, x * Math.cos(a) + z * Math.sin(a), y, z * Math.cos(a) - x * Math.sin(a)]);
  const got = f.ask(["flight", [...LENS, W, H]], ["marker", [0, 0, 0, 0, -300, 500, 3000, red]], ["marker", [17, 0, 0, 0, -300, 500, 3000, red]], ["turn", [17, 0]], ...[34, 51, 68].map((ms) => ["turn", [ms, 1, 0, a / 4, 0]] as [string, number[]]), ["numbers", [85, 0, 0, W, H, 0, 0, 1], String(red)]).at(-1)!.split(" ").map(Number);
  assert.ok(Math.abs((got[2] + got[4]) / 2 - at[0]) < 15, `${got.slice(2, 6)}, the gate at ${at}`);
  assert.ok(got[5] < at[1] && got[5] > at[1] - 25, `${got.slice(2, 6)}, the gate at ${at}`);
});

test("the next gate's is bright, the others' are not", () => {
  assert.equal(look([red, blue], [[red, ...HERE]], { next: 0 }).most, 255);
  const other = look([red, blue], [[red, ...HERE]], { next: 1 }).most;
  assert.ok(other > 100 && other < 160, `${other}`);
});

test("only gates of the track that are in view have one", () => {
  assert.equal(look([blue], [[red, ...HERE]]).n, 0);
  assert.equal(look([], [[red, ...HERE]]).n, 0);
  assert.equal(look([red], []).n, 0);
  assert.equal(look([red], [[red, ...HERE]], { ms: HOLD + 1 }).n, 0);
  const one = look([red], [[red, ...HERE]]).n;
  assert.ok(look([red, blue], [[red, ...HERE], [blue, 900, 500, 3000]]).n > 1.5 * one);
});

test("it grows with the gate, from a size that can be read to one that is not in the way", () => {
  const high = (z: number) => { const got = look([red], [[red, 0, 600, z]]); return got.y1 - got.y0; };
  assert.ok(high(9000) >= 50 && high(9000) <= 62, `${high(9000)}`);
  assert.ok(high(2200) > high(9000) + 5 && high(1500) > high(2200) + 5, `${high(2200)} ${high(1500)}`);
  assert.ok(high(800) <= 122 && high(800) >= 105, `${high(800)}`);
});

test("it fades out right before the drone flies through", () => {
  const most = (z: number) => look([red], [[red, 0, 700, z]]).most;
  assert.equal(most(800), 255);
  assert.ok(most(550) > 60 && most(550) < 200, `${most(550)}`);
  assert.ok(most(370) > 0, "some of it is left");
  assert.equal(look([red], [[red, 0, 700, 340]]).n, 0);
});

/** So many markers that are not the red one's. */
const others = (n: number) => Array.from({ length: n }, (_, i) => 100 + i);
const FAR: Seen[] = [];
before(() => { FAR.push([red, 0, 500, 9000]); });
const HIGH = 52;                                // of every number that far away
/** The pixels of one character of that height. */
const letter = (what: string) => f.numbers("letter", [200, 200, 100, 150, HIGH, 1, 1, 0, 0, 200, 200], what)[0];

test("a gate's number is its place in the track, from 1 on", () => {
  for (const place of [1, 2, 9, 10, 12]) assert.equal(look([...others(place - 1), red], FAR, { next: place - 1 }).n, [...String(place)].reduce((n, d) => n + letter(d), 0), `${place}`);
});

test("the digits of a number stand in their order", () => {
  const one = look([red], FAR), ten = look([...others(9), red], FAR, { next: 9 }), [wide] = f.numbers("letter_width", [HIGH, 1], "0");
  assert.ok(Math.abs(one.x0 - wide / 2 - ten.x0) <= 1, `the 1 at ${one.x0}, before the 0 at ${ten.x0}`);
});

const FLAGS = "\x01";
test("the finish has the flags in the place of its number, the other gates keep theirs", () => {
  const flags = look([red], FAR, { finish: true }), number = look([red], FAR);
  assert.equal(flags.n, letter(FLAGS));
  assert.ok(Math.abs(flags.x0 + flags.x1 - number.x0 - number.x1) <= 10 && Math.abs(flags.y1 - number.y1) <= 2, JSON.stringify([flags, number]));
  assert.equal(look([blue, red], FAR, { finish: true }).n, look([blue, red], FAR).n, "red is the second gate");
});

test("the flags are as high as the number would be, far away and near", () => {
  for (const z of [9000, 3000, 2200, 1800, 1500, 1200, 900]) {
    const high = (finish: boolean) => { const got = look([red], [[red, 0, 600, z]], { finish }); return got.y1 - got.y0; };
    assert.ok(high(true) > 50 && Math.abs(high(true) - high(false)) <= 2, `${z}: flags ${high(true)}, number ${high(false)}`);
  }
});

test("without the numbers the flags are there alone", () => {
  assert.equal(look([red], FAR, { finish: true, numbers: 0 }).n, letter(FLAGS));
  assert.equal(look([blue, red], FAR, { finish: true, numbers: 0 }).n, 0);
  assert.equal(look([red], FAR, { numbers: 0 }).n, 0);
});

test("only so many gates as are told have their number, from the first on", () => {
  assert.equal(look([red, blue], FAR, { numbers: 1 }).n, letter("1"));
  assert.equal(look([blue, red], FAR, { numbers: 1 }).n, 0, "red is the second gate");
});

test("the flags are bright, also when it is not known whether the gate before was flown", () => assert.equal(look([red, blue], [[red, ...HERE]], { finish: true, next: 1 }).most, 255));

test("right before the finish the flags are whole and stay above the gate", () => {
  const got = look([red], [[red, 0, 700, 900]], { finish: true });
  assert.ok(got.n > 0 && got.x1 - got.x0 > 1.2 * (got.y1 - got.y0), JSON.stringify(got));
});

test("it goes with the picture's place on the panel", () => {
  const here = look([red], FAR), lower = look([red], FAR, { at: [0, 60], canvas: [W, H + 120] });
  assert.deepEqual([lower.y0 - here.y0, lower.y1 - here.y1, lower.n], [60, 60, here.n]);
});

test("a number in the track that is no gate's is left out", () => assert.equal(look([G.max + 1, 1000000, red], FAR).n, look([1, 2, red], FAR).n));

test("the tenth gate has two digits, side by side round its middle", () => {
  const track = [...Array.from({ length: 9 }, (_, i) => 100 + i), red], one = look([red], [[red, ...HERE]]), ten = look(track, [[red, ...HERE]]);
  assert.ok(one.n > 0 && ten.x1 - ten.x0 > 1.6 * (one.x1 - one.x0));
  assert.ok(Math.abs(ten.x0 + ten.x1 - one.x0 - one.x1) < 20);
});

test("it stays inside the picture, also where the panel goes on", () => {
  const [dx, dy] = [240, 0], got = look([red], [[red, -2320, 500, 3000]], { at: [dx, dy], canvas: [1920, 1080] });
  assert.ok(got.n > 0 && got.x0 >= dx, JSON.stringify(got));
});
