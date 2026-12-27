// line.c: when the drone was 1.2 m from a gate's marker, read there or worked out.
import assert from "node:assert/strict";
import { hostC } from "../../../../host/testing.ts";
import { Flight } from "../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const LINE = 1200;
/** So far from the marker at ms, slanting in from the side. */
const away = (ms: number, mm: number): [string, number[]] => ["sight", [ms, mm * 0.6, 0, -mm * 0.8]];
/** Pictures every 17 ms from one time to another, the drone at the line at ms 5000, at so many mm a ms. */
const way = (from: number, to: number, speed = 2) => { const all = []; for (let ms = from; ms <= to; ms += 17) all.push(away(ms, LINE - speed * (ms - 5000))); return all; };
const when = (sights: [string, number[]][]) => { const [ms, ...how] = f.ask(["trail_begin"], ...sights, ["line_when"]).at(-1)!.split(" "); return { ms: Number(ms), how: how.join(" ") }; };
const is = (got: { ms: number; how: string }, ms: number, how: string, off = 0.5) => assert.ok(got.how === how && Math.abs(got.ms - ms) <= off, JSON.stringify(got) + `, want ${ms} ${how}`);

test("read as it goes by, to a part of the time between two pictures", () => {
  is(when(way(4505, 5300)), 5000, "read");
  is(when(way(4511, 5300)), 5000, "read");
  is(when(way(4600, 5200, 6)), 5000, "read");
});

test("a place read wrong does not move it", () => {
  const sights = way(4505, 5300);
  sights[25][1][3] -= 500;
  is(when(sights), 5000, "read", 2);
});

test("lost shortly before the line, or first seen shortly after it, it is worked out", () => {
  is(when(way(4500, 4860)), 5000, "worked out", 1);
  is(when(way(5100, 5500)), 5000, "worked out", 1);
  is(when(way(4500, 4690)), 5000, "worked out", 1);
  is(when(way(5030, 5098)), 5000, "worked out", 1);
  is(when([...way(4400, 4640).map((s): [string, number[]] => away(s[1][0], 1840)), ...way(4680, 4860)]), 5000, "worked out", 1);
});

test("one place read wrong beyond the line does not make a time read that is not", () => {
  const sights = way(5100, 5500);
  sights[12] = away(sights[12][1][0], 1500);
  assert.equal(when(sights).how, "worked out");
});

test("too far from the line, or with too few sights, it is the time of the sight nearest to it", () => {
  is(when(way(4000, 4595)), 4595, "worked out");
  is(when(way(5400, 5553)), 5400, "worked out");
  is(when(way(5030, 5081)), 5030, "worked out");
  is(when([away(4980, 1240), away(5000, 1201), away(5020, 1160)]), 5020, "worked out");
  is(when(way(4505, 4900, -2)), 4505, "worked out");
});

test("a visit to the line some time before is another one", () => is(when([...way(1000, 1600).map((s): [string, number[]] => away(s[1][0], 1300)), ...way(5100, 5500)]), 5000, "worked out", 1));

test("nor does one inside the line before count as this one", () => is(when([...way(4505, 5300).map((s): [string, number[]] => ["sight", [s[1][0] - 4000, ...s[1].slice(1)]]), ...way(5100, 5500)]), 5000, "worked out", 1));
