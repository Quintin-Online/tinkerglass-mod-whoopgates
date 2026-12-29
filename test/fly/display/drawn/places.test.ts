// places.c and looks.c: where each thing told of a race stands on the panel, and how it looks.
import assert from "node:assert/strict";
import { hostC } from "../../../../../../host/testing.ts";
import { Flight } from "../../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const W = 1920, H = 1080, BAR = 240;            // beside a 4:3 picture
const LEFT = "LAP,4,0,TIME,14.20,0,NEXT,1,0", RIGHT = "LAST,15.70,0,BEST,15.70,1,BEST 3,69.19,0";
const side = ([n, red, green, white, x0, y0, x1, y1, look, amber]: number[]) => ({ n, red, green, white, amber, box: [x0, y0, x1, y1], look });
const read = (said: string) => { const v = said.split(" ").map(Number); return { left: side(v.slice(0, 10)), right: side(v.slice(10)) }; };
function look(left: string, right: string, w = W) { return read(f.ask(["places", [w, H], left, right])[0]); }
/** What is told one after another, on a canvas that is empty each time; "mark": a red pixel in each box as it is kept. */
function after(...told: ([string, string] | "mark")[]) {
  return f.ask(...told.map((t) => t === "mark" ? ["places_mark"] as [string] : ["places", [W, H], ...t] as [string, number[], string, string])).filter((s) => s).map(read);
}

test("the lap and the times are in a box each, in the black bars beside a 4:3 picture", () => {
  const { left, right } = look(LEFT, RIGHT);
  assert.deepEqual([left.box, right.box], [[10, 30, 229, 205], [W - 230, 30, W - 11, 205]]);
  assert.ok(left.white > 300 && right.white > 300);
  assert.ok(left.box[2] < BAR && right.box[0] >= W - BAR);
});

test("also the longest times and words stay in it", () => {
  for (const [left, right] of [["LAP,128,0,TIME,1:02.35,0,MISSED,12,2", "LAST,1:02.84,0,BEST,1:02.84,1,BEST 3,3:12.80,0"], ["LAP,1000,0,TIME,99:59.99,0,NEXT,81,0", "LAST,99:59.99,0,BEST,99:59.99,1,BEST 3,99:59.99,0"]]) {
    const got = look(left, right), usual = look(LEFT, RIGHT);
    assert.deepEqual([got.left.box, got.right.box], [usual.left.box, usual.right.box], left);
  }
});

test("a time that is too long for its place is written smaller, not cut off", () => {
  const white = (time: string) => look(`LAP,,0,TIME,${time},0`, "").left.white, long = white("99:59.99"), fits = white("59.99");
  assert.ok(long > 0.4 * fits && long < fits, `${long} ${fits}`);
});

test("a track of very many gates is told whole", () => assert.notEqual(look("LEARNING,1000,0", "").left.look, look("LEARNING,1001,0", "").left.look));

test("the lap's time is the largest", () => {
  const white = (what: string) => look(what, "").left.white;
  assert.ok(white("LAP,,0,TIME,8,0") > 3 * look("", "LAST,8,0").right.white);
});

test("a box is as high as what is in it, and without anything there is none", () => {
  const high = (left: string, right: string) => { const got = look(left, right); return [got.left, got.right].map(({ n, box }) => n && box[3] - box[1] + 1); };
  assert.deepEqual(high("LEARNING,2,0", ""), [44, 0]);
  assert.deepEqual(high("FINISH,,0,TIME,36.50,0", ""), [126, 0]);
  assert.deepEqual(high(LEFT, ""), [176, 0]);
  assert.deepEqual(high(LEFT, "LAST,15.70,0,BEST,15.70,1"), [176, 126]);
  assert.deepEqual(high("", ""), [0, 0]);
});

test("the best time is green, a missed gate red with its label", () => {
  const plain = look(LEFT, "LAST,15.70,0"), told = look("LAP,4,0,TIME,14.20,0,MISSED,1,2", RIGHT);
  assert.deepEqual([plain.left.red, plain.left.green, plain.right.red, plain.right.green], [0, 0, 0, 0]);
  assert.ok(told.right.green > 100 && told.right.red === 0 && told.left.red > look("LAP,4,0,TIME,14.20,0,MISSED,,2", "").left.red + 50 && told.left.green === 0, JSON.stringify(told));
});

