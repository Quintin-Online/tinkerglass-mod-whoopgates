// fly.c: the program behind Show gates, on a fake goggles tree: a picture with a marker in, a gate over it out.
import assert from "node:assert/strict";
import { existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { getPriority } from "node:os";
import { dirname, join } from "node:path";
import { setTimeout as sleep } from "node:timers/promises";
import device from "../../../contract/device.json" with { type: "json" };
import { linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";
import contract from "../contract.json" with { type: "json" };
import { putVideo } from "./support/display.ts";
import { contentOf, textOf } from "./support/files.ts";
import { Flight } from "./support/flight.ts";
import { allOff, analogOn, Goggles, popupAt, until } from "./support/goggles.ts";
import { room } from "./support/room.ts";
import { buildDisplay, buildProgram, putAr, putBoot, putSchema, putSetting } from "./support/unit.ts";

const { after, afterEach, before, test } = linuxC;
const TMP = tmpDir("whoopgates-fly-");
let bin = "", display = "", picture = Buffer.alloc(0), distant = picture;         // distant: its marker is 14 pixels wide
const FOV = 117.6, FOCAL = 1080 / (FOV * Math.PI / 180 / 2 / Math.hypot(0.5 * 4 / 3, 0.5));
before(() => {
  bin = buildProgram("fly");
  display = buildDisplay();
  const file = join(TMP, "picture");
  const flight = new Flight();
  flight.ask(["marker_picture", [flight.marker("circle medium green right"), FOV, 1, 0, 0, 2000], file]);
  picture = readFileSync(file);
  flight.ask(["marker_picture", [flight.marker("circle medium green right"), FOV, 0, 0, 0, FOCAL * contract.gate.marker_mm / 14], file]);
  distant = readFileSync(file);
});
afterEach(allOff);
after(() => rmSync(TMP, { recursive: true, force: true }));

/** clock: the time that passes for the program's waits, ms, instead of the real one (faults.c). */
interface Setup { clock?: number; lens?: string; memory?: Buffer | null; pane?: boolean; env?: Record<string, string>; ui?: number | null; debug?: boolean; before?: (run: string) => void }
/** No wait of the program takes long. */
const NO_WAIT = 1e9;
const lensOf = (name: string) => `${name} 1440 1080 ${FOCAL} ${FOCAL} 720 540 0 0\n`, LENS = lensOf(contract.store.lens_digital);
function fly(o: Setup = {}, args = ["toggle"], from?: Goggles) {
  const root = from?.root ?? mkdtempSync(join(TMP, "goggles-")), data = join(root, "data-dir"), run = join(root, "run-dir"), clock = join(root, "clock");
  if (o.clock !== undefined) writeFileSync(clock, String(o.clock));
  if (!from) {
    for (const d of [data, run]) mkdirSync(d);
    if (o.lens !== "") writeFileSync(join(data, contract.store.lens), o.lens ?? LENS);
    putVideo(root, { ui: o.ui === undefined ? 2 : o.ui }, o.memory === null ? undefined : o.memory ?? picture);
    putCores(root, 1);
    putAr(root);
    putBoot(root, "one");
    if (o.debug !== undefined) putSetting(root, "debug", o.debug ? "1" : "0");
    o.before?.(run);
  }
  const g = new Goggles(bin, TMP, { TG_DATA_DIR: data, TG_RUN_DIR: run, WG_PANE: join(root, "pane"), HAL_CALLS: join(root, "calls"), LD_LIBRARY_PATH: o.pane === false ? "/nowhere" : display, ...o.clock === undefined ? {} : { CLOCK: clock }, ...o.env }, args, root);
  let passed = o.clock ?? 0;
  /** So long passes for the program, which then waits on. */
  const pass = async (ms: number) => { writeFileSync(clock, String(passed += ms)); await until("the program's next wait", () => Number(textOf(clock + ".waited")) > passed); };
  return { g, clock, pass, pane: join(root, "pane"), calls: () => textOf(join(root, "calls")).split("\n"), ar: () => textOf(join(root, "props/dji.arhome_service")), status: () => textOf(join(run, contract.fly.status)), state: join(run, contract.fly.state),
           log: () => textOf(join(root, device.paths.log, device.files.log)) };
}
/** The cores' time so far: a hundred ticks a turn, 30 of them idle. */
const putCores = (root: string, turn: number) => {
  mkdirSync(join(root, "proc"), { recursive: true });
  writeFileSync(join(root, "proc/stat"), `cpu ${50 * turn} 0 ${20 * turn} ${25 * turn} ${5 * turn} 0 0 0\n`);
};
/** How many solid green pixels the overlay has, left and right of the marker. */
function green(pane: string) {
  const px = contentOf(pane), n = [0, 0];
  if (!px) return null;
  for (let i = 0; i < px.length; i += 4) if (px[i + 3] > 240 && px[i + 1] > px[i] + 60 && px[i + 1] > px[i + 2] + 60) n[i / 4 % 1920 < 960 ? 0 : 1]++;
  return n;
}

test("a marker in the picture brings its gate, on its side", async () => {
  const p = fly();
  const [left, right] = await until("the gate", () => { const n = green(p.pane); return n && n[1] > 500 && n; });
  assert.ok(left === 0 && right > 500, `${left} ${right}`);
  assert.match(p.status(), /pid=\d+[\s\S]*tone=green\nvalue=On\n/);
});

/** Where the overlay was asked to, in turn. */
const placed = (calls: string[]) => calls.filter((c) => c.startsWith("place ")).map((c) => Number(c.slice(6)));

/** What the log says of places, in turn. */
const told = (log: string) => [...log.matchAll(/DJI's menus at place ([12]|-1 \(dropped by the display\)): the gates go to place (\d)|the overlay is at place (\d)/g)].map((m) => m[3] ? `at ${m[3]}` : `menus ${m[1]}, gates to ${m[2]}`);

test("the gates never take the place of DJI's menus, or the display drops one of the two", async () => {
  // switched off and on again, 2026-12-11: DJI's AR service had moved the menus from 2 to 1
  for (const [ui, place] of [[2, 1], [1, 2], [-1, 2]]) {
    const p = fly({ ui });
    await until("the gate", () => green(p.pane));
    assert.deepEqual(placed(p.calls()), [place], `menus at ${ui}`);
    assert.deepEqual(told(p.log()), [`menus ${ui}${ui < 0 ? " (dropped by the display)" : ""}, gates to ${place}`, `at ${place}`]);
  }
});

test("while DJI's menus are off the gates are in the first place, and nothing is said of the menus", async () => {
  const p = fly({ ui: null });
  await until("the gate", () => green(p.pane));
  assert.deepEqual([placed(p.calls()), told(p.log())], [[1], ["at 1"]]);
});

test("when DJI's menus move, the gates make room, also without a picture", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  putVideo(p.g.root, { ui: 1 });
  await until("the gates above the menus", () => placed(p.calls()).join() === "1,2");
  putVideo(p.g.root, { ui: 2, on: false });
  await until("the gates below them again", () => placed(p.calls()).join() === "1,2,1");
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.deepEqual(told(p.log()), ["menus 2, gates to 1", "at 1", "menus 1, gates to 2", "at 2", "menus 2, gates to 1", "at 1"], "once a change, not once a look");
});

test("a place the display refuses is asked for again, and said once", async () => {
  const p = fly({ env: { HAL_NOT_AT: "2" } });
  await until("the gate", () => green(p.pane));
  putVideo(p.g.root, { ui: 1 });
  await until("another try", () => placed(p.calls()).length > 3);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.equal(p.log().match(/ E whoopgates.*cannot be at place 2: -7/g)?.length, 1);
});

test("a gate whose AprilTag goes out of view near it is told in the log", async () => {
  const file = join(TMP, "close"), flight = new Flight(), number = flight.marker("circle medium green right");
  flight.ask(["marker_picture", [number, FOV, 0, 0, 0, 1000], file]);
  const p = fly({ memory: readFileSync(file) });
  await until("the gate", () => green(p.pane));
  putVideo(p.g.root, {}, Buffer.alloc(1440 * 1080, 110));
  await until("what the log says", () => p.log().includes(`AprilTag ${number} out of view near its gate: not known`));
});

test("a picture of another size begins anew: what was seen before is not told of", async () => {
  const flight = new Flight(), [above, below] = ["circle small green above", "circle small green below"].map((g) => flight.marker(g));
  /** Markers side by side, each in its half of the picture. */
  const both = (name: string, left: boolean) => {
    const [a, b] = [[above, -25], [below, 25]].map(([number, across], i) => { const file = join(TMP, name + i); flight.ask(["marker_picture", [number, FOV, 0, across, 0, 1200], file]); return readFileSync(file); });
    return Buffer.from(b.map((v, i) => left && i % 1440 < 720 ? a[i] : v));
  };
  const p = fly({ memory: both("two", true) });
  await until("both gates", () => { const n = green(p.pane); return n && n[0] > 200 && n[1] > 200; });
  // in another place in memory: until the display tells of the new size, the picture before is still there
  const other = { panel: [1600, 1200] as [number, number], address: 0x25a00000 };
  putVideo(p.g.root, other, both("one", false));
  await until("the picture on the other panel", () => p.log().includes("on a panel of 1600 x 1200"));
  await until("its gate", () => /the overlay shows: 1600 x 1200/.test(p.log()));
  putVideo(p.g.root, other, Buffer.alloc(1440 * 1080, 110));
  await until("the second marker told", () => p.log().includes(`AprilTag ${below} out of view`));
  assert.doesNotMatch(p.log(), new RegExp(`AprilTag (?!${below} )\\d+ out of view`));
});

/** How many pixels of a part of the overlay are drawn on, and how many of them white. */
function drawn(pane: string, [x0, y0, x1, y1]: number[]) {
  const px = contentOf(pane);
  if (!px) return null;
  let n = 0, white = 0;
  for (let y = y0; y < y1; y++) for (let x = x0; x < x1; x++) { const at = 4 * (y * 1920 + x); if (px[at + 3]) { n++; white += Number(px[at] === 255 && px[at + 1] === 255 && px[at + 2] === 255); } }
  return { n, white };
}
const LEFT_BAR = [0, 0, 240, 1080], RIGHT_BAR = [1680, 0, 1920, 1080], VIDEO = [240, 0, 1680, 1080];
/** The switches of a race, and the track that is saved. */
function racing(on: Record<string, number | string>, track: number[] = []): Setup {
  return { env: { TG_CURRENT_DIR: "/current" }, before: (run) => {
    const root = dirname(run);
    putSchema(root);
    mkdirSync(join(root, device.paths.config), { recursive: true });
    writeFileSync(conf(root), Object.entries(on).map(([k, v]) => `${k}=${v}\n`).join(""));
    if (track.length) writeFileSync(join(root, "data-dir", contract.store.track), track.join(" ") + "\n");
  } };
}
const conf = (root: string) => join(root, device.paths.config, "whoopgates.conf");

test("a race shows the times beside the picture, also without a gate, and takes them away again", async () => {
  const p = fly({ ...racing({ game: "Practice" }, [7, 307]), memory: Buffer.alloc(1440 * 1080, 110) });
  await until("the times", () => (drawn(p.pane, LEFT_BAR)?.white ?? 0) > 300);
  assert.deepEqual([drawn(p.pane, VIDEO)!.n, drawn(p.pane, RIGHT_BAR)!.n], [0, 0], "none before the first lap, and nothing over the picture");
  writeFileSync(conf(p.g.root), "game=Off\n");
  await until("them gone", () => drawn(p.pane, LEFT_BAR)!.n === 0);
  writeFileSync(conf(p.g.root), "game=Race\nlaps=3\n");
  await until("them back", () => drawn(p.pane, LEFT_BAR)!.n > 0);
  putVideo(p.g.root, { on: false });
  await until("them gone with the picture", () => drawn(p.pane, LEFT_BAR)!.n === 0);
});

test("Time Attack calls out 3 in the middle of the picture once the menu is closed, with its time beside it", async () => {
  const setup = racing({ game: "Time Attack" }, [7, 307]);
  const p = fly({ ...setup, memory: Buffer.alloc(1440 * 1080, 110), before: (run) => { setup.before!(run); consoleOpen(run); } });
  await until("the time", () => (drawn(p.pane, LEFT_BAR)?.white ?? 0) > 300);
  assert.equal(drawn(p.pane, VIDEO)!.n, 0, "the menu is open");
  rmSync(popup(p));
  await until("the countdown", () => drawn(p.pane, [900, 480, 1020, 600])!.white > 1000);
});

test("Gate numbers puts a gate's number over the picture, only when it is on", async () => {
  const number = new Flight().marker("circle medium green right");
  const p = fly(racing({ numbers: 1 }, [number]));
  await until("the number", () => (drawn(p.pane, VIDEO)?.white ?? 0) > 100);
  assert.equal(drawn(p.pane, LEFT_BAR)!.n, 0);
  writeFileSync(conf(p.g.root), "numbers=0\n");
  await until("the gate alone", () => drawn(p.pane, VIDEO)!.white === 0 && green(p.pane)![1] > 500);
});

/** What Home and the mod's page say. */
const said = (status: string) => ["tone", "value", "detail"].map((k) => new RegExp(`^${k}=(.*)$`, "m").exec(status)?.[1]);

test("Gate numbers without a track: the status says what to do; a game learns it, and the status says how", async () => {
  const p = fly(racing({ numbers: 1 }));
  await until("the status", () => said(p.status())[1] === "No track yet");
  assert.deepEqual(said(p.status()), ["amber", "No track yet", "Switch Learn track on and fly the track once"]);
  assert.equal(readFileSync(conf(p.g.root), "utf8"), "numbers=1\n");
  writeFileSync(conf(p.g.root), "game=Practice\n");
  await until("the status again", () => said(p.status())[1] === "Learning the track");
  assert.deepEqual(said(p.status()), ["green", "Learning the track", "Fly through all gates once, then through the first one again"]);
  await until("the words over the picture and the box beside it", () => (drawn(p.pane, VIDEO)?.white ?? 0) > 1000 && drawn(p.pane, LEFT_BAR)!.white > 100);
});

test("with a track the status says how many gates it has", async () => {
  for (const [track, detail] of [[[7, 307, 823], "Track with 3 gates"], [[7], "Track with 1 gate"]] as const) {
    const p = fly(racing({}, [...track]));
    await until("the status", () => said(p.status())[1] === "On");
    assert.deepEqual(said(p.status()), ["green", "On", detail]);
  }
});

test("a race is told that the picture is gone", async () => {
  const file = join(TMP, "near"), flight = new Flight(), number = flight.marker("circle medium green right");
  flight.ask(["marker_picture", [number, FOV, 0, 0, 0, 1000], file]);
  const p = fly({ memory: readFileSync(file) });
  await until("the gate", () => green(p.pane));
  putVideo(p.g.root, { on: false });
  await until("what the log says", () => p.log().includes(`AprilTag ${number} out of view near its gate`));
});

test("without memory for the race the gates are not shown, and Home says why", async () => {
  const without = async (n: number) => {
    const p = fly({ env: { FAULT_ALLOC: n + "+" }, before: (run) => putVideo(dirname(run), { on: false }) });
    assert.equal(await p.g.ended(), 1, `without the ${n}th`);
    assert.doesNotMatch(p.log(), /the gates are shown with/);
    return p.status().includes("Not enough memory") || without(n + 1);
  };
  assert.ok(await without(1));
});

/** What the log says of the searches at each size: how many there were, and how many found a tag. */
function searches(log: string) {
  const [found, of, foundHalf, ofHalf] = / searches at full size: .*, tags in (\d+) of (\d+), rows .*; at half: .*, tags in (\d+) of (\d+)\n/.exec(log)!.slice(1).map(Number);
  return { full: { found, of }, half: { found: foundHalf, of: ofHalf } };
}

/** Searches as slow as on the goggles, so that each is counted before the next is done, and what waits for ten more of them. */
function slowSearches(name: string) {
  const file = join(TMP, name), begun = () => textOf(file).split("\n").length - 1;
  return { env: { SEARCHED: file, SEARCH_TAKES: "40" }, ten: async () => { const before = begun(); await until("ten searches", () => begun() >= before + 10); } };
}

test("it says in the log how long everything takes", async () => {
  const p = fly({ debug: true });
  await until("the gate", () => green(p.pane));
  putCores(p.g.root, 2);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.match(p.log(), / with a gate: [\d.]+ pictures\/s of [\d.]+ ms, [\d.]+ of work, (?:[\d.]+ waiting for a core, )?\d+ longer than 17 ms/);
  const work = Object.fromEntries([.../with a gate, ms of work: (.*?);/.exec(p.log())![1].matchAll(/([a-z ]+) ([\d.]+)/g)].map((m) => [m[1].trim(), Number(m[2])]));
  for (const part of ["copy in", "read", "hold", "wipe", "tubes", "copy out", "push"]) assert.ok(["copy in", "wipe"].includes(part) ? work[part] >= 0 : work[part] > 0, `${part}: ${JSON.stringify(work)}`);
  assert.match(p.log(), /real-time threads, ms\/s: .*; may use \d+ of \d+ cores/);
  assert.match(p.log(), /pictures\/s.*AprilTags read (?!0 of)\d+ of \d+.*look [\d.]+.*track [\d.]+.*draw [\d.]+.*show [\d.]+.*; cores idle 30 %/);
  const { full, half } = searches(p.log());
  assert.ok(full.found + half.found > 0, "the gate came from a search");
  assert.match(p.log(), /, rows of two pictures in 0, of these with tags 0; at half: /);
});

test("unless the setting Debug log is on, the log has no line of its own for the pictures with a gate", async () => {
  for (const debug of [undefined, false]) {
    const p = fly({ debug });
    await until("the gate", () => green(p.pane));
    p.g.stop();
    assert.equal(await p.g.ended(), 0);
    assert.match(p.log(), /pictures\/s, 1 gates/);
    assert.doesNotMatch(p.log(), /with a gate|real-time threads/);
  }
});

test("without a marker nothing is drawn", async () => {
  const slow = slowSearches("searched-grey"), p = fly({ debug: true, memory: Buffer.alloc(1440 * 1080, 110), env: slow.env });
  await until("its status", () => p.status().includes("value=On"));
  await slow.ten();
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  const { full, half } = searches(p.log());
  assert.ok(full.of > 0 && half.of > 0 && full.found + half.found === 0, p.log());
  assert.ok(!p.calls().includes("display_push_frame"));
  assert.doesNotMatch(p.log(), /with a gate/);
});

test("a picture whose memory cannot be read brings no gates, and the switch still ends it", async () => {
  const p = fly({ env: { FAULT_MMAP: "1" } });
  await until("its status", () => p.status().includes("value=On"));
  await sleep(300);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.ok(!p.calls().includes("display_push_frame"));
  assert.deepEqual(searches(p.log()), { full: { found: 0, of: 0 }, half: { found: 0, of: 0 } });
});

test("the search does not wait for all that other programs do", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  const pid = /pid=(\d+)/.exec(p.status())![1], nice = readdirSync(`/proc/${pid}/task`).map((t) => Number(readFileSync(`/proc/${pid}/task/${t}/stat`, "utf8").split(") ")[1].split(" ")[16]));   // proc(5): the 19th field
  assert.deepEqual(nice, [getPriority(), getPriority(), getPriority()], "as the program that started it: the first thread, the search and the race's work with the storage");
});

test("following the gates comes before the goggles' other programs, the search does not", async () => {
  const file = join(TMP, "priority"), p = fly({ env: { PRIORITY: file } });
  await until("the gate", () => green(p.pane));
  assert.equal(readFileSync(file, "utf8"), "thread 0 0 0 first\nthread 0 0 0 first\nreal time 1 0 1 first\n", "asked for once, for the first thread alone, after the search has begun, and as the least of the real-time ones");
  assert.match(p.log(), /following the gates comes first/);
  assert.doesNotMatch(p.log(), /waits its turn/);
});

test("when it may not run in real time it asks to come before most", async () => {
  const file = join(TMP, "nice"), p = fly({ env: { PRIORITY: file, NO_REAL_TIME: "1" } });
  await until("the gate", () => green(p.pane));
  assert.equal(readFileSync(file, "utf8"), "thread 0 0 0 first\nthread 0 0 0 first\nnice 1 0 -10 first\n");
  assert.match(p.log(), /following the gates is not real-time: Operation not permitted/);
  assert.doesNotMatch(p.log(), /comes first|waits its turn/);
});

test("it rests after every picture, so that it never keeps a core to itself", async () => {
  const slept = join(TMP, "slept"), p = fly({ env: { SLEPT: slept } }), pushes = () => p.calls().filter((c) => c === "display_push_frame").length;
  await until("some pictures", () => pushes() > 20);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  const rests = readFileSync(slept, "utf8").split("\n").filter((ms) => ms === "1").length;
  assert.ok(rests >= pushes(), `${rests} rests, ${pushes()} pictures`);
});

test("the whole picture is searched at half its size, and every third time at its full one, from the first on", async () => {
  const searched = join(TMP, "searched"), p = fly({ env: { SEARCHED: searched } }), widths = () => textOf(searched).split("\n").slice(0, -1).map(Number);
  await until("seven searches", () => widths().length >= 7);
  assert.deepEqual(widths().slice(0, 7), [1440, 720, 720, 1440, 720, 720, 1440]);
});

test("the log tells the searches at full size, which alone find a marker far away, from those at half", async () => {
  const slow = slowSearches("searched-distant"), p = fly({ memory: distant, env: slow.env });
  await until("the gate, from a search at full size", () => p.calls().includes("display_push_frame"));
  await slow.ten();
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  const { full, half } = searches(p.log());
  assert.ok(full.found > 0 && half.of > 0 && half.found === 0, p.log());
});

test("it does not wait for a search that is busy with its answer", async () => {
  const p = fly({ env: { SEARCH_HOLDS: "300" } });
  await until("its status", () => p.status().includes("value=On"));
  await sleep(1000);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  const pictures = Number(/([\d.]+) pictures\/s/.exec(p.log())![1]);
  assert.ok(pictures > 30, `${pictures} pictures a second`);
});

test("when it may not come first the gates are shown all the same, and the log says so", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  assert.match(p.log(), /following the gates waits its turn: Permission denied/);
});

test("the log says how long a picture took in all, and how much of that was work", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  const [all, work] = p.log().match(/show [\d.]+, in all ([\d.]+), ([\d.]+) of work(?:;|\n)/)!.slice(1).map(Number);
  assert.ok(work > 0 && work <= all + 0.1, `${work} of ${all}`);
});

