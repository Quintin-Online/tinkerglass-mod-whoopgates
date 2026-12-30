// game.c: which game the settings Game, Laps and Time say.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import mod from "../../../mod.json" with { type: "json" };
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
/** The kind of game, its laps, and how long it takes, ms. */
const said = (name: string, laps: string, time = "60") => f.ask(["game", [], name, laps, time])[0];

test("every choice of the menu is the game it says", () => {
  assert.deepEqual(mod.config.game.options.map((name) => [name, said(name, "5")]), [["Off", "none 0 0"], ["Practice", "race 0 0"], ["Race", "race 5 0"], ["Time Attack", "time attack 0 60000"], ["Chase the Gates", "chase 0 60000"]]);
  assert.deepEqual(mod.config.laps.options.map((laps) => said("Race", laps)), ["race 3 0", "race 5 0", "race 10 0"]);
  for (const [name, kind] of [["Time Attack", "time attack"], ["Chase the Gates", "chase"]]) assert.deepEqual(mod.config.time.options.map((time) => said(name, "3", time)), [`${kind} 0 30000`, `${kind} 0 60000`, `${kind} 0 90000`]);
});

test("without settings that are known there is no game", () => {
  for (const [name, laps] of [["", "3"], ["", ""], ["Racing", "3"], ["race", "3"], ["Race", ""], ["Race", "0"], ["Race", "-3"]]) assert.equal(said(name, laps), "none 0 0", name + " " + laps);
  for (const name of ["Time Attack", "Chase the Gates"]) for (const time of ["", "0", "-30", "long"]) assert.equal(said(name, "3", time), "none 0 0", name + " " + time);
});
