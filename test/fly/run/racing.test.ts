// racing.c and desk.c: the race while the gates are shown, with its switches and its saved track.
import assert from "node:assert/strict";
import { chmodSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import contract from "../../../contract.json" with { type: "json" };
import { textOf } from "../../support/files.ts";
import { Flight } from "../../support/flight.ts";
import { putSchema } from "../../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-racing-");
let f: Flight, A = 0, B = 0, C = 0;
before(() => { f = new Flight(); [A, B, C] = ["square small red above", "circle small blue above", "hexagon small purple above"].map((g) => f.marker(g)); });
after(() => rmSync(TMP, { recursive: true, force: true }));
type Cmd = [string, ...(string | number[])[]];
const DATA = "/data-dir";

/** Goggles with these switches and this track saved. */
function goggles(on: { learn?: number; race?: string; numbers?: number; debug?: number } = {}, track?: number[]) {
  const root = mkdtempSync(join(TMP, "goggles-")), config = join(root, device.paths.config), data = join(root, DATA), conf = join(config, "whoopgates.conf");
  for (const d of [config, data, join(root, device.paths.log)]) mkdirSync(d, { recursive: true });
  const set = (values: Record<string, number | string>) => Object.entries(values).map(([k, v]) => k + "=" + v + "\n").join("");
  writeFileSync(conf, set(on));
  const file = join(data, contract.store.track);
  if (track) writeFileSync(file, track.join(" ") + "\n");
  const env = { TG_ROOT: root, ...putSchema(root) };
  return { root, data, conf, ask: (...cmds: Cmd[]) => f.ask(env, ["racing", [on.debug ?? 0], data], ...cmds, ["racing_close"]).slice(1, -1),
           saved: () => textOf(file), settings: () => readFileSync(conf, "utf8") };
}
/** race: 1 for Practice, or its number of laps */
const switched = (learn: number, race: number, numbers: number): Cmd => ["racing_switched", [learn, Number(race > 0), race > 1 ? race : 0, numbers]];
const fly = (ms: number, ...markers: number[]): Cmd => ["racing_fly", [ms, ...markers]], shows = (ms: number): Cmd => ["racing_shows", [ms]], see = (ms: number): Cmd => ["racing_see", [ms]], TOLD: Cmd = ["racing_track"];

test("with everything off nothing of a race is shown", () => {
  assert.deepEqual(goggles({}, [A, B, C]).ask(switched(0, 0, 0), fly(10000, A, B), shows(15000)), ["seen", "", "no numbers / no board"]);
});

test("Gate numbers shows the saved track's, the next one marked, without a board", () => {
  const said = goggles({ numbers: 1 }, [A, B, C]).ask(switched(0, 0, 1), shows(1000), fly(10000, A), see(11400), shows(11500));
  assert.deepEqual([said[1], said[4]], [`${A}* ${B} ${C} / no board`, `${A} ${B}* ${C} / no board`]);
});

test("Race on Practice shows the board: laps over the saved track", () => {
  const said = goggles({ race: "Practice" }, [A, B, C]).ask(switched(0, 1, 0), shows(1000), fly(10000, A, B, C, A), see(20400), shows(20500));
  assert.equal(said[1], "no numbers / [LAP 1][TIME 0.00][NEXT 1]|");
  assert.match(said[4], /^no numbers \/ \[LAP 2\]\[TIME 0\.\d\d\]\[NEXT 2\]\|\[LAST 9\.00 good\]\[BEST 9\.00 good\]$/);
});

test("Learn track learns, saves the track, switches itself off, and lap 1 is on its way", () => {
  const g = goggles({ learn: 1, race: "Practice", numbers: 1 });
  const said = g.ask(switched(1, 1, 1), shows(1000), fly(10000, A, B), shows(15000), fly(16000, C, A), see(20400), shows(20500), switched(0, 1, 1));
  assert.deepEqual([said[0], said[1]], ["seen", "no numbers / [LEARNING 0]|"]);
  assert.equal(said[3], `${A} / [LEARNING 1]|`, "B is known a little after it was flown through");
  assert.match(said[6], new RegExp(`^${A} ${B}\\* ${C} / \\[LAP 1\\]\\[TIME \\d\\.\\d\\d\\]\\[NEXT 2\\]\\|$`));
  assert.equal(said[7], "seen");
  assert.equal(g.saved(), `${A} ${B} ${C}\n`);
  assert.deepEqual(g.settings(), "learn=0\nrace=Practice\nnumbers=1\n", "the other switches stay");
});