test("the switch again ends it, and the overlay with it", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  assert.ok(existsSync(p.state));
  const again = fly({}, ["toggle"], p.g);
  assert.equal(await again.g.ended(), 0);
  assert.equal(await p.g.ended(), 0);
  assert.deepEqual([p.pane, p.state].map(existsSync), [false, false]);
  assert.equal(p.status(), "");
});

test("Home says why it does not start", async () => {
  for (const [o, why] of [[{ pane: false }, "The overlay cannot be shown"], [{ env: { AR_STUCK: "1" } }, "The overlay cannot be shown"],
                          [{ memory: null }, "The picture cannot be read"], [{ env: { FAULT_THREAD: "1" } }, "The picture cannot be read"], [{ env: { FAULT_FINDER: "1" } }, "The picture cannot be read"], [{ env: { FAULT_THREADS: "1" } }, "The picture cannot be read"]] as [Setup, string][]) {
    const p = fly({ clock: NO_WAIT, ...o });
    assert.equal(await p.g.ended(), 1, why);
    assert.ok(p.status().includes(`value=${why}\n`) && !p.status().includes("pid="), `${why}: ${p.status()}`);
    assert.ok(!existsSync(p.state));
    assert.equal(p.ar(), "1", why);
  }
});

test("without a calibrated lens it says so over the picture, with DJI's AR service back, and shows no gates", async () => {
  for (const [lens, why] of [["", "Calibrate the lens first"], ["1440 1080 860 850 730 530 0 0\n", "Calibrate the lens first"], [`${contract.store.lens_digital} rubbish\n`, "Calibrate the lens again"]]) {
    const p = fly({ lens, clock: NO_WAIT });
    await p.g.shows(why);
    assert.equal(p.ar(), "1", why);
    assert.ok(p.status().includes(`value=${why}\n`) && !p.status().includes("pid="), p.status());
    p.g.press("OK");
    assert.equal(await p.g.ended(), 1);
    assert.deepEqual([p.pane, p.state].map(existsSync), [false, false]);
    // one that is not calibrated yet is no fault, one that cannot be read is
    assert.match(p.log(), new RegExp(` ${why.endsWith("first") ? "I" : "E"} whoopgates\\[\\d+\\] gates are not shown: ${why}\\n`));
  }
});

