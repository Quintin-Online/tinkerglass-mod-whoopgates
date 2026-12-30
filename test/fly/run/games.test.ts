// racing.c and desk.c: the games against the clock while the gates are shown, with the menu and the saved records.
import assert from "node:assert/strict";
import { chmodSync, rmSync, writeFileSync } from "node:fs";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { popupAt } from "../../support/goggles.ts";
import { type Cmd, fly, racingGoggles, see, shows } from "../../support/racing.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-games-");
let f: Flight, A = 0, B = 0, C = 0;
before(() => { f = new Flight(); [A, B, C] = ["square small red above", "circle small blue above", "hexagon small purple above"].map((g) => f.marker(g)); });
after(() => rmSync(TMP, { recursive: true, force: true }));

const SILENT = "0", GO = "4";
const calls = (ms: number): Cmd => ["racing_calls", [ms]];
/** The race sees the menu open or closed, at a time; lost: without a picture. */
const menu = (open: number, ms: number, lost = 0): Cmd => ["racing_game", [1, open, ms, lost]];
/** Goggles on which Time Attack is chosen; opened, closed: the menu is, from then on. */
function goggles(on = {}, track: number[] | undefined = [A, B], records?: string) {
  const g = racingGoggles(f, TMP, { game: "Time Attack", ...on }, track, records);
  return { ...g, opened: ["racing_set", [], g.popup, "a frame"] as Cmd, closed: ["racing_set", [], g.popup, ""] as Cmd, choose: (values: string): Cmd => ["racing_set", [], g.conf, values],
           says: (...cmds: Cmd[]) => g.ask(...cmds).at(-1)!.replace(/^no numbers \/ /, "") };
}
/** Seen closed at 2 s it goes at 5 s and is over at 65 s. */
const GOES = menu(0, 2000);

test("3, 2, 1 and GO are called out once the menu is closed, then the time runs and gates count", () => {
  const g = goggles({}, [A, B], "0 0 15\n");
  const said = g.ask(g.opened, menu(1, 1000), calls(1000), shows(1000), g.closed, GOES, calls(2000), calls(3500), calls(4999), calls(5000), calls(6000), shows(5000), fly(10000, A, B, A), see(17400), shows(20000));
  assert.deepEqual([said[2], ...said.slice(6, 11)], [SILENT, "3", "2", "1", GO, SILENT]);
  assert.deepEqual([said[3], said[11], said.at(-1)], ["no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0][RECORD 15]", "no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0][RECORD 15]", "no numbers / [TIME ATTACK][TIME 45.00]|[GATES 3][RECORD 15]"]);
});

test("a new record is told and saved, and there again the next time", () => {
  const g = goggles({}, [A, B], "0 0 1 0\n");
  assert.equal(g.says(GOES, fly(10000, A, B, A), see(17400), see(66500), shows(66600)), "[TIME UP][TIME 0.00 bad]|[GATES 3 good][RECORD 3]|[NEW RECORD good]");
  assert.equal(g.records(), "0 0 3 0\n");
  assert.equal(g.says(GOES, shows(2000)), "[TIME ATTACK][TIME 60.00]|[GATES 0][RECORD 3]");
});

test("opening the menu ends a game without a record, and closing it begins the next one", () => {
  const g = goggles();
  const said = g.ask(GOES, fly(10000, A, B), see(14400), g.opened, menu(1, 20000), shows(20000), g.closed, menu(0, 30000), calls(30000), shows(33000), see(90000), see(99000));
  assert.deepEqual([said[5], said[8], said[9]], ["no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0]", "3", "no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0]"]);
  assert.equal(g.records(), "");
});

test("while a track is learned there is no game; once it is, the first one begins, and the records of the old track are gone", () => {
  const g = goggles({ learn: 1 }, [B, C], "0 0 9\n");
  const said = g.ask(GOES, calls(2000), shows(2000), fly(10000, A, B, A), see(17400), see(20400), calls(20400), shows(20400));
  assert.deepEqual([said[1], said[2], said.at(-2), said.at(-1)], [SILENT, "no numbers / [LEARNING 0]|", "3", "no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0]"]);
  assert.deepEqual([g.saved(), g.records()], [`${A} ${B}\n`, "0 0 0 0\n"]);
});

test("the clock runs on without a picture, and a gate just flown still counts", () => {
  const g = goggles();
  assert.equal(g.says(GOES, fly(10000, A), ["racing_lost", [11020]], ["racing_lost", [25000]], shows(25000)), "[TIME ATTACK][TIME 40.00]|[GATES 1]");
  assert.equal(g.says(GOES, fly(10000, A), ["racing_lost", [11020]], ["racing_lost", [66600]], shows(66600)), "[TIME UP][TIME 0.00 bad]|[GATES 1 good][RECORD 1]|[NEW RECORD good]");
});

