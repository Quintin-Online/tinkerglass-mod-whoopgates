// game.c: which game the settings Game and Laps say.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import mod from "../../../mod.json" with { type: "json" };
import { Flight } from "../../support/flight.ts";

const { before, test } = hostC;
let f: Flight;
before(() => { f = new Flight(); });
const said = (name: string, laps: string) => f.ask(["game", [], name, laps])[0];

test("every choice of the menu is the game it says", () => {
  assert.deepEqual(mod.config.game.options.map((name) => [name, said(name, "5")]), [["Off", "none 0"], ["Practice", "race 0"], ["Race", "race 5"], ["Time Attack", "time attack 0"], ["Chase the Gates", "chase 0"]]);
  assert.deepEqual(mod.config.laps.options.map((laps) => said("Race", laps)), ["race 3", "race 5", "race 10"]);
});

test("without settings that are known there is no game", () => {
  for (const [name, laps] of [["", "3"], ["", ""], ["Racing", "3"], ["race", "3"], ["Race", ""], ["Race", "0"], ["Race", "-3"]]) assert.equal(said(name, laps), "none 0", name + " " + laps);
});
