// pass.c: through a gate, past it, or not known, once its marker is out of view.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight, red: number, blue: number, wide: number;
before(() => { f = new Flight(); red = f.marker("square small red above"); blue = f.marker("circle small blue left"); wide = f.marker("square large red above"); });
type Seen = [number: number, x: number, y: number, z: number];
/** What is said picture by picture; the answers that say something, with their times. */
const race = (pictures: { ms: number; seen: Seen[] }[]) =>
  f.ask(["race_begin"], ...pictures.map((p) => ["race", [p.ms, ...p.seen.flat()]] as [string, number[]])).slice(1).flatMap((said, i) => said ? [`${pictures[i].ms}: ${said}`] : []);
/** Coming at a marker at 2 mm a ms up to 700 mm before it, last seen at ms 1000. */
const at = (number: number, x: number, y: number, last = 1000) => Array.from({ length: 30 }, (_, i) => ({ ms: last + (i - 29) * 20, seen: [[number, x, y, -700 + (i - 29) * 40]] as Seen[] }));
const empty = (...ms: number[]) => ms.map((t) => ({ ms: t, seen: [] as Seen[] }));
const middle = (gate: string) => f.numbers("opening", [["square", "circle"].indexOf(gate.split(" ")[0]), ["small", "medium", "large"].indexOf(gate.split(" ")[1]), 0, ["left", "right", "above", "below"].indexOf(gate.split(" ")[2])]);

test("through its opening, once the marker is out of view for a while, and once", () => {
  const [x, y] = middle("square small above");
  assert.deepEqual(race([...at(red, x, y), ...empty(1100, 1350, 1351, 1400)]), [`1351: flown through ${red}`]);
});

test("what a gate allows round its middle goes with its size and its side", () => {
  for (const [marker, gate] of [[() => red, "square small above"], [() => blue, "circle small left"], [() => wide, "square large above"]] as const) {
    const [x, y, half] = middle(gate), said = (off: number) => race([...at(marker(), x, y + off), ...empty(1400)])[0].replace(/^1400: | \d+$/g, "");
    assert.deepEqual([half + 380, half + 400, half + 680, half + 700].map(said), ["flown through", "not known", "not known", "flown past"], gate);
  }
});

test("a marker lost for a moment is no pass", () => {
  const [x, y] = middle("square small above"), way = at(red, x, y);
  assert.deepEqual(race([...way.slice(0, 15), ...way.slice(20)]), []);
});

test("a marker lost far from its gate is no pass", () => {
  assert.deepEqual(race([{ ms: 0, seen: [[red, 0, 0, -1590]] }, ...empty(400)]), [`400: not known ${red}`]);
  assert.deepEqual(race([{ ms: 0, seen: [[red, 0, 0, -1610]] }, ...empty(400)]), []);
  assert.deepEqual(race([{ ms: 0, seen: [[red, 1000, 0, -1300]] }, ...empty(400)]), [], "in a straight line, not to the gate's plane");
});

test("near a gate, not coming nearer: not known", () => {
  assert.deepEqual(race([...Array.from({ length: 20 }, (_, i) => ({ ms: i * 20, seen: [[red, 0, 0, -900]] as Seen[] })), ...empty(800)]), [`800: not known ${red}`]);
});

test("each gate has a way of its own, and the same gate again is another pass", () => {
  const [x, y] = middle("square small above"), [bx, by] = middle("circle small left"), a = at(red, x, y), b = at(blue, bx + 1000, by);
  const both = a.map((p, i) => ({ ms: p.ms, seen: [...p.seen, ...b[i].seen] }));
  assert.deepEqual(race([...both, ...empty(1400), ...at(red, x, y, 9000), ...empty(9400)]), [`1400: flown through ${red}, flown past ${blue}`, `9400: flown through ${red}`]);
});

test("a gate just flown through is not told of again", () => {
  const [x, y] = middle("square small above");
  assert.deepEqual(race([...at(red, x, y), ...empty(1400), { ms: 1500, seen: [[red, x, y, -800]] as Seen[] }, ...empty(1900), { ms: 2490, seen: [[red, x, y, -800]] as Seen[] }, ...empty(2900), { ms: 3100, seen: [[red, x, y, -800]] as Seen[] }, ...empty(3500)]), [`1400: flown through ${red}`, `3500: not known ${red}`]);
});

test("only its own gate, only for a while, and only in one flight: that it was just flown through", () => {
  const [x, y, half] = middle("square small above"), once = (ms: number) => ({ ms, seen: [[red, x, y, -800]] as Seen[] });
  assert.deepEqual(race([...at(red, x, y + half + 700), ...empty(1400), ...at(red, x, y, 2000), ...empty(2400)]), [`1400: flown past ${red}`, `2400: flown through ${red}`]);
  assert.deepEqual(race([...at(red, x, y), ...empty(1400), once(2550), ...empty(2950)]), [`1400: flown through ${red}`, `2950: not known ${red}`]);
  const flight = (last: number) => [...at(red, x, y, last), ...empty(last + 400)].map((p) => ["race", [p.ms, ...p.seen.flat()]] as [string, number[]]);
  assert.equal(f.ask(["race_begin"], ...flight(1000), ["race_begin"], ...flight(2000)).at(-1), `flown through ${red}`);
});

test("a pass has the time the drone was at the clock's line", () => {
  const [x, y] = middle("square small above"), sights = Array.from({ length: 40 }, (_, i) => ({ ms: 1000 + (i - 39) * 20, z: -700 + (i - 39) * 40 }));
  f.ask(["race_begin"], ...sights.map((s) => ["race", [s.ms, red, x, y, s.z]] as [string, number[]]), ["race", [1400]]);
  const [at] = f.ask(["race_begin"], ...sights.map((s) => ["race", [s.ms, red, x, y, s.z]] as [string, number[]]), ["race", [1400]], ["race_time"]).slice(-1);
  assert.equal(at, `${Math.round(1000 - (Math.sqrt(1200 ** 2 - x ** 2 - y ** 2) - 700) / 2)}`);
});

test("when the flight begins anew the ways so far are forgotten", () => {
  const [x, y] = middle("square small above"), way = at(red, x, y).map((p) => ["race", [p.ms, ...p.seen.flat()]] as [string, number[]]);
  assert.deepEqual(f.ask(["race_begin"], ...way, ["race_begin"], ["race", [1400]]).at(-1), "");
  assert.equal(f.ask(["race_begin"], ...way, ["race_begin"], ["race", [1050, red, x, y, -600]], ["race", [1450]]).at(-1), `not known ${red}`, "one sight says nothing of the way");
});