test("a track learned is saved also when Show gates is switched off right after", () => {
  const g = goggles({ learn: 1 });
  g.ask(switched(1, 0, 0), fly(10000, A, B, A), see(17400));
  assert.deepEqual([g.saved(), g.settings()], [`${A} ${B}\n`, "learn=0\n"]);
});

test("a track that cannot be saved is flown all the same, and is not learned again and again", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const g = goggles({ learn: 1, race: "Practice" });
  chmodSync(g.data, 0o555);
  try {
    const said = g.ask(switched(1, 1, 0), fly(10000, A, B, A), see(17400), shows(17500), switched(0, 1, 0), shows(18000));
    assert.match(said[3], /LAP 1.*NEXT 2/);
    assert.match(said[5], /LAP 1.*NEXT 2/);
    assert.match(readFileSync(join(g.root, device.paths.log, device.files.log), "utf8"), /the track cannot be saved: Permission denied/);
  } finally { chmodSync(g.data, 0o755); }
});

test("when Learn track cannot be switched off it is taken as off all the same, and the log says so", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const g = goggles({ learn: 1, race: "Practice" }), config = join(g.root, device.paths.config);
  chmodSync(config, 0o555);
  chmodSync(g.conf, 0o444);
  try {
    const said = g.ask(switched(1, 1, 0), fly(10000, A, B, A), see(17400), switched(0, 1, 0), ["racing_wait", [700]], see(18000), shows(18100));
    assert.equal(said[3], "seen");
    assert.match(said.at(-1)!, /LAP 1.*NEXT 2/, "nor is another track learned after the next look at the switches");
    assert.equal(g.settings(), "learn=1\nrace=Practice\n");
    const log = textOf(join(g.root, device.paths.log, device.files.log));
    assert.match(log, /Learn track cannot be switched off: Permission denied/);
    assert.match(log, /the track is learned: 2 gates/);
  } finally { chmodSync(config, 0o755); chmodSync(g.conf, 0o644); }
});

test("the switches are heard without a picture too", () => {
  const g = goggles({ race: "Practice" }, [A, B]);
  assert.deepEqual(g.ask(switched(0, 1, 0), ["racing_set", [], g.conf, "race=Off"], ["racing_switched", [0, 0, 0, 0, 1000, 1]], shows(1000)).slice(2), ["seen", "no numbers / no board"]);
});

test("Race or Gate numbers without a track needs one, and leaves Learn track to the pilot", () => {
  for (const [on, race, numbers, shown] of [[{ race: "Practice" }, 1, 0, "[NO TRACK]|"], [{ race: "3 laps" }, 3, 0, "[NO TRACK]|"], [{ numbers: 1 }, 0, 1, "no board"]] as const) {
    const g = goggles(on), before = g.settings();
    assert.deepEqual(g.ask(switched(0, race, numbers), shows(1000), TOLD), ["seen", `no numbers / ${shown}`, "needed 0"], before);
    assert.equal(g.settings(), before);
    assert.doesNotMatch(textOf(join(g.root, device.paths.log, device.files.log)), /track/, "none is no damaged one");
  }
});