test("while the Analog FPV mod runs the gates are shown with the analog lens, and only with that", async () => {
  const { lens, lens_analog, lens_digital } = contract.store, p = fly();
  await until("the gate", () => (green(p.pane)?.[1] ?? 0) > 500);
  await p.g.off();
  const used = () => [...p.log().matchAll(/ I whoopgates\[\d+\] the gates are shown with the (.*) lens\n/g)].map((m) => m[1]);
  assert.deepEqual(used(), ["digital"]);
  const stop = await analogOn(p.g.root), again = (has: string) => { rmSync(p.pane, { force: true }); writeFileSync(join(p.g.root, "data-dir", lens), has); return fly({ clock: NO_WAIT }, ["toggle"], p.g); };
  try {
    const none = again(lensOf(lens_digital));
    await none.g.shows("Calibrate the lens first");
    none.g.press("OK");
    assert.equal(await none.g.ended(), 1);
    const its = again(lensOf(lens_analog));
    await until("the gate", () => (green(its.pane)?.[1] ?? 0) > 500);
    assert.deepEqual(used(), ["digital", "analog"], "and none while there was no lens");
  } finally { await stop(); }
});

/** The console, or an app it has started, is open. */
const popup = (p: { g: Goggles }) => join(p.g.root, device.paths.run, device.files.popup);
const consoleOpen = (run: string) => { const at = join(run, "..", device.paths.run, device.files.popup); mkdirSync(dirname(at), { recursive: true }); writeFileSync(at, "a frame"); };