test("a box is drawn anew when something in it changes, but for the running time", () => {
  const time = (t: string) => LEFT.replace("14.20", t), [before, ran, lap, times] = [time("14.20"), time("14.36"), LEFT.replace("LAP,4", "LAP,5"), RIGHT.replace("LAST,15.70", "LAST,14.40")];
  const red = (...then: [string, string]) => { const got = after([before, RIGHT], "mark", then).at(-1)!; return [got.left.red, got.right.red]; };
  assert.deepEqual(red(ran, RIGHT), [1, 1]);
  assert.deepEqual(red(lap, RIGHT), [0, 1]);
  assert.deepEqual(red(before, times), [1, 0]);
});

test("what was told before leaves no trace", () => {
  const told: [string, string][] = [["LEARNING,2,0", ""], [LEFT, ""], [LEFT.replace("14.20", "15.70"), RIGHT], ["LAP,5,0,TIME,0.10,0,MISSED,2,2", RIGHT.replace("15.70,0", "15.70,1")], ["LAP,5,0,TIME,0.10,0,MISSED,2,2", RIGHT], ["LAP,5,0,TIME,0.10,0,MISSED,2,2", RIGHT.replace("69.19", "68.20")], ["LAP,5,0,TIME,2.10,0,NEXT,2,0", RIGHT], ["FINISH,,0,TIME,1:44.40,0", RIGHT], ["LEARNING,0,0", ""], ["", ""]];
  assert.deepEqual(after(...told), told.map(([left, right]) => look(left, right)));
});

/** Races flown before, each its number, whole time and best lap. */
const races = (...of: [number, string, string][]) => of.map(([n, total, best]) => `RACE,${n},TOTAL,${total},${best && "BEST LAP"},${best}`).join();
const ONE: [number, string, string] = [1, "1:44.40", "6.35"], TWO: [number, string, string] = [2, "1:31.72", "7.04"], THREE: [number, string, string] = [3, "1:27.18", "6.21"];
const raced = (of: string, { bar = BAR, times = RIGHT } = {}) => read(f.ask(["places", [W, H, bar], LEFT, times, "0", of])[0]);

test("each race flown before has a box of its own, below the lap's, in the black bar", () => {
  const ends = [[ONE], [ONE, TWO], [ONE, TWO, THREE]].map((of) => raced(races(...of)).left.box);
  assert.deepEqual(ends, [[10, 30, 229, 351], [10, 30, 229, 497], [10, 30, 229, 643]]);
  assert.deepEqual(raced(races(ONE, TWO, THREE)).right, look(LEFT, RIGHT).right);
  const n = (of: string) => raced(of).left.n - look(LEFT, RIGHT).left.n;
  assert.equal(n(races(ONE, TWO, THREE)), 3 * n(races(ONE)), "three alike, apart from each other");
});

test("a race's number, whole time and best lap are each told", () => {
  const is = raced(races(ONE)).left;
  for (const other of [[2, "1:44.40", "6.35"], [1, "1:44.41", "6.35"], [1, "1:44.40", "6.36"], [1, "1:44.40", ""]] as [number, string, string][]) assert.notEqual(raced(races(other)).left.look, is.look, `${other}`);
  assert.ok(is.white > look(LEFT, RIGHT).left.white + 300);
  assert.deepEqual(raced(races([1000, "99:59.99", "99:59.99"])).left.box, is.box, "also the longest");
});

test("a bar just as wide as a box and its distance from the side is enough for all the races", () => assert.deepEqual(raced(races(ONE, TWO, THREE), { bar: 230 }), raced(races(ONE, TWO, THREE))));

test("without a bar beside the picture only the last race is told", () => {
  for (const bar of [0, 229]) assert.deepEqual(raced(races(ONE, TWO, THREE), { bar }), raced(races(THREE)), `${bar}`);
  assert.deepEqual(raced(races(ONE, TWO, THREE), { bar: 230 }), raced(races(ONE, TWO, THREE)));
});

