// racing.c: how a track comes to be learned, and what the pilot is told of it, from the menu to the game.
import assert from "node:assert/strict";
import { rmSync, writeFileSync } from "node:fs";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { type Cmd, fly, racingGoggles, see, shows } from "../../support/racing.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-learning-");
let f: Flight, A = 0, B = 0, C = 0;
before(() => { f = new Flight(); [A, B, C] = ["square small red above", "circle small blue above", "hexagon small purple above"].map((g) => f.marker(g)); });
after(() => rmSync(TMP, { recursive: true, force: true }));

const heading: Cmd = ["racing_heading"], calls = (ms: number): Cmd => ["racing_calls", [ms]], LEARNING = "[LEARNING TRACK]", READY = "[TRACK READY 2 GATES good]";
/** The race sees the menu open or closed at a time, with a game against the clock. */
const menu = (open: number, ms: number): Cmd => ["racing_game", [1, open, ms, 0]];
/** It sees these switches at a time; laps: 0 for Practice or no game. */
const switched = (learn: number, game: number, laps: number, ms: number): Cmd => ["racing_switched", [learn, game, laps, 0, ms]];
/** No track is saved, unless there is one here. */
function goggles(on: Parameters<typeof racingGoggles>[2], track?: number[]) {
  const g = racingGoggles(f, TMP, on, track);
  return { ...g, opened: ["racing_set", [], g.popup, "a frame"] as Cmd, closed: ["racing_set", [], g.popup, ""] as Cmd, choose: (values: string): Cmd => ["racing_set", [], g.conf, values] };
}
const told = (said: string[]) => said.filter((s) => s && s !== "seen");

test("a game without a track: it is learned at once, the pilot is told when the menu is closed, and then the game begins", () => {
  const g = goggles({ game: "Time Attack" });
  writeFileSync(g.popup, "a frame");          // as when Show gates is switched on in the menu
  const said = told(g.ask(menu(1, 1000), heading, shows(1000), g.closed, menu(0, 2000), heading, see(4999), heading, see(5000), heading, shows(5000),
                          fly(10000, A, B, A), see(17400), heading, calls(17400), see(20399), heading, calls(20399), see(20400), heading, calls(20400)));
  assert.deepEqual(said, ["no numbers / [LEARNING 0]|", LEARNING, LEARNING, "no numbers / [LEARNING 0]|", READY, "0", READY, "0", "3"]);
  assert.equal(g.saved(), `${A} ${B}\n`);
});

test("with Race or Practice lap 1 begins at the first gate, once the track is learned there", () => {
  for (const on of [{ game: "Practice" }, { game: "Race", laps: 3 }]) {
    const said = told(goggles(on).ask(switched(0, 1, "laps" in on ? 3 : 0, 2000), heading, fly(10000, A, B, A), see(17400), heading, shows(17400), fly(20000, B, A), see(24400), shows(24400)));
    assert.deepEqual(said.slice(0, 3), [LEARNING, READY, "no numbers / [LAP 1][TIME 0.00][NEXT 1]|"], on.game);
    assert.match(said[3], /\[LAP 1\]\[TIME 0\.\d\d\]\[NEXT 2\]/);
  }
});

test("Learn track tells the same, over a saved track and with Game off", () => {
  const g = goggles({ learn: 1 }, [B, C]);
  assert.deepEqual(told(g.ask(switched(1, 0, 0, 2000), heading, fly(10000, A, B, A), see(17400), heading, shows(17400), see(20400), heading)), [LEARNING, READY, "no numbers / no board"]);
  assert.equal(g.saved(), `${A} ${B}\n`);
});

test("a saved track is not learned again by itself", () => {
  const g = goggles({ game: "Practice" }, [B, C]);
  assert.deepEqual(told(g.ask(switched(0, 1, 0, 2000), heading, fly(10000, A, B, A), see(17400), heading, ["racing_track"])), ["not needed 2"]);
  assert.equal(g.saved(), `${B} ${C}\n`);
});

test("Game off ends the learning it began, and what is told of it", () => {
  const g = goggles({ game: "Practice" });
  assert.deepEqual(told(g.ask(switched(0, 1, 0, 2000), heading, g.choose("game=Off"), switched(0, 0, 0, 2500), heading, shows(2500), ["racing_track"])), [LEARNING, "no numbers / no board", "not needed 0"]);
  assert.equal(g.saved(), "");
});

test("a track learned just as the picture goes is told when it is back", () => {
  const said = told(goggles({ game: "Time Attack" }).ask(menu(0, 2000), see(5000), fly(10000, A, B, A), ["racing_lost", [17050]], heading, ["racing_lost", [25000]], heading, calls(25000), see(30000), heading, calls(30000), see(33000), heading, calls(33000)));
  assert.deepEqual(said, ["0", READY, "0", "3"]);
});

test("the menu opened while the track is told as ready: the game waits until it is closed", () => {
  const g = goggles({ game: "Time Attack" });
  const said = told(g.ask(menu(0, 2000), see(5000), fly(10000, A, B, A), see(17400), heading, g.opened, menu(1, 18000), see(25000), heading, calls(25000), g.closed, menu(0, 26000), heading, calls(26000)));
  assert.deepEqual(said, [READY, "0", "3"]);
});

test("Learn track switched on while a track is learned already begins it anew, and says so", () => {
  const g = goggles({ game: "Practice" });
  const said = told(g.ask(switched(0, 1, 0, 2000), heading, fly(10000, A, B), see(14400), heading, shows(14400), g.choose("game=Practice;learn=1"), switched(1, 1, 0, 15000), heading, shows(15000), see(16000), heading, fly(20000, B, C), see(24400), shows(24400), fly(26000, B), see(27400)));
  assert.deepEqual(said, [LEARNING, "no numbers / [LEARNING 2]|", LEARNING, "no numbers / [LEARNING 0]|", LEARNING, "no numbers / [LEARNING 2]|"]);
  assert.equal(g.saved(), `${B} ${C}\n`);
});