test("no game begins before there is a picture", () => {
  assert.deepEqual(goggles().ask(menu(0, 2000, 1), calls(2000), ["racing_lost", [9000]], calls(9000), see(20000), calls(20000)).filter((s) => s), ["seen", SILENT, SILENT, "3"]);
});

test("a record belongs to the game it was flown in, also when another one is chosen as soon as the time is up", () => {
  const g = goggles();
  g.ask(GOES, fly(10000, A), see(11400), see(65100), g.choose("game=Off"), ["racing_game", [0, 0, 65200]]);
  assert.equal(g.records(), "0 0 1 0\n");
});

test("no gate is the next one, and there are no flags", () => {
  assert.match(goggles({ numbers: 1 }).ask(GOES, fly(10000, A), see(11400), shows(11500)).at(-1)!, new RegExp(`^${A} ${B} / `));
});

test("after a game against the clock a race begins with its first lap", () => {
  const g = goggles();
  const said = g.ask(GOES, fly(10000, A, B, A), see(17400), g.choose("game=Race;laps=3"), ["racing_switched", [0, 1, 3, 0, 20000]], shows(20000), calls(20000));
  assert.deepEqual(said.slice(-2), ["no numbers / [LAP 1][TIME 0.00][NEXT 1]|" + said.at(-2)!.split("|")[1], SILENT]);
});

test("records that cannot be read or saved are none, and the log says so", () => {
  const bad = goggles({}, [A, B], "rubbish\n");
  assert.equal(bad.says(GOES, shows(2000)), "[TIME ATTACK][TIME 60.00]|[GATES 0]");
  assert.match(bad.log(), / W whoopgates\[\d+\] the saved records cannot be read/);
});

test("a record that cannot be saved is told all the same, and the log says so", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const g = goggles();
  chmodSync(g.data, 0o555);
  try { assert.match(g.says(GOES, fly(10000, A), see(11400), see(66500), shows(66600)), /NEW RECORD/); } finally { chmodSync(g.data, 0o755); }
  assert.match(g.log(), / E whoopgates\[\d+\] the records cannot be saved/);
});

test("Chase the Gates: the gate that is told is bright, each one counts in its turn, and it has a record of its own", () => {
  const g = goggles({ game: "Chase the Gates" }, [A, B, C], "0 0 15 1\n"), at = [A, B, C];
  /** The places of the gate to be flown and of the one after it, from 1 on. */
  const told = (said: string) => /\[FLY (\d)\].*\[THEN (\d)\]/.exec(said)!.slice(1).map(Number);
  const first = g.ask(GOES, shows(2000)).at(-1)!, [fly1, then1] = told(first);
  assert.equal(first.split(" / ")[0], at.map((m, i) => i === fly1 - 1 ? `${m}*` : m).join(" "), "Gate numbers is off");
  const said = g.ask(GOES, fly(10000, at[fly1 - 1], at[then1 - 1]), see(14400), shows(15000), see(66500), shows(66600));
  const [fly2] = told(said[3]);
  assert.notEqual(fly2, then1);
  assert.match(said[3], /\[CHASE\]\[TIME 50\.00\].*\[GATES 2\]\[RECORD 1\]/);
  assert.equal(said.at(-1), `${at.join(" ")} / [TIME UP][TIME 0.00 bad]|[GATES 2 good][RECORD 2]|[NEW RECORD good]`);
  assert.equal(g.records(), "0 0 15 2\n");
});

test("while the menu is open no gate is told in a chase", () => {
  const g = goggles({ game: "Chase the Gates" });
  assert.equal(g.ask(g.opened, menu(1, 1000), shows(1000)).at(-1), `${A} ${B} / [CHASE][TIME 60.00]|[GATES 0]`);
});

test("with another track the old records are taken away before it is saved", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const g = goggles({ learn: 1 }, [B, C], "0 0 9 9\n");
  chmodSync(g.data, 0o555);
  try { g.ask(GOES, fly(10000, A, B, A), see(17400)); } finally { chmodSync(g.data, 0o755); }
  assert.deepEqual([...g.log().matchAll(/the (records|track) cannot be saved/g)].map((m) => m[1]), ["records", "track"], "the order they are tried in");
});