test("it says so only when the console is closed and has started no app", async () => {
  const p = fly({ lens: "", clock: 0, before: consoleOpen });
  await until("its status", () => p.status().includes("Calibrate the lens first"));
  await p.pass(2500);
  assert.equal(p.g.screen(), "", "the console is open");
  rmSync(popup(p));
  await p.pass(500);
  writeFileSync(popup(p), "a frame");
  await p.pass(2500);
  assert.equal(p.g.screen(), "", "an app is open");
  rmSync(popup(p));
  writeFileSync(p.clock, String(NO_WAIT));
  await p.g.shows("Calibrate the lens first");
});

test("it says nothing when the lens was calibrated meanwhile", async () => {
  const p = fly({ lens: "", clock: NO_WAIT, before: consoleOpen });
  await until("its status", () => p.status().includes("Calibrate the lens first"));
  writeFileSync(join(p.g.root, "data-dir", contract.store.lens), LENS);
  rmSync(popup(p));
  assert.equal(await p.g.ended(), 1);
  assert.equal(p.g.screen(), "");
  assert.ok(!existsSync(p.state));
});

test("when it cannot say so over the picture, Home and the log do", async () => {
  const p = fly({ lens: "", clock: NO_WAIT, env: { TG_UI_FONTS: "/nowhere" } });
  assert.equal(await p.g.ended(), 1);
  assert.match(p.status(), /value=Calibrate the lens first\n/);
  assert.match(p.log(), /cannot show the message: Calibrate the lens first/);
  assert.ok(!existsSync(p.state));
});

