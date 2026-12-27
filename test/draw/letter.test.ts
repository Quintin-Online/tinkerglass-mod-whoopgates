// letter.c: characters of any size over the video.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const DIGITS = "0123456789";
const W = 200, H = 200, ALL = [0, 0, W, H];
/** What is on the canvas with one character on it, 100 pixels high unless told. */
function look(what: string, { x = 100, bottom = 150, high = 100, alpha = 1, within = ALL } = {}) {
  const [n, untold, x0, y0, x1, y1, most, white, black] = f.numbers("letter", [W, H, x, bottom, high, alpha, ...within], what);
  return { n, untold, x0, y0, x1, y1, most, white, black };
}
/** Its white pixels, row by row. */
const pixels = (what: string, high: number) => f.ask(["letter", [W, H, 100, 150, high, 1, ...ALL, 1], what])[0];

test("a character has its height, stands on its line and is white with a black edge", () => {
  for (const what of DIGITS) for (const high of [30, 100]) {
    const got = look(what, { high }), edge = got.y1 - 149;
    assert.ok(edge >= 2 && edge <= high / 10 + 2, `${what}: ${edge} pixels of edge`);
    assert.ok(Math.abs(got.y1 - got.y0 + 1 - 2 * edge - high) <= 1, `${what}: ${got.y0} to ${got.y1}`);
    assert.ok(got.white > 0.1 * got.n && got.black > 0.1 * got.n, JSON.stringify(got));
    assert.deepEqual([got.untold, got.most], [0, 255], what);
  }
});

test("a character stays within its width, round its middle", () => {
  for (const what of DIGITS) {
    const got = look(what), [wide] = f.numbers("letter_width", [100], "8");
    assert.ok(got.x0 >= 100 - wide / 2 && got.x1 <= 100 + wide / 2, `${what}: ${got.x0} to ${got.x1}, ${wide} wide`);
  }
  assert.ok(Math.abs((look("8").x0 + look("8").x1) / 2 - 100) <= 1);
});

/** How many parts of a picture of 1 and 0 are 0 and shut in by 1. */
function holes(px: string): number {
  const left = [...px].map((c) => c === "0");
  let n = -1;                                   // what is outside is none
  for (let i = 0; i < left.length; i++) {
    if (!left[i]) continue;
    n++;
    left[i] = false;
    for (const todo = [i]; todo.length;) {
      const at = todo.pop()!;
      for (const to of [at - W, at + W, ...at % W ? [at - 1] : [], ...at % W < W - 1 ? [at + 1] : []]) if (left[to]) { left[to] = false; todo.push(to); }
    }
  }
  return n;
}

test("each digit is itself: its holes, and no two alike", () => {
  for (const high of [30, 100]) assert.deepEqual([...DIGITS].map((d) => holes(pixels(d, high))), [1, 0, 0, 0, 1, 0, 1, 0, 2, 1], `${high} pixels high`);
  const all = [...DIGITS].map((d) => pixels(d, 100));
  for (const [i, a] of all.entries()) for (const b of all.slice(i + 1)) assert.ok([...a].filter((c, k) => c !== b[k]).length > 300);
});

const LETTERS = "ABCDEGIKLMNOPRSTX";
test("each letter is itself: its holes, and no two characters alike", () => {
  assert.deepEqual([...LETTERS].map((d) => holes(pixels(d, 100))), [1, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0]);
  const all = [...LETTERS + "123456789"].map((d) => [d, pixels(d, 100)]);
  for (const [i, [d, a]] of all.entries()) for (const [e, b] of all.slice(i + 1)) assert.ok([...a].filter((c, k) => c !== b[k]).length > 300, d + e);
});

test("a character is the right way round: where its drawing is inked, in 5 x 6 points", () => {
  const inked = (what: string) => { const px = pixels(what, 100); return Array.from({ length: 6 }, (_, r) => Array.from({ length: 5 }, (_, c) => px[Math.round(59 + r * 16.4) * W + Math.round(100 + (c - 2) * 13.67)] === "1" ? "#" : ".").join("")); };
  assert.deepEqual(inked("L"), ["#....", "#....", "#....", "#....", "#....", "#####"]);
  for (const [what, row, want] of [["K", 5, "#..##"], ["N", 1, "##..#"], ["G", 3, "#.###"], ["7", 0, "#####"], ["7", 4, "..#.."], ["P", 4, "#...."], ["E", 1, "#...."]] as const) assert.equal(inked(what)[row], want, what);
});

test("every digit is as wide as any other: a clock stands still", () => {
  for (const what of DIGITS) assert.deepEqual(f.numbers("letter_width", [40], what), [37]);
});

test("a tilde begins low and ends high, and a colon's two dots are apart", () => {
  const rows = (px: string, from: number, to: number) => Array.from({ length: H }, (_, y) => y).filter((y) => px.slice(y * W + from, y * W + to).includes("1"));
  const left = rows(pixels("~", 100), 66, 74), right = rows(pixels("~", 100), 127, 135), colon = rows(pixels(":", 100), 80, 120);
  assert.ok(left.length > 0 && left[0] > right[0] && left.at(-1)! > right.at(-1)!, `${left} ${right}`);
  assert.ok(colon.some((y, i) => i && y - colon[i - 1] > 10), `${colon}`);
});

