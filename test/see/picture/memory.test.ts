// memory.c: which addresses are the goggles' memory.
import assert from "node:assert/strict";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { IOMEM } from "../../support/display.ts";
import { Flight } from "../../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-memory-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const PICTURE = 1536 * 1080;

/** How many parts the memory has, and whether so many bytes from an address on are in one. */
function holds(from: number | bigint, size: number | bigint, iomem = IOMEM): [parts: number, holds: number] {
  const file = join(mkdtempSync(join(TMP, "text-")), "iomem");
  writeFileSync(file, iomem);
  return f.ask(["memory", [], file, from.toString(16), size.toString(16)])[0].split(" ").map(Number) as [number, number];
}

test("the pictures of both drones are in the goggles' memory", () => {
  // /proc/display/regcfg, 2026-12-28: DJI O4 Wide and analog
  for (const address of [0x30d4f000, 0x2c3d6000]) assert.deepEqual(holds(address, PICTURE), [1, 1], address.toString(16));
});

test("devices and what is nothing at all are not", () => {
  for (const address of [0x3ba00000, 0xf0586000, 0xf3000000, 0xf9000000, 0xff211000, 2n ** 32n]) assert.deepEqual(holds(address, 4096), [1, 0], address.toString(16));
});

test("all of it has to be in the memory, to its last byte", () => {
  assert.deepEqual(holds(0x3ba00000 - PICTURE, PICTURE), [1, 1]);
  assert.deepEqual(holds(0x3ba00000 - PICTURE + 1, PICTURE), [1, 0]);
  assert.deepEqual(holds(0, 0x3ba00000), [1, 1]);
  assert.deepEqual(holds(0, 0x3ba00001), [1, 0]);
  assert.deepEqual(holds(0x3b9fffff, 1), [1, 1]);
  assert.deepEqual(holds(0x1000, 2n ** 64n - 1n), [1, 0], "not even when the end would be too large for a number");
  assert.deepEqual(holds(0x1000, 0), [1, 0], "nothing is nowhere");
});

test("in one part of it, not across what is between two", () => {
  const two = "00000000-0fffffff : System RAM\n10000000-1fffffff : usb@10000000\n20000000-2fffffff : System RAM\n";
  assert.deepEqual([holds(0x0ffff000, 0x1000, two), holds(0x20000000, 0x1000, two), holds(0x0ffff000, 0x2000, two), holds(0x1ffff000, 0x2000, two), holds(0x0ffff000, 0x10002000, two)], [[2, 1], [2, 1], [2, 0], [2, 0], [2, 0]]);
});

test("a text that names no memory, or hides the addresses, holds nothing", () => {
  assert.deepEqual(holds(0x1000, 4096, ""), [0, 0]);
  assert.deepEqual(holds(0x1000, 4096, "rubbish\n : System RAM\nSystem RAM\n"), [0, 0]);
  assert.deepEqual(holds(0x1000, 4096, "00000000-3b9fffff : System RAM (old)\n00000000-3b9fffff : Not System RAM\n00000000-3b9fffff : usb@f90000\n"), [0, 0]);
  assert.deepEqual(holds(0x1000, 4096, "00000000 : System RAM\n00000000- : System RAM\n-3b9fffff : System RAM\n00000000-3b9fffff System RAM\n"), [0, 0]);
  assert.deepEqual(holds(0, 1, "00000000-00000000 : System RAM\n"), [0, 0], "as who may not see them is told");
});

test("the last line counts without its end, and addresses may be above 4 GB", () => {
  assert.deepEqual(holds(0x1000, 4096, "00000000-3b9fffff : System RAM"), [1, 1]);
  const high = "100000000-17fffffff : System RAM\n";
  assert.deepEqual([holds(0x100000000, 4096, high), holds(0x17ffff000, 4096, high), holds(0x17ffff000, 4097, high), holds(0x1000, 4096, high)], [[1, 1], [1, 1], [1, 0], [1, 0]]);
});

test("more parts than there is room for are left out", () => {
  const many = Array.from({ length: 12 }, (_, i) => `${(i * 0x10000).toString(16).padStart(8, "0")}-${(i * 0x10000 + 0xfff).toString(16).padStart(8, "0")} : System RAM\n`).join("");
  assert.deepEqual([holds(7 * 0x10000, 0x1000, many), holds(8 * 0x10000, 0x1000, many)], [[8, 1], [8, 0]]);
});