test("a last gate that is told after the menu was opened still counts, but only for so long", () => {
  const g = goggles({}, [A, B], "0 0 1 0\n"), late = [g.closed, GOES, fly(10000, A), see(11400), fly(63600, B), g.opened];
  assert.equal(g.says(...late, menu(1, 64700), shows(64700)), "[TIME ATTACK][TIME 60.00]|[GATES 0][RECORD 1]", "opened before the time is up the game is over");
  assert.equal(g.says(...late, menu(1, 65050), see(65100), shows(65200)), "[TIME UP][TIME 0.00 bad]|[GATES 2][RECORD 1]");
  assert.equal(g.says(...late, menu(1, 65050), see(66600), shows(66700)), "[TIME UP][TIME 0.00 bad]|[GATES 2 good][RECORD 2]|[NEW RECORD good]", "it is told while the menu is open");
  assert.equal(g.records(), "0 0 2 0\n");
});

test("closing the menu begins the next game, however soon after the time was up it was opened and closed", () => {
  for (const [open, close] of [[65050, 65600], [65050, 70000], [80000, 80600]]) {
    const g = goggles(), said = g.ask(g.closed, GOES, fly(10000, A), see(11400), see(65010), g.opened, menu(1, open), g.closed, menu(0, close), calls(close), shows(close));
    assert.deepEqual(said.slice(-2), ["3", "no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0][RECORD 1]|[GAME 1][GATES 1 good]"], `${open} ${close}`);
    assert.equal(g.records(), "0 0 1 0\n");
  }
});

test("after a game too the next one waits for a picture", () => {
  const g = goggles(), said = g.ask(g.closed, GOES, fly(10000, A), see(11400), see(66600), g.opened, menu(1, 67000), g.closed, menu(0, 68000, 1), calls(68000), shows(68000), ["racing_lost", [75000]], calls(75000), see(76000), calls(76000));
  assert.deepEqual(said.filter((s) => /^\d$/.test(s)), [SILENT, SILENT, "3"]);
  assert.match(said.find((s) => s.includes("TIME"))!, /TIME UP.*GATES 1 good/);
});

test("a result of the old track is no record of the new one", () => {
  const g = goggles({}, [A, B]);
  const said = g.ask(g.closed, GOES, fly(10000, A, B), see(14400), see(66600), g.opened, menu(1, 67000), g.choose("game=Time Attack;learn=1"), g.closed, menu(0, 68000), ["racing_wait", [700]], see(68020), fly(70000, B, C, B), see(77400), shows(77500));
  assert.equal(said.at(-1), "no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0]");
  assert.deepEqual([g.saved(), g.records()], [`${B} ${C}\n`, "0 0 0 0\n"]);
});

test("while a track is learned the numbers are as Gate numbers says, in a chase too", () => {
  for (const [numbers, shown] of [[0, "no numbers"], [1, `${A}`]] as const) {
    const g = goggles({ game: "Chase the Gates", learn: 1, numbers }, []);
    assert.equal(g.ask(GOES, fly(10000, A), see(11400), shows(11500)).at(-1), `${shown} / [LEARNING 1]|`);
  }
});

test("a record is saved when Show gates is switched off as soon as the time is up, and none before", () => {
  for (const [ms, saved] of [[64900, ""], [65000, "0 0 1 0\n"]] as const) {
    const g = goggles();
    g.ask(GOES, fly(10000, A), see(11400), see(ms), ["racing_end", [ms]]);
    assert.equal(g.records(), saved, `${ms}`);
  }
});

/** What is told of the games before. */
const before_it = (said: string) => said.split("|").filter((part) => part.startsWith("[GAME"));

test("through the first gate the next game is counted down to, as a race begins there, and the last one joins the list", () => {
  const g = goggles(), said = g.ask(g.closed, GOES, fly(10000, A, B), see(14400), see(66600), fly(67000, A), see(68400), calls(68400), shows(68400), fly(72000, B), see(73400), calls(73400), fly(75000, A), see(76400), calls(76400), shows(76400));
  assert.deepEqual(said.filter((s) => /^\d$/.test(s)), [SILENT, SILENT, "3"]);
  assert.deepEqual(said.filter((s) => s.includes("TIME")), [`${A}* / [TIME UP][TIME 0.00 bad]|[GATES 2 good][RECORD 2]|[NEW RECORD good]`, "no numbers / [TIME ATTACK][TIME 60.00]|[GATES 0][RECORD 2]|[GAME 1][GATES 2 good]"]);
});

