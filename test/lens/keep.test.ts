// keep.c: the lenses in their file.
import assert from "node:assert/strict";
import { chmodSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import contract from "../../contract.json" with { type: "json" };
import { Flight, LENS, type Lens, near } from "../support/flight.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-keep-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const W = 1440, H = 1080;

const { lens: FILE, lens_digital: DIGITAL, lens_analog: ANALOG } = contract.store;
const OTHER: Lens = [636.1, 649.7, 697.1, 534.9, 0.2961, -0.1164];
const folder = (text?: string) => {
  const dir = mkdtempSync(join(TMP, "data-"));
  if (text !== undefined) writeFileSync(join(dir, FILE), text);
  return dir;
};
const load = (dir: string, name: string, size = [W, H]) => f.ask(["load", size, dir, name])[0].split(" ").map(Number);
const save = (dir: string, name: string, l: Lens) => f.ask(["save", [W, H, ...l], dir, name])[0];

test("the saved lens comes back, for a picture of any size", () => {
  const dir = folder();
  assert.deepEqual(load(dir, DIGITAL), [0]);
  assert.equal(save(dir, DIGITAL, LENS), "0");
  assert.deepEqual(readdirSync(dir), [FILE]);
  near(load(dir, DIGITAL), [1, ...LENS], 1e-5);
  assert.deepEqual(load(dir, DIGITAL, [1920, 1080]), [-2], "another shape of picture is another lens");
  near(load(dir, DIGITAL, [W / 2, H / 2]), [1, ...LENS.map((v, i) => i < 4 ? v / 2 : v)], 1e-5);
});

test("each lens has its name, and saving one keeps the other as it is", () => {
  for (const [first, second] of [[DIGITAL, ANALOG], [ANALOG, DIGITAL]]) {
    const dir = folder(), line = (name: string) => readFileSync(join(dir, FILE), "utf8").split("\n").filter((l) => l.startsWith(`${name} `));
    assert.equal(save(dir, first, LENS), "0");
    assert.deepEqual(load(dir, second), [0], `only the ${first} one is there`);
    const kept = line(first);
    assert.equal(save(dir, second, OTHER), "0");
    near(load(dir, first), [1, ...LENS], 1e-5);
    near(load(dir, second), [1, ...OTHER], 1e-5);
    assert.equal(save(dir, second, LENS), "0");
    near(load(dir, second), [1, ...LENS], 1e-5, "calibrated again");
    assert.deepEqual([line(first), line(second).length], [kept, 1]);
  }
});

const NUMBERS = "1440 1080 860 850 730 530 0 0";
test("a file without the name has no lens, and the next one saved is all that is in it", () => {
  for (const none of ["", "rubbish\n", `${NUMBERS}\n`, `${DIGITAL}s ${NUMBERS}\n`, ...[DIGITAL, ANALOG].map((name) => `${"x".repeat(name.length)} ${NUMBERS}\n`), `x ${DIGITAL} ${NUMBERS}\n`]) {
    const dir = folder(none);
    assert.deepEqual([load(dir, DIGITAL), load(dir, ANALOG)], [[0], [0]], JSON.stringify(none));
    assert.equal(save(dir, DIGITAL, LENS), "0");
    assert.match(readFileSync(join(dir, FILE), "utf8"), new RegExp(`^${DIGITAL} [^\n]*\n$`));
  }
});

test("a line that is no lens is refused, the other one is read all the same, and saving it anew puts it right", () => {
  for (const bad of ["", "rubbish", "1440 1080 860 850 730 530 0", "1440 1080 0 850 730 530 0 0", "0 1080 860 850 730 530 0 0", "1440 1080 nan 850 730 530 0 0", "1440 1080 860 850 inf 530 0 0", "1440 0 860 850 730 530 0 0", "1440 1080 860 0 730 530 0 0", `${NUMBERS} 7`, `${NUMBERS} x`]) {
    const text = `${DIGITAL} ${bad}\n${ANALOG} 720 540 430 425 365 265 0 0\n`, dir = folder(text), other = [1, 860, 850, 730, 530, 0, 0];     // that one of smaller pictures
    assert.deepEqual(load(dir, DIGITAL), [-1], JSON.stringify(bad));
    near(load(dir, ANALOG), other, 1e-5);
    assert.equal(save(dir, DIGITAL, LENS), "0");
    near(load(dir, DIGITAL), [1, ...LENS], 1e-5);
    near(load(dir, ANALOG), other, 1e-5);
    const second = folder(text);
    assert.equal(save(second, ANALOG, OTHER), "0");
    assert.deepEqual(load(second, DIGITAL), [0], "it is not kept, nor taken for the one saved");
    near(load(second, ANALOG), [1, ...OTHER], 1e-5);
  }
});

test("loading leaves no file open", () => {
  const [before, said, after] = f.ask(["next_file"], ["load", [W, H], folder(`${DIGITAL} ${NUMBERS}\n`), DIGITAL], ["next_file"]);
  assert.deepEqual([said[0], after], ["1", before]);
});

test("a lens that cannot be saved is said to be", { skip: process.getuid?.() === 0 && "root writes anything" }, () => {
  const dir = folder();
  chmodSync(dir, 0o555);
  try { assert.equal(save(dir, DIGITAL, LENS), "-1"); } finally { chmodSync(dir, 0o755); }
});

test("a file that cannot be opened or read is not taken for none", () => {
  const file = join(TMP, "file"), dir = folder();
  writeFileSync(file, "");
  assert.deepEqual(load(file, DIGITAL), [-1]);
  mkdirSync(join(dir, FILE));
  assert.deepEqual(load(dir, DIGITAL), [-1]);
});