test("Race on 3 laps ends with the third, on Practice it goes on; Off and on again begins anew", () => {
  const laps3 = fly(10000, A, B, A, B, A, B, A), after = 29400;
  assert.match(goggles({ race: "3 laps" }, [A, B]).ask(switched(0, 3, 0), laps3, see(after), shows(after)).at(-1)!, /^no numbers \/ \[FINISH\]\[TIME 18\.00\]\|\[LAST 6\.00/);
  assert.match(goggles({ race: "Practice" }, [A, B]).ask(switched(0, 1, 0), laps3, see(after), shows(after)).at(-1)!, /LAP 4.*NEXT 2/);
  const g = goggles({ race: "3 laps" }, [A, B]), set = (values: string): Cmd => ["racing_set", [], g.conf, values];
  assert.match(g.ask(switched(0, 3, 0), laps3, see(after), set("race=Off"), switched(0, 0, 0), set("race=3 laps"), switched(0, 3, 0), shows(after)).at(-1)!, /LAP 1.*NEXT 1/);
});

test("while a track is learned, with one, or without Race and Gate numbers none is needed", () => {
  assert.deepEqual(goggles({ race: "Practice", learn: 1 }).ask(switched(1, 1, 0), see(1000), TOLD).at(-1), "not needed 0");
  assert.deepEqual(goggles({ race: "Practice" }, [A, B]).ask(switched(0, 1, 0), TOLD).at(-1), "not needed 2");
  assert.deepEqual(goggles({ numbers: 1 }, [A, B, C]).ask(switched(0, 0, 1), TOLD).at(-1), "not needed 3");
  assert.deepEqual(goggles({}).ask(switched(0, 0, 0), TOLD).at(-1), "not needed 0");
});

test("a track just learned is told with its gates", () => {
  assert.equal(goggles({ learn: 1, race: "Practice" }).ask(switched(1, 1, 0), fly(10000, A, B, C, A), see(20400), TOLD).at(-1), "not needed 3");
});

test("Learn track switched off by hand before the lap is flown: there is no track then", () => {
  const g = goggles({ race: "Practice", learn: 1 });
  assert.deepEqual(g.ask(switched(1, 1, 0), ["racing_set", [], g.conf, "race=Practice;learn=0"], switched(0, 1, 0), shows(1000), switched(0, 1, 0)).slice(2), ["seen", "no numbers / [NO TRACK]|", "seen"]);
});

test("a damaged track is none, and the log says so", () => {
  const g = goggles({ race: "Practice" });
  writeFileSync(join(g.data, contract.store.track), "rubbish\n");
  assert.equal(g.ask(switched(0, 1, 0), TOLD).at(-1), "needed 0");
  assert.match(readFileSync(join(g.root, device.paths.log, device.files.log), "utf8"), /the saved track cannot be read/);
});

test("when the picture goes, what was just flown through still counts and the lap goes on; without a gate for 30 s it is dropped, and the first gate is next", () => {
  const g = goggles({ race: "Practice", numbers: 1 }, [A, B]);
  const said = g.ask(switched(0, 1, 1), fly(10000, A, B, A), ["racing_lost", [17050]], shows(17100), ["racing_lost", [17200]], see(47050), shows(47050), see(47051), shows(47051));
  assert.match(said[3], new RegExp(`^${A} ${B}\\* / \\[LAP 2\\]\\[TIME 0\\.\\d\\d\\]\\[NEXT 2\\]\\|\\[LAST 6\\.00 good\\]\\[BEST 6\\.00 good\\]$`));
  assert.match(said[6], /LAP 2\]\[TIME 3\d\.\d\d\]\[NEXT 2/, "nothing is told twice");
  assert.match(said[8], /LAP 2\]\[TIME 0\.00\]\[NEXT 1/);
});

test("on the last lap, once the first gate is next, it has the flags, with or without Gate numbers", () => {
  const upTo = (n: number, on: Parameters<typeof goggles>[0], race: number) => { const at = 10000 + 3000 * n; return goggles(on, [A, B]).ask(switched(0, race, on.numbers ?? 0), fly(10000, ...[A, B, A, B, A, B, A].slice(0, n)), see(at - 1600), shows(at)).at(-1)!.split(" / ")[0]; };
  const three = { race: "3 laps", numbers: 1 };
  assert.equal(upTo(6, three, 3), `${A}* ${B}, flags`);
  assert.equal(upTo(6, { race: "3 laps" }, 3), "no numbers, flags");
  assert.equal(upTo(5, three, 3), `${A} ${B}*`, "the last lap, its other gates first");
  assert.equal(upTo(4, three, 3), `${A}* ${B}`, "not the last lap");
  assert.equal(upTo(7, three, 3), `${A}* ${B}`, "the race is over");
  assert.equal(upTo(6, { race: "Practice", numbers: 1 }, 1), `${A}* ${B}`);
});

test("the flags are there too when it is not known whether the last gate was flown", () => {
  const near: Cmd = ["racing_near", [25000, B, 610]];
  assert.match(goggles({ race: "3 laps" }, [A, B]).ask(switched(0, 3, 0), fly(10000, A, B, A, B, A), see(23500), near, see(26000), shows(26100)).at(-1)!, /^no numbers, flags/);
});

test("a picture lost for a moment on the way to a gate does not count the gate twice", () => {
  const near = (ms: number, from: number, to: number): Cmd => ["racing_near", [ms, A, 0, from, to]];
  const said = goggles({ race: "3 laps" }, [A, B]).ask(switched(0, 3, 0), fly(10000, A, B, A, B, A, B), see(27500), near(28000, 2700, 1300), ["racing_lost", [28720]], shows(28730), near(28750, 1200, 700), see(29400), shows(29500));
  for (const at of [5, 8]) assert.match(said[at], /\[FINISH\]/, String(at));
});

test("nor when it was not known at first that the finish was flown through", () => {
  const near = (ms: number, from: number, to: number): Cmd => ["racing_near", [ms, A, 0, from, to]];
  const g = goggles({ race: "3 laps" }, [A, B]);
  const said = g.ask(switched(0, 3, 0), fly(10000, A, B, A, B, A, B), see(27500), near(28000, 1400, 1300), ["racing_lost", [28720]], shows(28730), near(28750, 1200, 700), see(29400), shows(29500), fly(31000, A), see(32400), shows(32500));
  assert.match(readFileSync(join(g.root, device.paths.log, device.files.log), "utf8"), /near its gate: not known/);
  assert.deepEqual([said[5], said[8]].map((s) => /\[FINISH\]\[TIME [\d.]+\]/.exec(s)?.[0]), Array(2).fill(/\[FINISH\]\[TIME [\d.]+\]/.exec(said[5])![0]));
  assert.match(said.at(-1)!, /LAP 1.*NEXT 2/, "flown again after that it begins a race");
});

test("a picture lost for a moment on the way to the first gate leaves it the first of the track", () => {
  const near = (ms: number, from: number, to: number): Cmd => ["racing_near", [ms, A, 0, from, to]], g = goggles({ learn: 1 });
  g.ask(switched(1, 0, 0), near(10000, 2700, 1300), ["racing_lost", [10720]], near(10750, 1200, 700), see(11400), fly(13000, B, C, A), see(20400));
  assert.equal(g.saved(), `${A} ${B} ${C}\n`);
});

test("when the picture goes while learning, learning begins anew and the saved track stays", () => {
  const g = goggles({ learn: 1 }, [C, A]);
  const said = g.ask(switched(1, 0, 0), ["racing_near", [10000, A]], ["racing_lost", [10650]], shows(10660), fly(12000, A), see(13400), shows(13500));
  assert.deepEqual([said[3], said.at(-1)], ["no numbers / [LEARNING 0]|", "no numbers / [LEARNING 1]|"]);
  assert.equal(g.saved(), `${C} ${A}\n`);
});

test("with Learn track alone the board tells how far it is, and nothing after", () => {
  const said = goggles({ learn: 1 }).ask(switched(1, 0, 0), shows(1000), fly(10000, A, B, A), see(17400), shows(17500));
  assert.deepEqual([said[1], said.at(-1)], ["no numbers / [LEARNING 0]|", "no numbers / no board"]);
});

test("after a track was learned Race off and on asks for none, and another can be learned", () => {
  const g = goggles({ learn: 1, race: "Practice" }), set = (values: string): Cmd => ["racing_set", [], g.conf, values];
  const said = g.ask(switched(1, 1, 0), fly(10000, A, B, A), see(17400), switched(0, 1, 0), set("race=Off;learn=0"), switched(0, 0, 0), set("race=Practice;learn=0"), switched(0, 1, 0),
                     set("race=Practice;learn=1"), switched(1, 1, 0), fly(30000, B, C, B), see(37400), switched(0, 1, 0));
  assert.deepEqual(said.filter((s) => /seen/.test(s)), Array(6).fill("seen"));
  assert.equal(g.saved(), `${B} ${C}\n`);
});

test("Learn track on and off again: the old track stays, its lap does not", () => {
  const g = goggles({ race: "Practice" }, [A, B]), set = (values: string): Cmd => ["racing_set", [], g.conf, values];
  const said = g.ask(switched(0, 1, 0), fly(10000, A), see(11400), set("race=Practice;learn=1"), switched(1, 1, 0), set("race=Practice;learn=0"), switched(0, 1, 0), shows(20000));
  assert.equal(said.at(-1), "no numbers / [LAP 1][TIME 0.00][NEXT 1]|");
  assert.equal(g.saved(), `${A} ${B}\n`);
});

test("when Learn track cannot be switched off, the track learned stays all the same", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const g = goggles({ learn: 1, race: "Practice" }), config = join(g.conf, "..");
  chmodSync(config, 0o555);
  try {
    const said = g.ask(switched(1, 1, 0), fly(10000, A, B, A), see(17400), switched(0, 1, 0), fly(30000, B, C, B), see(37400), shows(37500));
    assert.doesNotMatch(said.at(-1)!, /LEARNING/);
    assert.deepEqual([g.saved(), g.settings()], [`${A} ${B}\n`, "learn=1\nrace=Practice\n"]);
  } finally { chmodSync(config, 0o755); }
});

