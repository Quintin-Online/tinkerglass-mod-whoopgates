// calibrate.c: the program behind Calibrate lens: the page seen all over the picture, and the lens saved.
import assert from "node:assert/strict";
import { chmodSync, existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { setTimeout as sleep } from "node:timers/promises";
import device from "../../../contract/device.json" with { type: "json" };
import { linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";
import contract from "../contract.json" with { type: "json" };
import { putVideo } from "./support/display.ts";
import { textOf } from "./support/files.ts";
import { Flight, type Lens, near, pagePose, ROUND } from "./support/flight.ts";
import { allOff, analogOn, Goggles, until } from "./support/goggles.ts";
import { buildProgram } from "./support/unit.ts";

const { after, afterEach, before, test } = linuxC;
const TMP = tmpDir("whoopgates-calibrate-");
const W = 720, H = 540, LENS: Lens = [430, 425, 365, 265, -0.03, 0.004], VIDEO = { w: W, h: H, stride: 768, panel: [1280, 720] as [number, number], x: 280, y: 90 };
let bin = "", pages: Buffer[] = [], wrong: Buffer[] = [], small: Buffer;
before(() => {
  bin = buildProgram("calibrate");
  const f = new Flight();
  const page = (p: number, lens = LENS, far = 330, file = join(TMP, `page${p}-${lens[0]}-${far}`)) => {
    f.ask(["page_picture", [W, H, ...lens, ...pagePose(LENS, [W, H], p, far, 0.35)], file]);
    return readFileSync(file);
  };
  small = page(4, LENS, 700);
  pages = ROUND.map((p) => page(p));
  // every second one through another lens
  wrong = ROUND.map((p, i) => i % 2 ? page(p, [LENS[0] * 0.7, LENS[1] * 1.3, ...LENS.slice(2)] as Lens) : pages[i]);
});
afterEach(allOff);
after(() => rmSync(TMP, { recursive: true, force: true }));

function calibrate(memory = true, env: Record<string, string> = {}) {
  const root = mkdtempSync(join(TMP, "goggles-")), data = join(root, "data-dir");
  mkdirSync(data);
  if (memory) putVideo(root, VIDEO, pages[0]);
  const g = new Goggles(bin, TMP, { TG_DATA_DIR: data, ...env }, [], root);
  return { g, data, lens: join(data, contract.store.lens) };
}
const log = (g: Goggles) => {
  const file = join(g.root, device.paths.log, device.files.log);
  return textOf(file).split("\n").slice(0, -1);
};
/** The text over the live picture, which the log has too. */
const says = (g: Goggles, text: string) => until(text, () => log(g).at(-1)?.includes(text));
/** Holds the pages up one after the other, each until it is taken, and from the first again, until the screen says that. */
async function hold(g: Goggles, which: Buffer[], end: string) {
  const taken = () => log(g).filter((l) => /taken after [1-9]\d* looks of \d+ ms/.test(l)).length;
  for (let i = 0, n = 0; !g.screen().includes(end); i++) {
    putVideo(g.root, VIDEO, which[i % which.length]);
    n = await until(`picture ${i + 1}, or ${end}`, () => g.screen().includes(end) ? n + 1 : taken() > n && taken());
  }
}

test("the page moved over the picture gives the lens, it says that it is done and what comes next, and then opens the console again", async () => {
  const { g, lens } = calibrate();
  await hold(g, pages, "Calibration is done");
  await g.shows("You can fly the gates now");
  await g.shows("Press OK to go back to tinkerglass");
  const [name, ...numbers] = readFileSync(lens, "utf8").trim().split(" "), [w, h, ...got] = numbers.map(Number);
  assert.deepEqual([name, w, h], [contract.store.lens_digital, W, H]);
  assert.match(log(g).join("\n"), / I whoopgates\[\d+\] the digital lens is saved$/m);
  near(got.slice(0, 4), LENS.slice(0, 4), 12);
  assert.deepEqual(g.asked(), []);
  g.press("OK");
  assert.equal(await g.ended(), 0);
  assert.deepEqual(g.asked(), ["core.settings\n"]);
});

test("while the Analog FPV mod runs it is the analog lens that is saved, and the digital one stays", async () => {
  const { g, lens } = calibrate(), { lens_digital, lens_analog } = contract.store, digital = `${lens_digital} 1440 1080 860 850 730 530 0 0`;
  writeFileSync(lens, `${digital}\n`);
  const stop = await analogOn(g.root);
  try { await hold(g, pages, "Calibration is done"); } finally { await stop(); }
  const [first, second, ...more] = readFileSync(lens, "utf8").split("\n"), [name, ...numbers] = second.split(" ");
  assert.deepEqual([first, name, more], [digital, lens_analog, [""]]);
  assert.match(log(g).join("\n"), / I whoopgates\[\d+\] the analog lens is saved$/m);
  near(numbers.map(Number).slice(2, 6), LENS.slice(0, 4), 12);
});

test("it says which way the nose goes: a page seen at the top left has to come right or down", async () => {
  const { g } = calibrate();
  await says(g, "Turn the nose");
  assert.match(log(g).at(-1)!, /Turn the nose (left|up)$/);
});

test("BACK goes back to the console without saving", async () => {
  const { g, lens } = calibrate();
  await says(g, "Turn the nose");
  g.press("BACK");
  assert.equal(await g.ended(), 0);
  assert.ok(!existsSync(lens));
  assert.deepEqual(g.asked(), ["core.settings\n"]);
});

test("BACK on the message that it is done goes back to the console too", async () => {
  const { g } = calibrate();
  await hold(g, pages, "Calibration is done");
  g.press("BACK");
  assert.equal(await g.ended(), 0);
  assert.deepEqual(g.asked(), ["core.settings\n"]);
});

test("holding BACK leaves the console closed, also from a message", async () => {
  for (const [which, end] of [[[], ""], [pages, "Calibration is done"], [wrong, "The pictures do not fit together"]] as [Buffer[], string][]) {
    const { g } = calibrate();
    if (end) await hold(g, which, end); else await says(g, "Turn the nose");
    g.press("EXIT");
    assert.equal(await g.ended(), 0);
    assert.deepEqual(g.asked(), []);
  }
});

test("without a picture it says so, and goes on when there is one", async () => {
  const { g } = calibrate();
  await says(g, "Turn the nose");
  putVideo(g.root, { ...VIDEO, on: false });
  await says(g, "No picture from the drone");
  putVideo(g.root, VIDEO, pages[2]);
  await says(g, "Turn the nose");
});

test("the log says of every picture taken how many looks it took, counted anew", async () => {
  const { g } = calibrate(), looks = () => [...log(g).join("\n").matchAll(/taken after (\d+) looks/g)].map((m) => Number(m[1]));
  await until("the first picture", () => looks().length === 1);
  putVideo(g.root, { ...VIDEO, on: false });
  await sleep(700);
  putVideo(g.root, VIDEO, pages[1]);
  await until("the second one", () => looks().length === 2);
  putVideo(g.root, VIDEO, pages[2]);
  await until("the third one", () => looks().length === 3);
  const [, waited, soon] = looks();
  assert.ok(waited > 5 && soon < waited, `${waited}, then ${soon}`);
});

test("a picture whose memory cannot be read is none", async () => {
  await says(calibrate(true, { FAULT_MMAP: "1" }).g, "No picture from the drone");
});

test("it says how much closer the page belongs", async () => {
  const { g } = calibrate();
  putVideo(g.root, VIDEO, small);
  await says(g, "Move closer: 45 % of this distance");
});

test("when every part was seen it says that it is almost done, whatever is still to do", async () => {
  const { g } = calibrate();
  for (let i = 0; !log(g).some((l) => l.includes("lens not told")); i++) {
    const n = log(g).length;
    putVideo(g.root, VIDEO, wrong[i % wrong.length]);
    await until("the next picture", () => log(g).slice(n).some((l) => l.includes("taken after")));
    await until("what comes next", () => !log(g).at(-1)!.includes("taken after"));
  }
  putVideo(g.root, VIDEO, small);
  await says(g, "Almost done: Move closer: 45 % of this distance");
});

test("without a data folder, or the panel's memory, it does not start", async () => {
  assert.equal(await new Goggles(bin, TMP, {}).ended(), 1);
  assert.equal(await calibrate(false).g.ended(), 1);
});

test("pictures that do not fit together are said not to, and can be taken anew", async () => {
  const { g, lens } = calibrate();
  await hold(g, wrong, "The pictures do not fit together");
  await g.shows("To tinkerglass");
  const told = log(g).join("\n");
  assert.match(told, /calibrate: Almost done/);
  assert.match(told, / I whoopgates\[\d+\] the pictures do not tell the lens$/, "no fault of the mod");
  assert.match(told, /lens not told by \d+ pictures: off by \d+\.\d\d pixels, focal length sure to \d+\.\d %/);
  putVideo(g.root, VIDEO, wrong[0]);
  g.press("OK");
  await says(g, "Turn the nose");
  assert.ok(!existsSync(lens));
  await hold(g, wrong, "The pictures do not fit together");
  g.press("BACK");
  assert.equal(await g.ended(), 0);
  assert.deepEqual(g.asked(), ["core.settings\n"]);
});

test("a lens that cannot be saved is said to be", { skip: process.getuid?.() === 0 && "root writes anything" }, async () => {
  const { g, data } = calibrate();
  chmodSync(data, 0o555);
  try { await hold(g, pages, "The lens could not be saved"); } finally { chmodSync(data, 0o755); }
  assert.match(log(g).join("\n"), / E whoopgates\[\d+\] the digital lens cannot be saved: Permission denied$/m);
  g.press("OK");
  assert.equal(await g.ended(), 1);
  assert.deepEqual(g.asked(), ["core.settings\n"]);
});

test("without the screen or without memory it does not start", async () => {
  assert.equal(await calibrate(true, { TG_UI_FONTS: "/nowhere" }).g.ended(), 1);
  for (const fault of [{ FAULT_ALLOC: "1" }, { FAULT_ALLOC: "2" }, { FAULT_FINDER: "1" }, { FAULT_THREADS: "1" }] as Record<string, string>[]) assert.equal(await calibrate(true, fault).g.ended(), 1, JSON.stringify(fault));
});