test("the switch again ends the wait for the console", async () => {
  const p = fly({ lens: "", before: consoleOpen });
  await until("its status", () => p.status().includes("Calibrate the lens first"));
  assert.ok(existsSync(p.state));
  assert.equal(await fly({}, ["toggle"], p.g).g.ended(), 0);
  assert.equal(await p.g.ended(), 1);
  assert.equal(p.g.screen(), "");
  assert.ok(!existsSync(p.state));
});

test("without a picture it waits for one", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  putVideo(p.g.root, { on: false });
  await until("its status", () => p.status().includes("value=No picture"));
  putVideo(p.g.root, {});
  await until("its status", () => p.status().includes("value=On"));
});

/** How far to the right the solid green of the overlay is in the middle, pixels of the panel. */
function greenAt(pane: string): number {
  const px = contentOf(pane);
  let n = 0, sum = 0;
  for (let i = 0; px && i < px.length; i += 4) if (px[i + 3] > 240 && px[i + 1] > px[i] + 60 && px[i + 1] > px[i + 2] + 60) { n++; sum += i / 4 % 1920; }
  return n ? sum / n : NaN;
}

test("when the camera turns and the marker cannot be read any more, its gate goes along with the room", async () => {
  // each picture at a place of its own in memory, as the goggles have them: none is read half written
  const sees = { fov: FOV, marker: new Flight().marker("circle medium green right"), mm: 2000 }, [ahead, aside, gone] = [room(TMP, sees, 0), room(TMP, sees, 12), room(TMP, sees, 12, false)], at = (n: number) => ({ address: 0x23a00000 + n * 0x200000 });
  const reads = fly({ memory: aside });
  await until("the gate where the marker is read", () => greenAt(reads.pane) > 0);
  const there = greenAt(reads.pane);
  reads.g.stop();
  const p = fly({ memory: ahead });
  await until("the gate, followed for some pictures", () => p.calls().filter((c) => c === "display_push_frame").length > 10 && greenAt(p.pane) > 0);
  const before = greenAt(p.pane);
  assert.ok(there - before > 100, `${before} and ${there}`);
  putVideo(p.g.root, at(1), gone);
  await until("the gate there too", () => Math.abs(greenAt(p.pane) - there) < 20);
});