test("letters are as high as digits and within their width, dots and colons are narrow", () => {
  for (const what of LETTERS) {
    const got = look(what, { high: 40 }), digit = look("8", { high: 40 }), [wide] = f.numbers("letter_width", [40], what);
    assert.deepEqual([got.y0, got.y1, got.untold], [digit.y0, digit.y1, 0], what);
    assert.ok(got.x0 >= 100 - wide / 2 - 1 && got.x1 <= 100 + wide / 2, `${what}: ${got.x0} to ${got.x1}, ${wide} wide`);
  }
  const width = (what: string) => f.numbers("letter_width", [40], what)[0];
  for (const what of ".:I") assert.ok(width(what) < width("8") / 2 + 2, what);
  assert.ok(look(".", { high: 40 }).y0 > 135 && look(":", { high: 40 }).y0 < 130 && look("~", { high: 40 }).n > 100);
  assert.equal(width("%"), 0);
});

test("a character there is no drawing of is left out", () => assert.equal(look("%").n, 0));

test("it is drawn whole, in its middle, at its own size and in the shape it was approved in", () => {
  for (const high of [52, 53, 100]) {
    const { x0, x1 } = look("0", { high }), [wide] = f.numbers("letter_width", [high], "8"), left = 100 - Math.floor(wide / 2);
    assert.equal(x0 - left, left + wide - 1 - x1, `${high} high: ${x0} to ${x1}`);
  }
  const [a, b] = f.ask(...[100, 101].map((high): [string, ...(string | number[])[]] => ["letter", [W, H, 100, 150, high, 1, ...ALL], "8"]));
  assert.notEqual(a, b);
  const pixels100 = [6896, 4684, 6450, 6824, 5218, 7292, 7508, 4659, 7532, 7508];
  for (const [i, want] of pixels100.entries()) assert.ok(Math.abs(look(DIGITS[i]).n - want) <= want / 200, `${i}: ${look(DIGITS[i]).n}, ${want}`);
});

test("a height below 1 is none", () => { for (const high of [0, -3]) assert.equal(look("8", { high }).n, 0); });

test("a paler one lets the video through", () => {
  assert.ok(Math.abs(look("8", { alpha: 0.5 }).most - 128) <= 1);
  assert.equal(look("8", { alpha: 0 }).n, 0);
});

test("only the part inside is drawn, also at the canvas's edges", () => {
  const part = look("8", { within: [90, 60, 110, 100] });
  assert.deepEqual([part.x0, part.y0, part.x1, part.y1], [90, 60, 109, 99]);
  assert.equal(look("8", { x: 0, bottom: 20 }).untold, 0);
  assert.equal(look("8", { x: -300 }).n, 0);
});

test("the hundredth size and the first one again are drawn as well as any", () => {
  const cmd = (what: string, high: number): [string, ...(string | number[])[]] => ["letter", [W, H, 100, 150, high, 1, ...ALL], what];
  const [first] = f.ask(cmd("8", 100)), said = f.ask(cmd("8", 100), ...Array.from({ length: 200 }, (_, i) => cmd(DIGITS[i % 10], 20 + i % 90)), cmd("8", 100));
  assert.deepEqual([said[0], said.at(-1)], [first, first]);
  for (let i = 0; i < 200; i += 37) assert.equal(said[1 + i], f.ask(cmd(DIGITS[i % 10], 20 + i % 90))[0]);
});

test("every size there is room for is drawn whole, and one too large is left out", () => {
  const sizes = Array.from({ length: 140 }, (_, i) => i + 1), said = f.ask(...sizes.map((high): [string, ...(string | number[])[]] => ["letter", [W, H, 100, 150, high, 1, ...ALL], "8"])).map((s) => s.split(" ").map(Number));
  const last = said.findLastIndex(([n]) => n > 0) + 1;
  assert.ok(last >= 116 && last < 140, `up to ${last}`);
  for (const high of sizes.filter((s) => s >= 20 && s <= last)) {
    const [, , x0, y0, x1, y1] = said[high - 1], [wide] = f.numbers("letter_width", [high], "8");
    assert.ok(Math.abs((x0 + x1 + 1) / 2 - 100) <= 1 && x1 - x0 < wide && y1 - y0 >= high, `${high}: ${said[high - 1]}`);
  }
});

test("it lies over what was there before", () => {
  const over = (alpha: number, before: string) => f.ask(["letter", [W, H, 100, 150, 100, alpha, ...ALL, 100, 53], "8", before])[0];      // 100, 53: in its upper stroke
  assert.equal(over(1, "ff00ff00"), "ff00ff00 ffffffff");
  assert.match(over(0.5, "ff00ff00"), /^ff00ff00 ff(7f|80)ff(7f|80)$/);
  assert.match(over(0.5, "8000ff00"), /^8000ff00 (bf|c0)a[9-b]ffa[9-b]$/, "a glow");
});