test("only games played to the end are in the list, which stays when the menu was open and begins anew with another game", () => {
  const g = goggles(), first = [g.closed, GOES, fly(10000, A, B), see(14400), see(66600), g.opened, menu(1, 67000), g.closed, menu(0, 68000), see(71000)], given_up = [fly(80000, A), see(81400), g.opened, menu(1, 82000), g.closed, menu(0, 83000)];
  assert.deepEqual(before_it(g.says(...first, ...given_up, shows(83000))), ["[GAME 1][GATES 2 good]"]);
  const other = [g.choose("game=Chase the Gates"), ["racing_wait", [700]] as Cmd, see(83100), shows(83100)];
  assert.deepEqual(before_it(g.says(...first, ...other)), []);
});

test("the race knows where the menu is, and that it was closed", () => {
  const g = goggles(), WHERE: Cmd = ["racing_menu"];
  writeFileSync(g.popup, popupAt(340, 70, 1240, 940));
  assert.deepEqual(g.ask(menu(1, 1000), WHERE, g.closed, menu(0, 2000), WHERE).filter((s) => s && s !== "seen"), ["340 70 1580 1010", "closed"]);
});

test("another game chosen just before the menu is closed is the one that begins", () => {
  const g = goggles(), names = ["Chase the Gates", "Time Attack"], rounds = Array.from({ length: 8 }, (_, i) => {
    const at = 1000 + i * 1000;
    return [g.opened, menu(1, at), g.choose(`game=${names[i % 2]}`), g.closed, menu(0, at + 500), calls(at + 500), shows(at + 500)];
  });
  const said = g.ask(...rounds.flat()).filter((s) => s.startsWith("no numbers") || s.includes("["));
  assert.deepEqual(said.map((s) => /\[(CHASE|TIME ATTACK)\]/.exec(s)?.[1]), rounds.map((_, i) => ["CHASE", "TIME ATTACK"][i % 2]));
});

test("the settings and the menu are looked at every 0.1 s at most: in between the thread rests", () => {
  // over a second, as the time to wait until goes over one then
  const [looks, ms] = goggles().ask(["racing_looks", [1200]]).at(-1)!.split(" ").map(Number);
  assert.ok(looks >= 1 && looks <= ms / 100 + 2, `${looks} in ${ms} ms`);
});

test("without a track and records before, and with both saved well, the log has no error and no warning", () => {
  const g = racingGoggles(f, TMP, { game: "Time Attack", learn: 1 });
  g.ask(GOES, fly(10000, A, B, A), see(17400), see(20400), fly(30000, A, B), see(34400), see(85000));
  assert.deepEqual([g.saved(), g.records(), g.settings().match(/learn=\d/)?.[0]], [`${A} ${B}\n`, "0 0 2 0\n", "learn=0"]);
  assert.match(g.log(), / I whoopgates\[\d+\] the track is learned: 2 gates/);
  assert.doesNotMatch(g.log(), / [EW] whoopgates/);
});

test("GAME OVER is told for a second when the time is up, but not of a game that was given up, nor of a race", () => {
  const over = (ms: number): Cmd => ["racing_heading", [ms]], g = goggles();
  /** What is told over the picture at the end, after all that. */
  const last = (on: typeof g, ...cmds: Cmd[]) => on.ask(...cmds).at(-1);
  assert.deepEqual([2000, 5000, 64999, 65000, 65999, 66000].map((ms) => last(g, GOES, see(ms), over(ms))), ["", "", "", "[GAME OVER]", "[GAME OVER]", ""]);
  assert.equal(last(g, GOES, fly(10000, A), see(11400), g.opened, menu(1, 20000), over(65500)), "", "given up");
  const other = goggles();
  assert.equal(last(other, GOES, see(65000), other.choose("game=Off"), ["racing_game", [0, 0, 65200]], over(65300)), "", "another game was chosen");
  const race = racingGoggles(f, TMP, { game: "Race", laps: 3 }, [A, B]);
  assert.equal(race.ask(["racing_switched", [0, 1, 3, 0]], fly(10000, A, B, A, B, A, B, A), see(29400), over(29400)).at(-1), "");
});

const over = (ms: number): Cmd => ["racing_heading", [ms]];
/** What stands above the gates, * at the bright one, after all that. */
const numbers = (g: ReturnType<typeof goggles>, ...cmds: Cmd[]) => g.ask(...cmds).at(-1)!.split(" / ")[0];

test("three seconds after the time is up it is told for a second how to play again, in both games", () => {
  for (const game of ["Time Attack", "Chase the Gates"]) {
    const g = goggles({ game });
    assert.deepEqual([66000, 67999, 68000, 68999, 69000].map((ms) => g.ask(GOES, see(ms), over(ms)).at(-1)), ["", "", "[FLY GATE 1 TO RESTART]", "[FLY GATE 1 TO RESTART]", ""], game);
  }
});