test("another panel mode gets another overlay, while DJI's AR service stays stopped and its library loaded", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  putVideo(p.g.root, { panel: [1600, 1200], x: 80 });
  await until("the new overlay", () => contentOf(p.pane)?.length === 1600 * 1200 * 4);
  const props = p.calls();
  assert.deepEqual(["initialize", "ar 0", "ar 1"].map((c) => props.filter((x) => x === c).length), [1, 1, 0]);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.equal(p.ar(), "1");
});

test("while a picture of another shape is shown, a video from the Album or another camera, it waits without gates; DJI's AR service stays stopped", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  putVideo(p.g.root, { w: 1920, x: 0, stride: 1920 }, Buffer.alloc(1920 * 1080, 110));
  await until("its status", () => /tone=amber\nvalue=Another picture shape\ndetail=Calibrate the lens for it, or switch the camera back\n/.test(p.status()));
  await until("no gate", () => green(p.pane)!.join() === "0,0");
  await sleep(300);
  assert.deepEqual([p.ar(), existsSync(p.state), p.calls().includes("ar 1"), p.calls().includes("display_release_plane")], ["0", true, false, false]);
  putVideo(p.g.root, {}, picture);
  await until("the gate again", () => green(p.pane)![1] > 500);
  assert.match(p.status(), /value=On\n/);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.equal(p.ar(), "1");
  const told = p.log().split("\n").map((l) => /(DJI's AR service: .*|picture .* on a panel .*|Show gates: .*)/.exec(l)?.[1].replace(/\d+ ms/, "N ms")).filter(Boolean);
  assert.deepEqual(told, ["DJI's AR service: stopped by us, in N ms", "picture 1440 x 1080 on a panel of 1920 x 1080", "Show gates: On", "picture 1920 x 1080 on a panel of 1920 x 1080", "Show gates: Another picture shape",
                          "picture 1440 x 1080 on a panel of 1920 x 1080", "Show gates: On", "DJI's AR service: started again"], "the log has each event, once");
});

test("a display that refuses the overlay does not end it", async () => {
  const p = fly({ env: { HAL_FAIL: "display_push_frame" } });
  await until("some tries", () => p.calls().filter((c) => c === "display_push_frame").length > 2);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.equal(p.ar(), "1");
  assert.match(p.log(), /the overlay is closed: 0 shown, [1-9]\d* refused/);
});

test("an AR service that a killed run left stopped is started again", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  await p.g.off();
  assert.equal(p.ar(), "0");
  const next = fly({}, ["toggle"], p.g);
  await until("the next run", () => next.log().match(/the overlay shows/g)?.length === 2);
  next.g.stop();
  assert.equal(await next.g.ended(), 0);
  assert.equal(p.ar(), "1");
});