/** What the log says of the markers. */
const markers = (root: string) => textOf(join(root, device.paths.log, device.files.log)).split("\n").flatMap((l) => / (AprilTag .*)/.exec(l)?.[1] ?? []);

test("ten sights are one line of the log, not one and an empty one", () => {
  const g = goggles({ debug: 1 });
  g.ask(switched(0, 0, 0), ["racing_near", [10000, A, 610, 1500, 1140]], see(11000));
  const rows = markers(g.root).slice(1);
  assert.equal(rows.length, 1);
  assert.equal(rows[0].split(" mm: ")[1].split(", ").length, 10);
});

test("sights with numbers too long for a line are cut off, not written past its room", () => {
  const g = goggles({ debug: 1 });
  assert.equal(g.ask(switched(0, 0, 0), ["racing_near", [10000, A, 1e60, 1700, 1300]], ["racing_near", [10220, A, 610, 1300, 1220]], see(11000), shows(11000)).at(-1), "no numbers / no board");
  const rows = markers(g.root).slice(1);
  assert.ok(rows.length >= 1 && rows.every((r) => r.length < 460), rows.map((r) => r.length).join());
});

test("when the flight begins anew, what was seen before it is not told of", () => {
  const g = goggles();
  g.ask(switched(0, 0, 0), ["racing_near", [10000, A]], ["racing_begin"], see(12000));
  assert.deepEqual(markers(g.root), []);
});

