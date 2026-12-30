// calibrate.c: the lens from pictures of the calibration page.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import contract from "../../contract.json" with { type: "json" };
import { Flight, LENS, type Lens, near, pagePose, rad, ROUND, TODO } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const C = contract.calibration, ALL = C.columns * C.rows, W = 1440, H = 1080, FAR = 330;
const { SHOW_PAGE, CLOSER, FURTHER, LEFT, RIGHT, UP, DOWN, SLOWER, TILT, TAKEN } = TODO;

type Page = [string, number[]];
/** The page held in a place of the picture. marks: how many of them are read; aside: mm to the right of there. */
function held(place: number, { lens = LENS, tilt = 0.2, noise = 0, marks = ALL, far = FAR, ms = 0, aside = 0 } = {}): Page {
  const pose = pagePose(lens, [W, H], place, far, tilt);
  pose[3] += aside;
  return ["page", [...lens, ...pose, noise, marks, ms]];
}
/** What it says to pages held up one after the other, and how many pictures it has then. */
const told = (...pages: Page[]) => f.ask(["begin", [W, H]], ...pages).slice(1).map((s) => s.split(" ").map(Number));
/** Pages that are each held long enough to be taken. */
const still = (places: number[], how = {}) => places.flatMap((p) => [held(p, how), held(p, how)]);

test("a page that is seen slowly in new parts of the picture is taken, once", () =>
  assert.deepEqual(told(held(0), held(0), held(0)).map(([todo, n]) => [todo === RIGHT || todo === DOWN ? "elsewhere" : todo, n]), [[SLOWER, 0], [TAKEN, 1], ["elsewhere", 1]]));

test("the parts can be shown in any order, and one picture can show several", () => {
  for (const order of [ROUND, [...ROUND].reverse(), [4, ...ROUND]]) {
    assert.equal(told(...still([...order, order.at(-1)!])).at(-1)![0], TILT, order.join());
  }
});

test("it tells the way to the parts that are missing", () => {
  for (const [places, way] of [[[0, 3, 6, 3], RIGHT], [[2, 5, 8, 5], LEFT], [[0, 1, 2, 1], DOWN], [[6, 7, 8, 7], UP]] as [number[], number][])
    assert.equal(told(...still(places)).at(-1)![0], way, places.join());
});

test("beside the middle of the picture the page goes on to the side it is nearer to", () => {
  const next = (aside: number) => Number(f.ask(["begin", [W, H]], ...still([4], { aside }), ["next"]).at(-1)), across = C.parts_across;
  const [left, right] = [next(-20), next(20)].map((part) => part % across);
  assert.ok(left < across / 2 && right >= across / 2, `${left} ${right}`);
});

test("it goes for one missing part until that is seen, however near the page comes to another", () => {
  const next = (...pages: Page[]) => Number(f.ask(["begin", [W, H]], ...pages, ["next"]).at(-1));
  assert.equal(next(), -1);
  const first = next(...still([0]));
  assert.ok(first >= 0);
  for (const place of [2, 6, 8]) assert.equal(next(...still([0]), held(place)), first, `seen at ${place}`);
  assert.notEqual(next(...still([0, 4, 2, 6])), first);
  assert.equal(next(...still(ROUND)), -1);
});

test("it tells when the page is too far or too near", () => {
  assert.deepEqual(told(held(4, { far: 1000 }), held(4, { far: 1000 })), [[CLOSER, 0], [CLOSER, 0]]);
  assert.deepEqual(told(held(4, { far: 200 }), held(4, { far: 200, marks: 4 })), [[FURTHER, 0], [FURTHER, 0]]);
});

test("it asks for the page when it sees none of it, or not enough", () =>
  assert.deepEqual(told(held(4, { marks: 0 }), held(4, { marks: C.marks_min - 1 }), held(4, { marks: C.marks_min - 1 })), Array(3).fill([SHOW_PAGE, 0])));

