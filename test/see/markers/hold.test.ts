// hold.c: a marker too blurred to be read is held by what it looked like.
import assert from "node:assert/strict";
import { existsSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import contract from "../../../contract.json" with { type: "json" };
import { CAMERAS } from "../../camera/cameras.ts";
import { Flight, type Lens, near, rad } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-hold-");
const W = 1440, H = 1080, MARK = 4, MM = 1500, BEGAN = 1e6, EVERY = 33, FOV = Number(CAMERAS[0].args[1]), FOCAL = Math.hypot(W, H) / rad(FOV), LENS: Lens = [FOCAL, FOCAL, W / 2, H / 2, 0, 0];
const SIDE = FOCAL * contract.gate.marker_mm / MM;      // in the picture
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

/** The marker so many degrees aside; blurred: as in a fast turn, its number cannot be read. */
function picture(aside: number, blurred: boolean, mm = MM): string {
  const file = join(TMP, `${aside}-${mm}-${blurred}.raw`), WIDE = 34;
  if (existsSync(file)) return file;
  f.ask(["marker_picture", [MARK, FOV, 0, aside, 0, mm], file]);
  if (!blurred) return file;
  const px = readFileSync(file), out = Buffer.from(px);
  for (let y = 0; y < H; y++) for (let x = WIDE / 2, sum = px.subarray(y * W, y * W + WIDE).reduce((a, b) => a + b, 0); x < W - WIDE / 2; x++) {
    out[y * W + x] = sum / WIDE;
    sum += px[y * W + x + WIDE / 2] - px[y * W + x - WIDE / 2];
  }
  writeFileSync(file, out);
  return file;
}
type Look = ["part", number[], string];
const START: [string, number[]][] = [["flight", [...LENS, W, H]], ["marker", [BEGAN, 0, 0, 0, 0, 0, MM, MARK]]];
const look = (i: number, file: string): Look => ["part", [BEGAN + i * EVERY], file];
/** What each look says after the marker was read twice, straight ahead and at rest. */
const looks = (...files: string[]) => f.ask(...START, ...[picture(0, false), picture(0, false), ...files].map((file, i) => look(i + 1, file))).slice(4);

test("a turn begins and the marker is too blurred to be read: its gate goes along with it", () => {
  const turned = [1, 2.5, 4, 5.5, 7, 8.5];
  const [got, read] = [true, false].map((blurred) => looks(...turned.map((deg) => picture(deg, blurred))).map((s) => s.split(" ").map(Number)));
  assert.deepEqual(got.map(([was]) => was), turned.map(() => 0), "none was read");
  assert.deepEqual(read.map(([was]) => was), turned.map(() => 1), "all are when they are not blurred");
  got.forEach(([, x, y], i) => near([x, y], read[i].slice(1), SIDE / 10, `${turned[i]} degrees, as if it was read`));
  near(got.at(-1)!.slice(1), [W / 2 + FOCAL * rad(8.5), H / 2], 10, "where it is");
});

type Turn = ["turn", number[]];
/** The camera turned so many degrees until a look. */
const turned = (i: number, deg: number): Turn => ["turn", [BEGAN + i * EVERY, 1, 0, rad(deg), 0]];
const places = (cmds: (Look | Turn | [string, number[]])[]) => f.ask(...START, ["turn", [BEGAN, 0]], look(1, picture(0, false)), look(2, picture(0, false)), turned(2, 0), ...cmds as [Look]).slice(6).filter((s) => s).map((s) => s.split(" ").map(Number));
const EMPTY = () => { const file = join(TMP, "empty.raw"); writeFileSync(file, Buffer.alloc(W * H, 120)); return file; };

test("held while the camera turns fast, a marker tells where it is, but not how fast it moves", () => {
  // the turn is measured a little short, as it can be: what is left is no speed of the marker's own
  const goes = [3, 6, 9, 12], last = goes.length + 2, got = places([...goes.flatMap((deg, i) => [turned(3 + i, 2.8), look(3 + i, picture(deg, true))]), ...[1, 2, 3, 4, 5, 6].flatMap((n) => [turned(last + n, 0), look(last + n, EMPTY())])]);
  near([got[3][1]], [W / 2 + FOCAL * rad(12)], SIDE / 10, "held where it is");
  near([got.at(-1)![1]], [got[3][1]], SIDE / 25, "and still there 0.2 s after the turn");
});

test("held while the camera hardly turns, it goes on as it was seen to move", () => {
  const goes = [0.6, 1.2, 1.8, 2.4], last = goes.length + 2, got = places([...goes.flatMap((deg, i) => [turned(3 + i, 0), look(3 + i, picture(deg, true))]), ...[1, 2, 3].flatMap((n) => [turned(last + n, 0), look(last + n, EMPTY())])]);
  assert.ok(got.at(-1)![1] > got[3][1] + FOCAL * rad(0.6), `${got.map((g) => g[1])}`);
});

test("read again where the turn took it, a marker that was held is the same one and goes on, not another met anew", () => {
  const cmds = [turned(3, 0), look(3, picture(0, true)), turned(4, 6), look(4, EMPTY()), turned(5, 6), look(5, picture(12, false))] as (Look | Turn)[];
  assert.equal(places(cmds).at(-1)![0], 1, "read");
  const drawn = (ms: number) => f.ask(...START, ["turn", [BEGAN, 0]], look(1, picture(0, false)), look(2, picture(0, false)), turned(2, 0), ...cmds as [Look], ["draw", [BEGAN + 5 * EVERY + ms, 0, 0, W, H]]).at(-1)!.split(" ")[0];
  assert.deepEqual([drawn(0), drawn(300)], ["1", "1"], "one met anew would be gone after 0.1 s");
});

test("coming nearer while it cannot be read, the marker is held at its size", () => {
  const near_ = [1450, 1400, 1350, 1300, 1250], got = looks(...near_.map((mm) => picture(2, true, mm)), picture(2, false, 1200)).map((s) => s.split(" ").map(Number));
  assert.deepEqual(got.map(([read]) => read), [0, 0, 0, 0, 0, 1]);
  near(got[4].slice(1), [W / 2 + FOCAL * rad(2), H / 2], 6);
});

/** What is in a picture so many rows further down. */
function lower(file: string, rows: number): string {
  const px = readFileSync(file), out = Buffer.alloc(W * H, 120), to = `${file}-${rows}`;
  px.copy(out, Math.max(rows, 0) * W, Math.max(-rows, 0) * W, (H - Math.max(rows, 0)) * W);
  writeFileSync(to, out);
  return to;
}

test("up and down a marker that cannot be read is held as it is to the sides", () => {
  for (const way of [-1, 1]) {
    const rows = [0.3, 0.6, 0.9, 1.2].map((sides) => Math.round(way * sides * SIDE)), got = looks(...rows.map((n) => lower(picture(0, true), n)));
    // a little behind while it speeds up, as to the sides
    got.forEach((s, i) => near(s.split(" ").map(Number), [0, W / 2, H / 2 + rows[i]], SIDE / (i < 3 ? 6 : 10), `${rows[i]} rows down`));
  }
});

test("lost for a moment and further away than expected, the marker is found again though it cannot be read", () => {
  const empty = join(TMP, "gone.raw"), aside = 1.6 * SIDE;
  writeFileSync(empty, Buffer.alloc(W * H, 120));
  const got = looks(...Array.from({ length: 11 }, () => empty), ...[0, 0, 0].map(() => picture(aside / FOCAL * 180 / Math.PI, true))).at(-1)!;
  near(got.split(" ").map(Number), [0, W / 2 + aside, H / 2], SIDE / 5);
});

test("something that looks like the marker is let go once the search has read the marker elsewhere", () => {
  const like = readFileSync(picture(0, true)), real = readFileSync(picture(25, false)), both = join(TMP, "both.raw"), at = [MM * Math.sin(rad(25)), 0, MM * Math.cos(rad(25))];
  writeFileSync(both, like.map((v, i) => i % W < W / 2 + 2 * SIDE ? v : real[i]));
  const clear = picture(0, false), found: [string, number[]] = ["marker", [BEGAN + 8 * EVERY, 0, rad(25), 0, ...at, MARK, 1]];
  const got = f.ask(...START, ...[clear, clear, both, both, both, both, both].map((file, i) => look(i + 1, file)), found, ...[8, 9, 10, 11, 12].map((i) => look(i, both)));
  near(got[8].split(" ").map(Number), [0, W / 2, H / 2], SIDE / 10, "held");
  near(got.at(-1)!.split(" ").map(Number), [1, W / 2 + FOCAL * rad(25), H / 2], SIDE / 5, "read");
});

test("read again where it was held, it goes on as one that was followed all the time", () => {
  const empty = join(TMP, "lost.raw");
  writeFileSync(empty, Buffer.alloc(W * H, 120));
  const got = looks(picture(0, true), picture(0, true), picture(0, false), ...Array.from({ length: 5 }, () => empty));
  assert.equal(got[2].split(" ")[0], "1", "read");
  assert.notEqual(got.at(-1), "none", "0.17 s later: one seen only once would be gone");
});

test("where the marker is no more nothing is held", () => {
  const empty = join(TMP, "empty.raw"), stripes = join(TMP, "stripes.raw");
  writeFileSync(empty, Buffer.alloc(W * H, 120));
  writeFileSync(stripes, Buffer.from(Uint8Array.from({ length: W * H }, (_, i) => i % W % 90 < 45 ? 40 : 200)));
  for (const file of [empty, stripes]) {
    const got = looks(...Array.from({ length: 30 }, () => file));
    near(got[0].split(" ").map(Number), [0, W / 2, H / 2], 1.5);
    assert.equal(got.at(-1), "none", file);
  }
});

test("a marker that cannot be read is held where it looks most like itself, with a third of the looks at the picture that all places one by one take", () => {
  const half = Math.ceil(3 * SIDE), around = [W / 2 - half, H / 2 - half, W / 2 + half, H / 2 + half];
  const [off, share] = f.numbers("hold_cost", [W, ...around, W / 2, H / 2, SIDE], picture(0, false), picture(4, true));
  assert.ok(off < 1 / 8, `${off} sides from the best place`);
  assert.ok(share > 0 && share < 1 / 3, `${share} times as many`);
});

test("at the lower edge of the picture a marker that cannot be read is held too, and nothing past the edge is looked at", () => {
  const rows = Math.round(H / 2 - 0.9 * SIDE), down = rows / FOCAL, [clear, blurred] = [false, true].map((b) => lower(picture(0, b), rows));
  const got = f.ask(START[0], ["marker", [BEGAN, 0, 0, 0, 0, MM * Math.sin(down), MM * Math.cos(down), MARK]], ...[clear, clear, blurred, blurred].map((file, i) => look(i + 1, file)));
  near(got.at(-1)!.split(" ").map(Number), [0, W / 2, H / 2 + rows], SIDE / 10);
});

test("a marker that cannot be read for long is let go", () => {
  const got = looks(...Array.from({ length: 50 }, () => picture(0, true)));
  assert.notEqual(got[25], "none");
  assert.equal(got.at(-1), "none");
});
