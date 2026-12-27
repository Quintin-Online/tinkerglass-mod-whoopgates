// gates.c: the rows of the Gates screen, and what the joystick does to them.
import assert from "node:assert/strict";
import { hostC } from "../../../../../host/testing.ts";
import contract from "../../../contract.json" with { type: "json" };
import { ask, buildDriver, TWO as GATES } from "../../support/unit.ts";

const { before, test } = hostC;
let bin = "";
before(() => { bin = buildDriver(); });

const TWO = GATES.keys;
/** keys: as TWO's, and x for leaving */
const screen = (first: string, keys = "") => ask(bin, {}, ["screen", first + keys])[0].split("|");

test("the list shows how many gates there are and what each looks like", () => {
  assert.deepEqual(screen(TWO), ["Design gates", "*Number of gates: 2", "Gate 1 (Square · Small · Green · Left)",
    "Gate 2 (Circle · Medium · Orange · Right)", "Print gates", "changed"]);
});

test("it begins with one gate", () => {
  assert.deepEqual(screen(""), ["Design gates", "*Number of gates: 1", "Gate 1 (Square · Small · Red · Left)", "Print gates", "nothing"]);
});

test("right adds a gate and left takes the last one away", () => {
  assert.deepEqual(screen(TWO, "r").slice(1, 5), ["*Number of gates: 3", "Gate 1 (Square · Small · Green · Left)",
    "Gate 2 (Circle · Medium · Orange · Right)", "Gate 3 (Square · Small · Yellow · Left)"]);
  assert.equal(screen(TWO, "r").at(-1), "changed");
  assert.deepEqual(screen(TWO, "l").slice(1), ["*Number of gates: 1", "Gate 1 (Square · Small · Green · Left)", "Print gates", "changed"]);
});

test("new gates look different: the next colour, then the next shape, and as many as there can be never too much alike", () => {
  const { colours, shapes, max } = contract.gate, first = (w: string) => w[0].toUpperCase() + w.slice(1), gates = (n: number) => screen("r".repeat(n - 1));
  assert.deepEqual(gates(colours.length + 1).slice(2, -2), [...colours.map((c, i) => `Gate ${i + 1} (Square · Small · ${first(c)} · Left)`), `Gate ${colours.length + 1} (${first(shapes[1])} · Small · Red · Left)`]);
  assert.equal(gates(max)[0], "Design gates");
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
  assert.deepEqual(screen(TWO, "ddorb"), ["Design gates", "Number of gates: 2", "Gate 1 (Square · Small · Green · Left)",
    "*Gate 2 (Arch · Medium · Orange · Right)", "Print gates", "changed"]);
  assert.equal(screen(TWO, "b").at(-1), "back");
});

test("holding BACK leaves from anywhere", () => {
  assert.equal(screen(TWO, "x").at(-1), "close");
  assert.equal(screen(TWO, "ddox").at(-1), "close");
});

test("more gates that look the same than there are markers for are said to be, on every page, until one is changed", () => {
  // every new gate made red, as the first is
  const more = Array.from({ length: contract.gate.alike }, (_, i) => "r" + "d".repeat(i + 2) + "odd" + "l".repeat(i + 1) + "b" + "u".repeat(i + 2)).join(""), says = " (Too many alike)";
  assert.equal(screen(more.slice(0, more.lastIndexOf("r")))[0], "Design gates");
  assert.equal(screen(more)[0], "Design gates" + says);
  assert.equal(screen(more, "do")[0], "Gate 1" + says);
  assert.equal(screen(more, "dor")[0], "Gate 1");
});

test("Print gates opens its screen and leaves the gates as they are", () => {
  assert.deepEqual(screen(TWO, "dddo"), ["Design gates", ...screen(TWO, "ddd").slice(1, -1), "generate"]);
});