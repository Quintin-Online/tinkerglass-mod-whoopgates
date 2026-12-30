// sheets.c and web/gates.ts: the mod's page in the web app has the goggles save the sheets, over the stream it opens to the program.
import assert from "node:assert/strict";
import { existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, symlinkSync } from "node:fs";
import { connect, type Socket } from "node:net";
import { constants } from "node:os";
import { join } from "node:path";
import { setTimeout as sleep } from "node:timers/promises";
import device from "../../../contract/device.json" with { type: "json" };
import { linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";
import contract from "../contract.json" with { type: "json" };
import mod from "../mod.json" with { type: "json" };
import { type Gate, save } from "../web/gates.ts";
import { textOf } from "./support/files.ts";
import { allOff, Goggles, putCard, until } from "./support/goggles.ts";
import { buildDriver, buildProgram, sheets } from "./support/unit.ts";

const { after, afterEach, before, test } = linuxC;
const TMP = tmpDir("whoopgates-sheets-"), card = join(TMP, "card"), folder = join(card, contract.card.folder);
const LOOKS = ["square small green left", "circle medium orange right", "arch large pink above", "octagon small blue below"];
const gates = (looks: string[]): Gate[] => looks.map((l) => { const [shape, size, colour, side] = l.split(" "); return { shape, size, colour, side }; });
let bin = "", driver = "", memory = "";
before(() => {
  bin = buildProgram("sheets");
  driver = buildDriver();
  memory = mkdtempSync("/dev/shm/whoopgates-");         // Linux always has this one mounted
  symlinkSync(memory, card);
});
afterEach(async () => { await allOff(); for (const f of readdirSync(card)) rmSync(join(card, f), { recursive: true }); });
after(() => { for (const d of [TMP, memory]) rmSync(d, { recursive: true, force: true }); });

/** The goggles as the web app gives them to a mod's page: a launch answers once the program is ready, then its stream can be opened. */
function goggles(env: Record<string, string> = {}, slot = card) {
  const root = mkdtempSync(join(TMP, "g-")), run = join(root, "run");
  mkdirSync(join(run, mod.id), { recursive: true });
  putCard(root, slot);
  const there = { program: undefined as Goggles | undefined, socket: undefined as Socket | undefined };
  const client = {
    launch: async (index: number) => {
      assert.equal(mod.menu[index].run, "sheets");
      const g = there.program = new Goggles(bin, TMP, { TG_RUN_ROOT: run, TG_RUN_DIR: "/run/" + mod.id, ...env }, [], root);
      const ready = join(run, mod.id, device.files.app_ready);
      return { pid: Number(await until("the program to be ready", () => textOf(ready).trim())) };
    },
    stream: {
      open: async () => { there.socket = connect(join(run, mod.id, device.files.stream_socket)); await new Promise((ok, no) => there.socket!.once("connect", ok).once("error", no)); },
      send: async (bytes: Uint8Array) => { there.socket!.write(bytes); },
      recv: () => new Promise<Uint8Array>((ok, no) => { there.socket!.once("data", ok).once("close", () => no(new Error("the stream is closed"))); }),
      close: async () => { there.socket!.destroy(); },
    },
  };
  return { client, there, run: join(run, mod.id) };
}

const logOf = (g: Goggles) => textOf(join(g.root, device.paths.log, device.files.log));

test("the goggles save the sheets the page asks for, the same as Print gates on the goggles makes", async () => {
  for (const paper of contract.paper.names) {
    const { client, there, run } = goggles();
    assert.deepEqual(await save(client, gates(LOOKS), paper), { file: `gates-${paper}.pdf` });
    assert.equal(readFileSync(join(folder, `gates-${paper}.pdf`), "latin1"), sheets(driver, TMP, LOOKS, paper));
    assert.equal(await there.program!.ended(), 0);
    assert.deepEqual(readdirSync(run), [], "and leave nothing in the run folder");
  }
});

test("as many gates as there can be are saved too", async () => {
  const all = Array.from({ length: contract.gate.max }, (_, i) => LOOKS[i % LOOKS.length]);
  assert.deepEqual(await save(goggles().client, gates(all), "A4"), { file: "gates-A4.pdf" });
  assert.equal(readFileSync(join(folder, "gates-A4.pdf"), "latin1"), sheets(driver, TMP, all, "A4"));
});

test("the page says why nothing was saved", async () => {
  const empty = mkdtempSync(join(TMP, "slot-"));
  for (const [env, slot, says, level] of [[{}, empty, /No microSD card/, "I"], [{ FAULT_FSYNC: String(constants.errno.ENOSPC), FAULT_FSYNC_OF: contract.card.folder }, card, /card is full/, "I"],
    [{ FAULT_FSYNC: String(constants.errno.EIO), FAULT_FSYNC_OF: contract.card.folder }, card, /could not be written/, "W"], [{ FAULT_REALLOC: "1" }, card, /Not enough memory/, "W"]] as const) {
    const { client, there } = goggles(env, slot), said = await save(client, gates(LOOKS), "A4");
    assert.match("problem" in said ? said.problem : "saved", says);
    assert.equal(/ (.) whoopgates\[\d+\] sheets for the web app: /.exec(logOf(there.program!))?.[1], level, `${says}: a fault, or only the card`);
    assert.doesNotMatch(logOf(there.program!), /\n\n/);
    assert.deepEqual(readdirSync(slot === card && existsSync(folder) ? folder : empty), []);
  }
});

test("what is not a list of gates is refused, and nothing is saved", async () => {
  const more = "0 0 0 0;".repeat(contract.gate.max + 1);
  for (const text of ["", "A4", "A4 ", "A5 0 0 0 0;", "A4 0 0 0;", "A4 0 0 0 0", "A4 0 0 0 0 0;", "A4 5 0 0 0;", "A4 0 0 0 -1;", "A4 x 0 0 0;", "A40 0 0 0;", "A4 " + more]) {
    const { client } = goggles();
    await client.launch(mod.menu.findIndex((m) => m.run === "sheets"));
    await client.stream.open();
    await client.stream.send(new TextEncoder().encode(text + "\n"));
    assert.equal(new TextDecoder().decode(await client.stream.recv()), "wrong\n", text.slice(0, 20));
  }
  assert.deepEqual(readdirSync(card), []);
});

test("a page that goes away, or says too much without an end, ends the program", async () => {
  for (const text of [null, "A4 " + "0 0 0 0;".repeat(2 * contract.gate.max)]) {
    const { client, there } = goggles();
    await client.launch(mod.menu.findIndex((m) => m.run === "sheets"));
    await client.stream.open();
    if (text) await client.stream.send(new TextEncoder().encode(text)); else await client.stream.close();
    assert.equal(await there.program!.ended(), 1);
    assert.match(logOf(there.program!), text ? / W whoopgates\[\d+\] sheets for the web app: the page says too much\n$/ : / I whoopgates\[\d+\] sheets for the web app: the page went away\n$/, "only the first is a fault");
  }
});

test("a page that never comes ends the program, and is no fault of the mod", async () => {
  const { client, there } = goggles();
  await client.launch(mod.menu.findIndex((m) => m.run === "sheets"));
  while (!there.program!.over()) await sleep(100);               // contract.page.wait_ms
  assert.equal(await there.program!.ended(), 1);
  assert.match(logOf(there.program!), / I whoopgates\[\d+\] sheets for the web app: no page came\n$/);
});

test("goggles that do not answer are said to", async () => {
  const lost = async () => { throw new Error("link lost"); }, stream = { open: lost, send: lost, recv: lost, close: async () => {} };
  assert.deepEqual(await save({ launch: lost, stream }, gates(LOOKS), "A4"), { problem: "The goggles did not answer: link lost." });
  assert.deepEqual(await save({ launch: async () => ({ pid: 1 }), stream }, gates(LOOKS), "A4"), { problem: "The goggles did not answer: link lost." });
});

test("without its run folder, or a disk to say on that it is ready, the program does not start", async () => {
  const root = mkdtempSync(join(TMP, "g-"));
  mkdirSync(join(root, "run", mod.id), { recursive: true });
  assert.equal(await new Goggles(bin, TMP, { TG_RUN_ROOT: join(root, "run"), TG_RUN_DIR: "/run/" + mod.id, FAULT_FSYNC: String(constants.errno.EIO) }, [], root).ended(), 1);
  assert.equal(await new Goggles(bin, TMP, { TG_RUN_ROOT: join(root, "none"), TG_RUN_DIR: "/none" }, [], root).ended(), 1);
  assert.equal(await new Goggles(bin, TMP, { TG_RUN_DIR: undefined }, [], root).ended(), 1);
});
