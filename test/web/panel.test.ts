// web/: the mod's page in the web app, as the app first shows it, and what is chosen on it.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { build } from "esbuild";
import { compile } from "svelte/compiler";
import { render } from "svelte/server";
import { hostC } from "../../../../host/testing.ts";
import contract from "../../contract.json" with { type: "json" };
import mod from "../../mod.json" with { type: "json" };
import { fresh, type Gate, tooAlike } from "../../web/gates.ts";
import { picture } from "../../web/picture.ts";
import { ask, buildDriver, ROOT } from "../support/unit.ts";

const { before, test } = hostC;
let bin = "", html = "";
before(async () => {
  bin = buildDriver();
  const { outputFiles } = await build({
    entryPoints: [join(ROOT, mod.web.panel)], bundle: true, write: false, format: "esm", platform: "node",
    plugins: [{ name: "svelte", setup: (b) => {
      b.onLoad({ filter: /\.svelte$/ }, ({ path }) => ({ contents: compile(readFileSync(path, "utf8"), { generate: "server", filename: path }).js.code, loader: "ts" }));
    } }],
  });
  const { default: Panel } = await import("data:text/javascript;base64," + Buffer.from(outputFiles[0].contents).toString("base64"));
  html = render(Panel, { props: { client: {} } }).body.replace(/<!--.*?-->/g, "");
});
const { shapes, sizes, colours, sides, alike, rgb } = contract.gate;
const all = shapes.flatMap((shape) => sizes.flatMap((size) => colours.flatMap((colour) => sides.map((side) => ({ shape, size, colour, side })))));

test("it begins with one gate, every choice there is, and both papers", () => {
  assert.equal(html.match(/<li class="gate/g)?.length, 1);
  const options = [...html.matchAll(/<option value="([^"]+)"/g)].map((m) => m[1]);
  assert.deepEqual(options, [...shapes, ...sizes, ...colours, ...sides, ...contract.paper.names]);
  assert.match(html, /Save to goggles<\/button>/);
  assert.doesNotMatch(html, /Remove|Too many alike/);
});

test("new gates look as they do on the goggles", () => {
  const n = colours.length * shapes.length + 2, rows = ask(bin, {}, ["screen", "r".repeat(n - 1)])[0].split("|").slice(2, 2 + n);
  const word = (w: string) => w[0].toUpperCase() + w.slice(1);
  assert.deepEqual(Array.from({ length: n }, (_, i) => fresh(i)).map((g, i) => `Gate ${i + 1} (${[g.shape, g.size, g.colour, g.side].map(word).join(" · ")})`), rows);
  assert.equal(new Set(Array.from({ length: all.length }, (_, i) => JSON.stringify(fresh(i)))).size, all.length, "and all different, as long as there are looks");
});

test("more gates that look the same than there are AprilTags for are too much alike", () => {
  const same = (n: number): Gate[] => Array.from({ length: n }, () => ({ ...all[7] }));
  assert.deepEqual([[], same(alike), [...same(alike), all[8]], same(alike + 1)].map(tooAlike), [false, false, false, true]);
});

test("every gate has its picture: its own outline and colour, and the AprilTag on the other side", () => {
  for (const gate of all) {
    const { colour, tag } = picture(gate);
    assert.equal(colour, "#" + rgb[colours.indexOf(gate.colour)]);
    assert.ok({ left: tag.x > 0 && !tag.y, right: tag.x < 0 && !tag.y, above: tag.y > 0 && !tag.x, below: tag.y < 0 && !tag.x }[gate.side], gate.side);
  }
  assert.equal(new Set(shapes.map((shape) => picture({ ...all[0], shape }).path)).size, shapes.length);
  assert.throws(() => picture({ ...all[0], shape: "heart" }), /no picture of a heart/);
});

test("it says how to play, with every game of the menu by its name", () => {
  const how = /<details[^>]*>(.*?)<\/details>/s.exec(html)?.[1] ?? "";
  assert.match(how, /<summary[^>]*>How to play<\/summary>/);
  for (const name of ["Show gates", "Learn track", "Game", ...mod.config.game.options.filter((o) => o !== mod.config.game.default)]) assert.match(how, new RegExp(`<strong[^>]*>${name}</strong>`), name);
});
