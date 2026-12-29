// chase.c: the gates of Chase the Gates, chosen by chance.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
/** So many gates one after another: the one to be flown, the one after it, how many of all count then, and whether it does itself. */
const chase = (gates: number, luck: number, n: number) => f.ask(["chase", [gates, luck, n]])[0].split(", ").map((s) => s.split(" ").map(Number));

test("the one after it is the next one to be flown, never the same twice in a row, and only that one counts", () => {
  for (const gates of [2, 3, 7]) for (const luck of [0, 1, 123456789, 4294967295]) {
    const all = chase(gates, luck, 200);
    all.forEach(([now, then, wanted, itself], i) => {
      assert.ok(now >= 0 && now < gates && then >= 0 && then < gates && now !== then, `${gates} ${luck} ${i}: ${now} ${then}`);
      assert.deepEqual([wanted, itself], [1, 1]);
      if (i) assert.equal(now, all[i - 1][1]);
    });
  }
});

test("each gate comes as often as any other, and after each every other one", () => {
  const n = 6000, gates = 4, all = chase(gates, 42, n), times = Array(gates).fill(0), after = new Map<string, number>();
  for (const [now, then] of all) { times[now]++; after.set(`${now} ${then}`, (after.get(`${now} ${then}`) ?? 0) + 1); }
  for (const t of times) assert.ok(Math.abs(t - n / gates) < 0.1 * n / gates, `${times}`);
  assert.equal(after.size, gates * (gates - 1));
  for (const t of after.values()) assert.ok(Math.abs(t - n / 12) < 0.2 * n / 12, JSON.stringify([...after]));
});

test("another luck is another game, from its first gate on", () => {
  const games = Array.from({ length: 60 }, (_, i) => chase(3, 1000 + 16 * i, 8).map(([now]) => now).join(""));
  assert.ok(new Set(games).size > 40, `${new Set(games).size}`);
  assert.deepEqual([...new Set(games.map((g) => g[0]))].sort(), ["0", "1", "2"]);
});

test("on a track of one gate it is always that one", () => assert.deepEqual(chase(1, 5, 3), Array(4).fill([0, 0, 1, 1])));

test("when none is chosen every gate counts", () => { for (const place of [0, 5]) assert.equal(f.ask(["chase_none", [place]])[0], "1"); });