test("the races are drawn anew when they change or there is less room, and leave no trace", () => {
  const told: [string, number][] = [["", BAR], [races(ONE), BAR], [races(ONE, TWO, THREE), BAR], [races(ONE, TWO, THREE), 0], [races(TWO, THREE, [4, "1:20.00", "6.20"]), BAR], ["", BAR]];
  assert.deepEqual(f.ask(...told.map(([of, bar]) => ["places", [W, H, bar], LEFT, RIGHT, "0", of] as [string, number[], string, string, string, string])).map(read), told.map(([of, bar]) => raced(of, { bar })));
});

/** What is written in a row of a box, from its left side to its right one: V a value, l a label. */
const row = (box: number, y: number, left = LEFT, right = RIGHT, of = "") => f.ask(["places", [W, H, BAR, box, box + 220, y - 14, y - 1], left, right, "0", of])[0];
const LAST_ROW = 30 + 48, NEXT_ROW = 30 + 156;

test("a label begins at the left, its value ends at the right, whatever they are, and there is room between them", () => {
  for (const [label, value] of [["LAST", "6.35"], ["LAST", "15.70"], ["BEST 3", "1:02.84"], ["BEST 3", "99:59.99"]]) {
    const is = row(W - 230, LAST_ROW, LEFT, `${label},${value},0`), ends = is.lastIndexOf("V"), gap = is.indexOf("V") - is.lastIndexOf("l", is.indexOf("V"));
    assert.ok(is.search(/[lV]/) >= 9 && is.search(/[lV]/) <= 15, `${label} ${is}`);
    assert.ok(ends >= 203 && ends <= 214, `${value} ${is}`);
    assert.ok(gap >= 8, `${label} ${value} ${is}`);
  }
});

test("the next gate stands right behind its label, within the box", () => {
  for (const [label, gate] of [["NEXT", "1"], ["MISSED", "2"], ["NEXT", "1000"]]) {
    const is = row(10, NEXT_ROW, `LAP,4,0,TIME,14.20,0,${label},${gate},0`), from = is.search(/l{2}/), value = is.search(/V{3}/), gap = is.slice(0, value).match(/\.+$/)?.[0].length ?? 0;
    assert.ok(from >= 14 && from <= 22, is);
    assert.ok(gap >= 6 && gap <= 24, `${gap} ${is}`);
    assert.ok(is.lastIndexOf("V") > value + 40 && is.lastIndexOf("V") <= 214, is);
  }
});

test("each box has a bright line on top, but for its round corners", () => {
  for (const [box, top] of [[10, 30], [W - 230, 30], [10, 216], [10, 362], [10, 508]]) {
    const line = f.ask(["places", [W, H, BAR, box, box + 220, top, top + 3], LEFT, RIGHT, "0", races(ONE, TWO, THREE)])[0];
    assert.equal(line, ".".repeat(10) + "V".repeat(200) + ".".repeat(10), `${box} ${top}`);
  }
});

test("over a gate's glow, which tints only the letters' soft edges, they are written as clearly", () => {
  const over = read(f.ask(["places", [W, H], LEFT, RIGHT, "ff0040ff"])[0]), alone = look(LEFT, RIGHT);
  for (const side of ["left", "right"] as const) assert.ok(alone[side].white > 300 && Math.abs(over[side].white - alone[side].white) <= 0.05 * alone[side].white, `${side}: ${alone[side].white}, over a glow ${over[side].white}`);
});

test("on a panel smaller than the boxes only what fits is drawn", () => {
  for (const [w, h] of [[200, 100], [100, 300], [240, 230]]) {
    const { left, right } = read(f.ask(["places", [w, h, 0], LEFT, RIGHT, "0", races(ONE, TWO, THREE)])[0]);
    for (const { box } of [left, right]) assert.ok(box[0] >= 0 && box[2] < w && box[3] < h, `${w} ${h}: ${box}`);
  }
});

test("where there is no room beside each other the times are on top of the lap", () => {
  const times = "LAST,15.70,1", { left, right } = look(LEFT, times, 240);
  assert.ok(left.green + right.green > 0.9 * look(LEFT, times).right.green);
});

test("on a narrower panel the boxes keep to the edges", () => {
  const { left, right } = look(LEFT, RIGHT, 1600);
  assert.deepEqual([left.box, right.box], [[10, 30, 229, 205], [1370, 30, 1589, 205]]);
});

/** Below the times, or nothing. */
const told = (what: string, times = RIGHT, bar = BAR) => read(f.ask(["places", [W, H, bar], LEFT, times, "0", "", what])[0]).right;

