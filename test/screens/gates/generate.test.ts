// generate.c and card.c: the program itself, with a folder on another filesystem as the card.
import assert from "node:assert/strict";
import { constants } from "node:os";
import { mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { linuxC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import contract from "../../../contract.json" with { type: "json" };
import { allOff, Goggles, putCard, until } from "../../support/goggles.ts";
import { buildDriver, buildProgram, sheets, TWO } from "../../support/unit.ts";

const { after, afterEach, before, test } = linuxC;
const TMP = tmpDir("whoopgates-generate-");
const GATES = TWO.gates, KEYS = { u: "UP", d: "DOWN", l: "LEFT", r: "RIGHT", o: "OK", b: "BACK" };
const SEND = ["DOWN", "OK"], SAVE = ["DOWN", "DOWN", "OK"];
const card = join(TMP, "card"), folder = join(card, contract.card.folder);     // the goggles' card leads here
let bin = "", driver = "", memory = "";
before(() => {
  bin = buildProgram("setup");
  driver = buildDriver();
  memory = mkdtempSync("/dev/shm/whoopgates-");         // Linux always has this one mounted
  symlinkSync(memory, card);
});
afterEach(async () => { await allOff(); for (const f of readdirSync(card)) rmSync(join(card, f), { recursive: true }); });
after(() => { for (const d of [TMP, memory]) rmSync(d, { recursive: true, force: true }); });

/** What the message on the screen says, under its title. */
const message = (title: string, text: string) => `mtitle\t${title}\nmtext\t${text}`;

/** The program at its Print gates screen. slot: what is where the goggles mount the card. */
async function start(env: Record<string, string> = {}, slot: string | null = card): Promise<Goggles> {
  const root = mkdtempSync(join(TMP, "goggles-"));
  if (slot) putCard(root, slot);
  const g = new Goggles(bin, TMP, env, [], root);
  await g.shows("Number of gates");
  g.press(...[...TWO.keys].map((k) => KEYS[k as "u"]), "DOWN", "DOWN", "DOWN", "OK");
  await g.shows("Save to microSD");
  return g;
}

test("Save to microSD writes the sheets of the paper chosen, and says where", async () => {
  const g = await start();
  g.press(...SAVE);
  await g.shows(message("Print all pages at 100 % size", "Saved as DCIM/WhoopGates/gates-A4.pdf. Take the card out"));
  assert.equal(readFileSync(join(folder, "gates-A4.pdf"), "latin1"), sheets(driver, TMP, GATES, "A4"));
  g.press("OK", "UP", "UP", "RIGHT", "DOWN", "DOWN", "OK");
  await g.shows("DCIM/WhoopGates/gates-Letter.pdf");
  assert.equal(readFileSync(join(folder, "gates-Letter.pdf"), "latin1"), sheets(driver, TMP, GATES, "Letter"));
  assert.deepEqual(readdirSync(folder).sort(), ["gates-A4.pdf", "gates-Letter.pdf"]);
});

test("the paper goes around its choices with Left, Right and OK", async () => {
  const g = await start();
  const paper = () => /Paper\t[^\n]*?(A4|Letter)/.exec(g.screen())?.[1];
  assert.equal(paper(), "A4");
  for (const [key, now] of [["RIGHT", "Letter"], ["RIGHT", "A4"], ["LEFT", "Letter"], ["OK", "A4"]]) {
    g.press(key);
    await until(`${now} after ${key}`, () => paper() === now);
  }
});

test("without a card it says so and writes nothing", async () => {
  const empty = mkdtempSync(join(TMP, "slot-"));          // the folder is there, but nothing is mounted on it
  for (const slot of [empty, null])
    for (const row of [SEND, SAVE]) {
      const g = await start({}, slot);
      g.press(...row);
      await g.shows(message("Nothing to print yet", "No microSD card. Put one in and try again."));
    }
  assert.deepEqual(readdirSync(empty), []);
});

test("a card that is full or fails is told apart, and nothing is left behind", async () => {
  for (const [code, says] of [["ENOSPC", "The card is full. Nothing was saved."], ["EIO", "The card could not be written. Nothing was saved."]] as const) {
    mkdirSync(folder, { recursive: true });
    writeFileSync(join(folder, "gates-A4.pdf"), "the one before");
    const g = await start({ FAULT_FSYNC: String(constants.errno[code]) });
    g.press(...SAVE);
    await g.shows(message("Nothing to print yet", says));
    assert.deepEqual(readdirSync(folder), ["gates-A4.pdf"]);
    assert.equal(readFileSync(join(folder, "gates-A4.pdf"), "utf8"), "the one before");
  }
});

test("Send over Wi-Fi puts the sheets where AirDrop sends from, and says to switch AirDrop on", async () => {
  // the only folder AirDrop sends, and how deep, are in its README
  assert.match(contract.card.folder, /^DCIM\/[^/.][^/]*$/);
  const g = await start();
  g.press("RIGHT", ...SEND);
  await g.shows(message("Print all pages at 100 % size", "gates-Letter.pdf is ready. Switch Network on, then AirDrop"));
  assert.match(g.screen(), /gates-Letter\.pdf/);
  assert.equal(readFileSync(join(folder, "gates-Letter.pdf"), "latin1"), sheets(driver, TMP, GATES, "Letter"));
});

test("holding BACK leaves the console, also from a message", async () => {
  for (const keys of [[], SAVE]) {
    const g = await start();
    g.press(...keys);
    if (keys.length) await g.shows("DCIM/WhoopGates");
    g.press("EXIT");
    assert.equal(await g.ended(), 0);
  }
});

test("without memory for the sheets it says so and writes nothing", async () => {
  const g = await start({ FAULT_REALLOC: "1" });
  g.press(...SAVE);
  await g.shows(message("Print gates", "Not enough memory for the sheets."));
  assert.deepEqual(readdirSync(card), []);
});

test("BACK goes back to the gates", async () => {
  const g = await start();
  g.press("BACK");
  await g.shows("Number of gates");
});