test("a track just learned is not learned again while the switches cannot be read yet", () => {
  const g = goggles({ learn: 1, race: "Practice" });
  const said = f.ask({ TG_ROOT: g.root, TG_CURRENT_DIR: "/current", SEARCH_HOLDS: "60" }, ["racing", [0], g.data], switched(1, 1, 0), fly(10000, A, B, A), ...Array.from({ length: 60 }, (_, i): Cmd[] => [see(17400 + i), ["racing_wait", [3]]]).flat(), switched(0, 1, 0), shows(18000), ["racing_close"]);
  assert.match(said.at(-2)!, /LAP 1.*NEXT 2/);
});

test("with Debug log the log says where the drone was seen last, for a gate it was not told to fly through", () => {
  const said = (debug: number, ...cmds: Cmd[]) => {
    const g = goggles({ debug });
    g.ask(switched(0, 0, 0), ...cmds);
    return readFileSync(join(g.root, device.paths.log, device.files.log), "utf8").split("\n").flatMap((l) => / (AprilTag .*)/.exec(l)?.[1] ?? []);
  };
  const beside: Cmd[] = [["racing_near", [10000, A, 610]], see(11000)], not = `AprilTag ${A} out of view near its gate: not known`;
  const [told, ...rows] = said(1, ...beside);
  assert.equal(told, not);
  const sights = rows.flatMap((r) => r.replace(`AprilTag ${A} was seen, ms before and mm: `, "").split(", "));
  const before = sights.map((s) => Number(s.split(" ")[0]));
  assert.ok(before[0] === 0 && before.every((ms, i) => !i || ms > before[i - 1]), `${before}`);
  assert.deepEqual(sights, Array.from({ length: 26 }, (_, i) => `${i * 20} -610 -460 ${-1400 - i * 40}`), "all that say how it flew");
  assert.deepEqual(said(0, ...beside), [not]);
  assert.equal(said(1, fly(10000, A), see(11400)).length, 1, "nothing more of a gate flown through");
});

test("a flight that begins anew forgets what was seen, not the race", () => {
  const said = goggles({ race: "Practice" }, [A, B]).ask(switched(0, 1, 0), fly(10000, A, B), ["racing_begin"], see(14400), shows(14500));
  assert.match(said.at(-1)!, /LAP 1.*NEXT 2/);
});

test("without memory or a thread for it there is no race", () => {
  const g = goggles();
  for (const env of [{ FAULT_ALLOC: "1" }, { FAULT_THREAD: "1" }]) assert.equal(f.ask({ TG_ROOT: g.root, ...env }, ["racing", [], g.data])[0], "-1", JSON.stringify(env));
});
