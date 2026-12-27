// letter.c: characters of any size over the video.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const DIGITS = "0123456789";
const W = 200, H = 200, ALL = [0, 0, W, H], EDGED = 1, SLANTED = 2;
/** What is on the canvas with one character on it, 100 pixels high unless told. */
function look(what: string, { x = 100, bottom = 150, high = 100, alpha = 1, style = EDGED, within = ALL } = {}) {
  const [n, untold, x0, y0, x1, y1, most, white, black] = f.numbers("letter", [W, H, x, bottom, high, alpha, style, ...within], what);
  return { n, untold, x0, y0, x1, y1, most, white, black };
}
/** Its white pixels, row by row. */
const pixels = (what: string, high: number, style = EDGED) => f.ask(["letter", [W, H, 100, 150, high, 1, style, ...ALL, 1], what])[0];

test("a character has its height, stands on its line and is white with a black edge", () => {
  for (const what of DIGITS) for (const high of [30, 100]) {
    const got = look(what, { high }), edge = got.y1 - 149;
    assert.ok(edge >= 2 && edge <= high / 10 + 2, `${what}: ${edge} pixels of edge`);
    assert.ok(Math.abs(got.y1 - got.y0 + 1 - 2 * edge - high) <= high / 30 + 1, `${what}: ${got.y0} to ${got.y1}`);
    assert.ok(got.white > 0.1 * got.n && got.black > 0.1 * got.n, JSON.stringify(got));
    assert.deepEqual([got.untold, got.most], [0, 255], what);
  }
});

test("a character stays within its width, round its middle", () => {
  for (const what of DIGITS) {
    const got = look(what), [wide] = f.numbers("letter_width", [100, EDGED], "8");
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
  for (const high of [30, 100]) assert.deepEqual([...DIGITS].map((d) => holes(pixels(d, high))), [2, 0, 0, 0, 1, 0, 1, 0, 2, 1], `${high} pixels high`);
  const all = [...DIGITS].map((d) => pixels(d, 100));
  for (const [i, a] of all.entries()) for (const b of all.slice(i + 1)) assert.ok([...a].filter((c, k) => c !== b[k]).length > 300);
});

const LETTERS = "ABCDEFGHIKLMNOPRSTX";
test("each letter is itself: its holes, and no two characters alike", () => {
  assert.deepEqual([...LETTERS].map((d) => holes(pixels(d, 100))), [1, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0]);
  const all = [...LETTERS + "123456789"].map((d) => [d, pixels(d, 100)]);
  for (const [i, [d, a]] of all.entries()) for (const [e, b] of all.slice(i + 1)) assert.ok([...a].filter((c, k) => c !== b[k]).length > 300, d + e);
});

test("a character is the right way round", () => {
  /** How much of it is inked in the quarters of its box: upper left and right, lower left and right. */
  const quarters = (what: string) => {
    const px = pixels(what, 100), { x0, y0, x1, y1 } = look(what), n = [0, 0, 0, 0];
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) n[+(y > (y0 + y1) / 2) * 2 + +(x > (x0 + x1) / 2)] += +px[y * W + x];
    return n;
  };
  for (const [what, most, least] of [["L", 2, 1], ["P", 0, 3], ["7", 1, 3], ["T", 0, 2]] as const) { const n = quarters(what); assert.ok(n[most] > n[least] + 200, what + n); }
});

test("every digit is as wide as any other: a clock stands still", () => {
  for (const what of DIGITS) assert.deepEqual(f.numbers("letter_width", [40, EDGED], what), f.numbers("letter_width", [40, EDGED], "8"));
});

test("a colon's two dots are apart", () => {
  const rows = (px: string, from: number, to: number) => Array.from({ length: H }, (_, y) => y).filter((y) => px.slice(y * W + from, y * W + to).includes("1"));
  const colon = rows(pixels(":", 100), 80, 120);
  assert.ok(colon.some((y, i) => i && y - colon[i - 1] > 10), `${colon}`);
});

test("letters are as high as digits and within their width, dots and colons are narrow", () => {
  for (const what of LETTERS) {
    const got = look(what, { high: 40 }), digit = look("8", { high: 40 }), [wide] = f.numbers("letter_width", [40, EDGED], what);
    assert.ok(Math.abs(got.y0 - digit.y0) <= 1 && Math.abs(got.y1 - digit.y1) <= 1 && got.untold === 0, what);
    assert.ok(got.x0 >= 100 - wide / 2 - 1 && got.x1 <= 100 + wide / 2, `${what}: ${got.x0} to ${got.x1}, ${wide} wide`);
  }
  const width = (what: string) => f.numbers("letter_width", [40, EDGED], what)[0];
  for (const what of ".:") assert.ok(width(what) < width("8") / 2 + 2, what);
  assert.ok(look(".", { high: 40 }).y0 > 135 && look(":", { high: 40 }).y0 < 130);
  assert.equal(width("%"), 0);
});

test("a character there is no drawing of is left out", () => assert.equal(look("%").n, 0));