test("how much closer or further is told from the picture alone, and is right through any lens", () => {
  for (const focal of [600, 850, 1200]) for (const far of [100, 700, 1500]) {
    const lens: Lens = [focal, focal, W / 2, H / 2, 0, 0], said = f.ask(["begin", [W, H]], held(4, { lens, far }), ["distance"]).slice(1);
    assert.equal(said[0], `${far < 200 ? FURTHER : CLOSER} 0`);
    assert.deepEqual(told(held(4, { lens, far: far * Number(said[1]) / 100 })), [[SLOWER, 0]], `focal length ${focal}, ${far} mm, ${said[1]} %`);
  }
});

test("too far away it asks for the page to come closer, however few of its markers can be read", () =>
  assert.deepEqual(told(held(4, { marks: C.marks_min - 1, far: 1000 })), [[CLOSER, 0]]));

/** mm the page moves to move so many pixels */
const aside = (pixels: number) => pixels * FAR / LENS[0];
test("a page held still is taken though an analog picture's fields are a line apart", () =>
  assert.deepEqual(told(held(4), held(4, { ms: 10, aside: aside(H / 240) })), [[SLOWER, 0], [TAKEN, 1]]));

test("a page is taken when not the same markers were read each time", () =>
  assert.deepEqual(told(held(4), held(4, { marks: ALL - 4 })), [[SLOWER, 0], [TAKEN, 1]]));

test("slowly is a matter of speed: between slow looks the page may move further", () => {
  assert.deepEqual(told(held(4), held(4, { ms: 100, aside: aside(40) })), [[SLOWER, 0], [SLOWER, 0]]);
  assert.deepEqual(told(held(4), held(4, { ms: 500, aside: aside(40) })), [[SLOWER, 0], [TAKEN, 1]]);
});

test("when every part was seen it takes the page only held another way, and only so many times", () => {
  const seen = told(...still(ROUND)), n = seen.at(-1)![1];
  assert.equal(seen.at(-1)![0], TAKEN);
  assert.deepEqual(told(...still([...ROUND, ROUND.at(-1)!])).slice(-2), [[TILT, n], [TILT, n]]);
  assert.deepEqual(told(...still(ROUND), ...still([ROUND.at(-1)!], { tilt: -0.3 })).slice(-1), [[TAKEN, n + 1]]);
  assert.deepEqual(told(...still([...ROUND, ...ROUND])).at(-1), [TILT, 12]);
});

test("the lens comes back from a few pictures, with the noise of real ones", () => {
  for (const lens of [LENS, [700, 700, 720, 540, 0, 0], [620, 830, 700, 560, 0.02, -0.005]] as Lens[]) {
    const said = f.ask(["begin", [W, H]], ...still(ROUND.slice(0, 6), { lens, far: FAR * lens[0] / LENS[0], tilt: 0.35, noise: 0.2 }), ["lens"]);
    const got = said.at(-1)!.split(" ").map(Number);
    near(got.slice(0, 2), lens.slice(0, 2), 0.02 * lens[0], "focal length");
    near(got.slice(6), [0.2 * Math.SQRT2], 0.12, "error");
    // what counts: the same directions for the same pixels
    for (const px of [[100, 100], [720, 540], [1300, 900]]) near(f.numbers("ray", [...got.slice(0, 6), ...px]), f.numbers("ray", [...lens, ...px]), rad(0.7), "direction");
  }
});

test("the lens comes back from as many pictures as there can be", () => {
  const said = f.ask(["begin", [W, H]], ...still([...ROUND, ...ROUND], { tilt: 0.35 }), ["lens"]);
  assert.equal(said.at(-2), `${TILT} 12`);
  near(said.at(-1)!.split(" ").slice(0, 2).map(Number), LENS.slice(0, 2), 0.02 * LENS[0], "focal length");
});

test("the lens comes back though an analog picture's corners are off by some pixels", () => {
  const got = f.ask(["begin", [W, H]], ...still(ROUND, { tilt: 0.35, noise: 1.5 }), ["lens"]).at(-1)!.split(" ").map(Number);
  for (const px of [[100, 100], [720, 540], [1300, 900]]) near(f.numbers("ray", [...got.slice(0, 6), ...px]), f.numbers("ray", [...LENS, ...px]), rad(1.5), "direction");
});