test("news have a box of their own below the times, in green, and leave no trace", () => {
  const plain = look(LEFT, RIGHT).right, is = told("NEW BEST LAP");
  assert.deepEqual(is.box, [W - 230, 30, W - 11, 271]);
  assert.ok(is.green > plain.green + 300, `${is.green} ${plain.green}`);
  assert.notEqual(told("NEW RECORD").look, is.look);
  assert.deepEqual(told("NEW BEST LAP", RIGHT, 0), is, "over a 16:9 picture too");
  const after = f.ask(...["", "NEW BEST LAP", ""].map((what) => ["places", [W, H, BAR], LEFT, RIGHT, "0", "", what] as [string, number[], string, string, string, string, string])).map((s) => read(s).right);
  assert.deepEqual(after, [plain, is, plain]);
});

test("news stand in the middle of their box, within it", () => {
  for (const what of ["NEW BEST LAP", "NEW RECORD"]) {
    const line = f.ask(["places", [W, H, BAR, W - 230, W - 10, 222, 268], LEFT, RIGHT, "0", "", what])[0], from = line.search(/V/), to = line.lastIndexOf("V");
    assert.ok(from >= 9 && to <= 211 && Math.abs(from - (219 - to)) <= 4, `${what} ${line}`);
    const lit = ([y0, y1]: number[]) => f.ask(["places", [W, H, BAR, W - 230, W - 10, y0, y1], LEFT, RIGHT, "0", "", what])[0].includes("V");
    assert.deepEqual([[220, 230], [240, 248], [258, 272]].map(lit), [false, true, false], `${what}: from its top to its foot`);
  }
});

test("the gate after the next one has a box of its own below the lap's, and leaves no trace", () => {
  const left = (what: string, bar = BAR) => read(f.ask(["places", [W, H, bar], LEFT, RIGHT, "0", "", what])[0]).left, plain = left("");
  assert.deepEqual(left("THEN,3").box, [10, 30, 229, 271]);
  assert.notEqual(left("THEN,3").look, left("THEN,2").look);
  assert.deepEqual(left("THEN,3", 0), left("THEN,3"), "over a 16:9 picture too");
  const after = f.ask(...["", "THEN,3", "THEN,2", ""].map((what) => ["places", [W, H, BAR], LEFT, RIGHT, "0", "", what] as [string, number[], string, string, string, string, string])).map((s) => read(s).left);
  assert.deepEqual(after, [plain, left("THEN,3"), left("THEN,2"), plain]);
  const line = f.ask(["places", [W, H, BAR, 10, 230, 224, 268], LEFT, RIGHT, "0", "", "THEN,1000"])[0];
  assert.ok(line.search(/[lV]/) >= 14 && line.lastIndexOf("V") <= 211, line);
});

test("a game before has a lower box than a race, and all of them stand below the gate after the next one", () => {
  const of = (n: number) => Array.from({ length: n }, (_, i) => `GAME,${i + 1},GATES,${10 + i},,`).join(), left = (n: number, then = "", bar = BAR) => read(f.ask(["places", [W, H, bar], LEFT, RIGHT, "0", of(n), then])[0]).left;
  assert.deepEqual([1, 2, 3].map((n) => left(n).box[3]), [311, 417, 523]);
  assert.deepEqual([1, 2, 3].map((n) => left(n, "THEN,2").box[3]), [377, 483, 589]);
  assert.equal(left(3, "THEN,2", 0).box[3], 377, "over a 16:9 picture only the last one");
  assert.notEqual(left(3).look, left(2).look);
});

test("the running time is amber when it runs out, and red at the end, each time in its place", () => {
  const time = (tone: number) => look(`TIME ATTACK,,0,TIME,9.99,${tone}`, "").left, [plain, bad, low] = [0, 2, 3].map(time);
  assert.ok(plain.white > 300 && low.amber > 300 && bad.red > 300, JSON.stringify({ plain, bad, low }));
  assert.deepEqual([plain.amber, plain.red, low.white, low.red, bad.white, bad.amber], [0, 0, 0, 0, 0, 0]);
  assert.deepEqual([bad.n, low.n, bad.box, low.box], [plain.n, plain.n, plain.box, plain.box]);
});