test("it is drawn whole, in its middle and at its own size", () => {
  for (const high of [52, 53, 100]) {
    const { x0, x1 } = look("0", { high }), [wide] = f.numbers("letter_width", [high, EDGED], "8"), left = 100 - Math.floor(wide / 2);
    assert.ok(Math.abs(x0 - left - (left + wide - 1 - x1)) <= 2, `${high} high: ${x0} to ${x1}`);
  }
  const [a, b] = f.ask(...[100, 101].map((high): [string, ...(string | number[])[]] => ["letter", [W, H, 100, 150, high, 1, EDGED, ...ALL], "8"]));
  assert.notEqual(a, b);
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
  const cmd = (what: string, high: number): [string, ...(string | number[])[]] => ["letter", [W, H, 100, 150, high, 1, EDGED, ...ALL], what];
  const [first] = f.ask(cmd("8", 100)), said = f.ask(cmd("8", 100), ...Array.from({ length: 200 }, (_, i) => cmd(DIGITS[i % 10], 20 + i % 90)), cmd("8", 100));
  assert.deepEqual([said[0], said.at(-1)], [first, first]);
  for (let i = 0; i < 200; i += 37) assert.equal(said[1 + i], f.ask(cmd(DIGITS[i % 10], 20 + i % 90))[0]);
});

test("every size there is room for is drawn whole, and one too large is left out", () => {
  const sizes = Array.from({ length: 140 }, (_, i) => i + 1), said = f.ask(...sizes.map((high): [string, ...(string | number[])[]] => ["letter", [W, H, 100, 150, high, 1, EDGED, ...ALL], "8"])).map((s) => s.split(" ").map(Number));
  const last = said.findLastIndex(([n]) => n > 0) + 1;
  assert.ok(last >= 106 && last < 140, `up to ${last}`);
  for (const high of sizes.filter((s) => s >= 20 && s <= last)) {
    const [, , x0, y0, x1, y1] = said[high - 1], [wide] = f.numbers("letter_width", [high, EDGED], "8");
    assert.ok(Math.abs((x0 + x1 + 1) / 2 - 100) <= 1 && x1 - x0 < wide && y1 - y0 >= high, `${high}: ${said[high - 1]}`);
  }
});

test("it lies over what was there before", () => {
  const over = (alpha: number, before: string) => f.ask(["letter", [W, H, 100, 150, 100, alpha, EDGED, ...ALL, 100, 53], "8", before])[0];      // 100, 53: in its upper stroke
  assert.equal(over(1, "ff00ff00"), "ff00ff00 ffffffff");
  assert.match(over(0.5, "ff00ff00"), /^ff00ff00 ff(7f|80)ff(7f|80)$/);
  assert.match(over(0.5, "8000ff00"), /^8000ff00 (bf|c0)a[9-b]ffa[9-b]$/, "a glow");
});

test("without an edge it is of one colour, and as wide as it is alone", () => {
  const got = look("8", { style: 0 }), edged = look("8");
  assert.deepEqual([got.black, got.untold], [0, 0]);
  assert.ok(edged.x1 - edged.x0 >= got.x1 - got.x0 + 8, "the edge is outside");
  assert.ok(f.numbers("letter_width", [100, 0], "8")[0] < f.numbers("letter_width", [100, EDGED], "8")[0]);
});

test("a slanted one leans to the right, round the same middle, as high and as wide to the next one", () => {
  const middle = (px: string, y: number) => { const row = px.slice(y * W, (y + 1) * W); return (row.indexOf("1") + row.lastIndexOf("1")) / 2; };
  for (const what of "8I") {
    const plain = pixels(what, 100, 0), slanted = pixels(what, 100, SLANTED), up = look(what, { style: 0 }), leaning = look(what, { style: SLANTED });
    assert.ok(Math.abs(middle(slanted, 100) - middle(plain, 100)) <= 1.5, what);
    assert.ok(middle(slanted, 60) - middle(plain, 60) > 6 && middle(plain, 140) - middle(slanted, 140) > 6, what);
    assert.deepEqual([leaning.y0, leaning.y1, leaning.untold], [up.y0, up.y1, 0]);
    assert.deepEqual(f.numbers("letter_width", [100, SLANTED], what), f.numbers("letter_width", [100, 0], what));
  }
});

test("the flags are two, chequered black and white, one the other's mirror image", () => {
  for (const high of [52, 84]) {
    const got = look("\x01", { high }), px = pixels("\x01", high), row = (y: number) => px.slice(y * W, (y + 1) * W);
    assert.ok(got.y1 - got.y0 >= 0.9 * high && got.y1 - got.y0 <= 1.2 * high && got.x1 - got.x0 > 1.2 * high, JSON.stringify(got));
    assert.ok(got.white > 0.15 * got.n && got.black > 0.3 * got.n && got.untold === 0, JSON.stringify(got));
    assert.ok(Math.max(...Array.from({ length: H }, (_, y) => row(y).split(/0+/).filter(Boolean).length)) >= 5, "white squares beside each other");
    let same = 0, white = 0;
    for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) if (row(y)[x] === "1") { white++; same += +(row(y)[199 - x] === "1" || row(y)[200 - x] === "1" || row(y)[198 - x] === "1"); }
    assert.ok(same > 0.9 * white, `${same} of ${white}`);
  }
});

test("one too wide to be kept is left out", () => assert.deepEqual([look("M", { high: 100 }).n, look("M", { high: 60 }).n > 0], [0, true]));