/** The page once round the picture, but never turned to the camera as pagePose does: tilted no more than so much. */
const hardlyTilted = (tilt: number): Page[] => ROUND.flatMap((p) => {
  const at = pagePose(LENS, [W, H], p, FAR, 0).slice(3), page: Page = ["page", [...LENS, p % 2 ? tilt : -tilt, tilt * (p % 3 - 1), 0.05 * p, ...at, 1.5, ALL, 0]];
  return [page, page];
});
test("a page tilted a little is enough, one that is not tilted at all is not", () => {
  const lens = (tilt: number) => f.ask(["begin", [W, H]], ...hardlyTilted(tilt), ["lens"]).at(-1)!;
  near(lens(0.15).split(" ").slice(0, 2).map(Number), LENS.slice(0, 2), 0.03 * LENS[0], "focal length");
  assert.equal(lens(0), "none");
});

const ANALOG: Lens = [659, 674.3, 675.7, 462.9, 0.2323, 0.0153];     // of a BETAFPV Air65 II, calibrated on goggles (2026-12-09)
/** The page slid over the picture by a hand that holds it nearly flat to the camera, which is not turned. */
function slid(): Page[] {
  let state = 419;                              // a hand whose 7 pictures fitted a lens with 1.4 times the focal length
  const some = () => (state = state * 48271 % 2147483647) / 2147483647 * 2 - 1;
  some();
  const lean = [0.1 * some(), 0.1 * some()];
  return ROUND.flatMap((p) => {
    const z = 255 + 30 * some(), turn = [lean[0] + 0.08 * some(), lean[1] + 0.08 * some(), 0.05 * some()];
    const page: Page = ["page", [...ANALOG, ...turn, (p % 3 - 1) * z * 0.8 + 20 * some(), (Math.floor(p / 3) - 1) * z * 0.6 + 20 * some(), z, 2.4, ALL, 0]];
    return [page, page];
  });
}
test("pictures that fit a wrong lens as well as the right one do not tell it", () =>
  assert.equal(f.ask(["begin", [W, H]], ...slid().slice(0, 14), ["lens"]).at(-1), "none"));

test("a camera turned on the spot tells its lens in as many pictures as show every part", () => {
  const got = f.ask(["begin", [W, H]], ...still(ROUND.slice(0, 8), { lens: ANALOG, far: 270, tilt: 0, noise: 2.4 }), ["lens"]).at(-1)!.split(" ").map(Number);
  near(got.slice(0, 2), ANALOG.slice(0, 2), 0.05 * ANALOG[0], "focal length");
});

test("when they do not, pictures from the side do: the camera moved aside and turned back to the page", () => {
  const side = [-0.5, 0.5].flatMap((turn) => { const page: Page = ["page", [...ANALOG, 0, turn, 0, 0, 0, 270, 2.4, ALL, 0]]; return [page, page]; });
  const got = f.ask(["begin", [W, H]], ...slid(), ...side, ["lens"]).at(-1)!.split(" ").map(Number);
  near(got.slice(0, 2), ANALOG.slice(0, 2), 0.05 * ANALOG[0], "focal length");
});

test("a lens is refused while a part is missing, and when the corners do not fit a lens", () => {
  assert.equal(f.ask(["begin", [W, H]], ...still([0, 2]), ["lens"]).at(-1), "none");
  assert.equal(f.ask(["begin", [W, H]], ...still(ROUND, { tilt: 0.35, noise: 4 }), ["lens"]).at(-1), "none");
});

test("without memory there is no lens; a guess less is still enough", () => {
  const pages = still(ROUND, { tilt: 0.35 }), views = told(...pages).at(-1)![1], GUESSES = 7;       // each with a first pose and two answers a picture
  const lens = (FAULT_ALLOC: string) => f.ask({ FAULT_ALLOC }, ["begin", [W, H]], ...pages, ["lens"]).at(-1)!;
  assert.equal(lens("1+"), "none");
  assert.equal(lens(String(3 * GUESSES * views + 1)), "none");
  near(lens("1").split(" ").slice(0, 2).map(Number), LENS.slice(0, 2), 0.03 * LENS[0], "focal length");
});