test("after a restart of the goggles a service another mod has stopped is left to that mod, also when a run was cut off before it", async () => {
  const p = fly();
  await until("the overlay, told in the log", () => p.log().includes("the overlay shows"));
  await p.g.off();
  putBoot(p.g.root, "two");
  const next = fly({}, ["toggle"], p.g);
  await until("the next run", () => next.log().match(/the overlay shows/g)?.length === 2);
  next.g.stop();
  assert.equal(await next.g.ended(), 0);
  assert.equal(p.ar(), "0");
});

test("pictures that all come in one buffer are taken as fast as fields come", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  await sleep(1000);
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  const rate = Number(p.log().match(/([\d.]+) pictures\/s/)?.[1]);
  assert.ok(rate > 20, `${rate} pictures/s`);
});

test("the layer is given back before DJI's AR service starts", async () => {
  const p = fly();
  await until("the gate", () => green(p.pane));
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.ok(p.calls().indexOf("display_release_plane") > 0 && p.calls().indexOf("display_release_plane") < p.calls().indexOf("ar 1"));
  assert.ok(!p.calls().includes("display_close") && !p.calls().includes("mem_free"));
});

test("a crash gives DJI's AR service back too", async () => {
  for (const signal of ["SIGSEGV", "SIGABRT"] as const) {
    const p = fly();
    await until("the gate", () => green(p.pane));
    p.g.stop(signal);
    assert.notEqual(await p.g.ended(), 0);
    assert.equal(p.ar(), "1", signal);
  }
});

