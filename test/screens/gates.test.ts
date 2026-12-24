// gates.c: the rows of the Gates screen, and what the joystick does to them.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { hostC } from "../../../../host/testing.ts";
import { tmpDir } from "../../../../host/leftovers.ts";
import contract from "../../contract.json" with { type: "json" };
import { ask, buildDriver, TWO as GATES } from "../support/unit.ts";

const { after, before, test } = hostC;
const TMP = tmpDir("whoopgates-gates-");
let bin = "";
before(() => { bin = buildDriver(TMP); });
after(() => rmSync(TMP, { recursive: true, force: true }));

const TWO = GATES.keys;
/** keys: as TWO's, and x for leaving */
const screen = (first: string, keys = "") => ask(bin, {}, ["screen", first + keys])[0].split("|");

test("the list shows how many gates there are and what each looks like", () => {
  assert.deepEqual(screen(TWO), ["Gates", "*Number of gates: 2", "Gate 1 (Square · Small · Green · Left)",
    "Gate 2 (Circle · Medium · Orange · Right)", "Generate Gates", "changed"]);
});

test("it begins with one gate", () => {
  assert.deepEqual(screen(""), ["Gates", "*Number of gates: 1", "Gate 1 (Square · Small · Red · Left)", "Generate Gates", "nothing"]);
});

test("right adds a gate and left takes the last one away", () => {
  assert.deepEqual(screen(TWO, "r").slice(1, 5), ["*Number of gates: 3", "Gate 1 (Square · Small · Green · Left)",
    "Gate 2 (Circle · Medium · Orange · Right)", "Gate 3 (Square · Small · Red · Left)"]);
  assert.equal(screen(TWO, "r").at(-1), "changed");
  assert.deepEqual(screen(TWO, "l").slice(1), ["*Number of gates: 1", "Gate 1 (Square · Small · Green · Left)", "Generate Gates", "changed"]);
});

test("a gate taken away by mistake comes back as it was", () => {
  assert.deepEqual(screen(TWO, "lr").slice(0, -1), screen(TWO).slice(0, -1));
});

test("there is always one gate, and never more than there are markers", () => {
  assert.deepEqual(screen("l"), screen(""));
  const full = "r".repeat(contract.gate.max - 1);
  assert.equal(screen(full).at(-1), "changed");
  assert.equal(screen(full, "r")[1], `*Number of gates: ${contract.gate.max}`);
  assert.equal(screen(full, "r").at(-1), "nothing");
});

test("up and down go through the rows and stop at the ends", () => {
  const at = (keys: string) => screen(TWO, keys).findIndex((r) => r.startsWith("*"));
  assert.deepEqual(["u", "", "d", "dd", "ddd", "dddd", "ddddu"].map(at), [1, 1, 2, 3, 4, 4, 3]);
});

test("OK on a gate opens its page", () => {
  assert.deepEqual(screen(TWO, "ddo"), ["Gate 2", "*Shape: Circle", "Size: Medium", "Colour: Orange", "Side of the AprilTag: Right", "changed"]);
});

test("on a gate's page left and right go through the choices, around the ends", () => {
  assert.deepEqual(screen(TWO, "ddor").slice(1), ["*Shape: Arch", "Size: Medium", "Colour: Orange", "Side of the AprilTag: Right", "changed"]);
  assert.equal(screen(TWO, "ddoll")[1], "*Shape: Octagon");
  assert.equal(screen(TWO, "doddl")[3], "*Colour: Yellow");
  assert.equal(screen(TWO, "dodddr")[4], "*Side of the AprilTag: Right");
});

test("OK takes the next choice too", () => {
  assert.deepEqual(screen(TWO, "ddoo"), screen(TWO, "ddor"));
});

test("BACK goes from a gate's page to its row in the list, and from the list back to the console", () => {
  assert.deepEqual(screen(TWO, "ddorb"), ["Gates", "Number of gates: 2", "Gate 1 (Square · Small · Green · Left)",
    "*Gate 2 (Arch · Medium · Orange · Right)", "Generate Gates", "changed"]);
  assert.equal(screen(TWO, "b").at(-1), "back");
});

test("holding BACK leaves from anywhere", () => {
  assert.equal(screen(TWO, "x").at(-1), "close");
  assert.equal(screen(TWO, "ddox").at(-1), "close");
});

test("more gates that look the same than there are markers for are said to be, on every page, until one is changed", () => {
  const more = "r".repeat(contract.gate.alike), says = ` (More than ${contract.gate.alike} gates look the same: change one)`;
  assert.equal(screen(more.slice(1))[0], "Gates");
  assert.equal(screen(more)[0], "Gates" + says);
  assert.equal(screen(more, "do")[0], "Gate 1" + says);
  assert.equal(screen(more, "dor")[0], "Gate 1");
});

test("Generate Gates opens its screen and leaves the gates as they are", () => {
  assert.deepEqual(screen(TWO, "dddo"), ["Gates", ...screen(TWO, "ddd").slice(1, -1), "generate"]);
});