test("how to play again is not told of a game that was given up, nor while a track is learned", () => {
  const g = goggles();
  assert.equal(g.ask(GOES, see(30000), g.opened, menu(1, 40000), over(68500)).at(-1), "", "given up");
  const other = goggles();
  assert.equal(other.ask(GOES, see(65000), other.choose("game=Time Attack;learn=1"), ["racing_switched", [1, 0, 0, 0, 65100]], see(65200), see(68300), over(68500)).at(-1), "", "learning");
});

test("in Time Attack the first gate has its number, bright, from then on until it is flown through", () => {
  const g = goggles();
  assert.deepEqual([64000, 67999, 68000, 90000].map((ms) => numbers(g, GOES, see(ms), shows(ms))), ["no numbers", "no numbers", `${A}*`, `${A}*`]);
  assert.equal(numbers(g, GOES, see(66600), fly(70000, B), see(71400), shows(71400)), `${A}*`, "another gate was flown");
  const again = g.ask(GOES, see(66600), fly(70000, A), see(71400), calls(71400), shows(71400));
  assert.deepEqual([again.at(-2), again.at(-1)!.split(" / ")[0]], ["3", "no numbers"]);
});

test("where all gates have their numbers they keep them, and the first one is bright from then on", () => {
  for (const on of [{ numbers: 1 }, { game: "Chase the Gates" }]) {
    const g = goggles(on);
    assert.deepEqual([67999, 68000, 90000].map((ms) => numbers(g, GOES, see(ms), shows(ms))), [`${A} ${B}`, `${A}* ${B}`, `${A}* ${B}`], JSON.stringify(on));
  }
  const g = goggles({ numbers: 1 });
  assert.equal(numbers(g, GOES, see(66600), fly(70000, A), see(71400), shows(71400)), `${A} ${B}`, "they stay in the next game");
});

test("while a track is learned after a game its gates have no numbers", () => {
  const g = goggles();
  assert.equal(numbers(g, GOES, see(65000), g.choose("game=Time Attack;learn=1"), ["racing_switched", [1, 0, 0, 0, 65100]], fly(70000, A), see(71400), shows(71400)), "no numbers");
});

test("the number goes too when the menu begins the next game", () => {
  const g = goggles();
  assert.equal(numbers(g, GOES, see(70000), g.opened, menu(1, 71000), g.closed, menu(0, 72000), shows(72000)), "no numbers");
});

test("a game takes as long as was chosen, in both games: its time is told before it begins, and then it is up", () => {
  for (const game of ["Time Attack", "Chase the Gates"]) for (const time of [30, 90]) {
    const g = goggles({ game, time }), end = 5000 + time * 1000, told = (ms: number) => /\[TIME ([\d.]+)/.exec(g.ask(g.closed, GOES, see(ms), shows(ms)).at(-1)!)![1];
    assert.match(g.ask(g.opened, menu(1, 1000), shows(1000)).at(-1)!, new RegExp(`\\[TIME ${time}\\.00\\]`), "while the menu is open");
    assert.deepEqual([4000, 6000, end - 10, end].map(told), [`${time}.00`, `${time - 1}.00`, "0.01", "0.00"]);
    assert.deepEqual([end - 1, end, end + 3000].map((ms) => g.ask(GOES, see(ms), over(ms)).at(-1)), ["", "[GAME OVER]", "[FLY GATE 1 TO RESTART]"], `${game} ${time}`);
  }
});

test("without a choice of the time a game takes 60 seconds", () => assert.match(goggles().ask(GOES, shows(2000)).at(-1)!, /\[TIME 60\.00\]/));

test("another time ends the game that is flown, without a record, and the list begins anew, as with another number of laps", () => {
  const g = goggles({ time: 60 }), other = [g.choose("game=Time Attack;time=30"), ["racing_time", [30000, 83100]] as Cmd, shows(83100), calls(83100)];
  const said = g.ask(g.closed, GOES, fly(10000, A, B), see(14400), see(66600), fly(70000, A), see(71400), fly(75000, A, B, A), see(82400), ...other);
  assert.deepEqual([said.at(-2), said.at(-1), g.records()], ["no numbers / [TIME ATTACK][TIME 30.00]|[GATES 0][RECORD 2]", "3", "0 0 2 0\n"]);
});

test("a record is the game's, whatever its time", () => {
  const g = goggles({ time: 90 }, [A, B], "0 0 1 0\n");
  g.ask(GOES, fly(10000, A, B), see(14400), see(96600), g.choose("game=Time Attack;time=30"));
  assert.equal(g.records(), "0 0 2 0\n");
  g.ask(GOES, fly(10000, A, B, A), see(17400), see(36600));
  assert.equal(g.records(), "0 0 3 0\n");
});