test("a crash ends it also when the AR service cannot be told", async () => {
  const p = fly({ env: { PROP_HANGS: "1", ALARM_SOON: "1" } });
  await until("the gate", () => green(p.pane));
  p.g.stop("SIGSEGV");
  assert.notEqual(await p.g.ended(), 0);
});

test("an AR service that a killed run left stopped is started again also when the gates cannot be shown", async () => {
  const p = fly({ lens: "", clock: NO_WAIT, before: (run) => {
    writeFileSync(join(run, contract.fly.state), "pid=999999\nboot=one\n");
    for (const [name, value] of [["dji.arhome_service", "0"], ["init.svc.dji_arhome", "stopped"]]) writeFileSync(join(run, "../props", name), value);
  } });
  await p.g.shows("Calibrate the lens first");
  p.g.press("OK");
  assert.equal(await p.g.ended(), 1);
  assert.match(p.status(), /Calibrate the lens first/);
  assert.equal(p.ar(), "1");
});

test("switched off while the AR service is still stopping, it ends at once", async () => {
  const p = fly({ env: { AR_STUCK: "1" } });
  await until("the wait", () => p.ar() === "0");
  const from = Date.now();
  p.g.stop();
  assert.equal(await p.g.ended(), 0);
  assert.ok(Date.now() - from < 1000, `${Date.now() - from} ms`);
  assert.deepEqual([p.ar(), p.status(), existsSync(p.state)], ["1", "", false]);
});

test("a switch that cannot show its state still shows the gates", async () => {
  const p = fly({ before: (run) => mkdirSync(join(run, contract.fly.state)) });
  await until("the gate", () => green(p.pane));
  assert.match(p.log(), /the switch cannot show/);
});

test("started by hand without the console's folders it does not run", async () => {
  assert.equal(await new Goggles(bin, TMP, {}, ["toggle"]).ended(), 1);
});

test("without memory it ends, and gives everything back", async () => {
  let ended = 0;
  for (let n = 1; n <= 12; n++) {
    const p = fly({ env: { FAULT_ALLOC: String(n) } });
    await until("its end or the gate", () => p.g.over() || green(p.pane));
    if (!p.g.over()) continue;
    ended++;
    assert.equal(await p.g.ended(), 1, `piece ${n}`);
    assert.match(p.status(), /tone=amber\nvalue=(The picture cannot be read|Not enough memory|The overlay cannot be shown)\n/, `piece ${n}`);
    assert.equal(readFileSync(join(p.g.root, "props/dji.arhome_service"), "utf8"), "1");
  }
  assert.ok(ended >= 6, String(ended));
});

test("a gate and its number are behind the tinkerglass menu, and there again when it is closed", async () => {
  const number = new Flight().marker("circle medium green right"), p = fly(racing({ numbers: 1 }, [number]));
  await until("the gate and its number", () => (green(p.pane)?.[1] ?? 0) > 500 && drawn(p.pane, VIDEO)!.white > 100);
  const all = drawn(p.pane, VIDEO)!.n, menu = [960, 70, 1580, 1010], [x0, y0, x1, y1] = menu;
  writeFileSync(popup(p), popupAt(x0, y0, x1 - x0, y1 - y0));
  await until("nothing over the menu", () => drawn(p.pane, menu)!.n === 0);
  const beside = drawn(p.pane, VIDEO)!.n;
  assert.ok(beside < all, `${beside} of ${all}`);
  rmSync(popup(p));
  await until("them back", () => drawn(p.pane, menu)!.n > 500);
});
