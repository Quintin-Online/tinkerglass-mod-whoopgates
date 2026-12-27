// hal.c and pane.c: the overlay layer, against a stand-in for DJI's display library.
import assert from "node:assert/strict";
import { readFileSync, rmSync } from "node:fs";
import { linuxC } from "../../../../../../host/testing.ts";
import { tmpDir } from "../../../../../../host/leftovers.ts";
import { Flight } from "../../../support/flight.ts";
import { type Cmd, onGoggles } from "../../../support/layer.ts";
import { buildDisplay } from "../../../support/unit.ts";

const { after, before, test } = linuxC;
const TMP = tmpDir("whoopgates-pane-");
let f: Flight, display = "";
before(() => { f = new Flight(); display = buildDisplay(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const W = 100, H = 70, RED = 0xffff0000;
const OPEN: Cmd = ["pane_open", [W, H]], CLOSE: Cmd = ["pane_close"];
const show = (x: number, y: number, w = 10, h = 10): Cmd => ["pane_show", [x, y, w, h, RED]];

const goggles = (env: Record<string, string>, cmds: Cmd[], lib = display) => onGoggles(f, TMP, { LD_LIBRARY_PATH: lib, ...env }, cmds);
/** The box of what the overlay shows, and how many pixels: x, y, w, h, n. */
function shown(pane: string) {
  const px = readFileSync(pane), xs: number[] = [], ys: number[] = [];
  for (let i = 0; i < W * H; i++) if (px.readUInt32LE(4 * i)) { assert.equal(px.readUInt32LE(4 * i), RED); xs.push(i % W); ys.push(Math.floor(i / W)); }
  return [Math.min(...xs), Math.min(...ys), Math.max(...xs) - Math.min(...xs) + 1, Math.max(...ys) - Math.min(...ys) + 1, xs.length];
}

test("the overlay shows the last canvas only, whichever buffer it is in", () => {
  const places = [[0, 0], [60, 40], [30, 30], [90, 60], [0, 60], [45, 5]];
  for (let n = 1; n <= places.length; n++)
    assert.deepEqual(shown(goggles({}, [OPEN, ...places.slice(0, n).map(([x, y]) => show(x, y))]).pane), [...places[n - 1], 10, 10, 100]);
});

test("frames the display keeps do not stop the overlay", () => {
  const g = goggles({ HAL_KEEPS: "1" }, [OPEN, show(0, 0), show(10, 0), show(20, 0), show(30, 0), show(40, 0)]);
  assert.deepEqual(g.said.slice(1), ["0", "0", "0", "0", "0"]);
  assert.deepEqual(shown(g.pane), [40, 0, 10, 10, 100]);
});

test("a frame the display may still show is the last to be written over", () => {
  // it never gives one back, so the oldest goes first: each shows what was asked, and the one before stays whole
  const g = goggles({ HAL_KEEPS: "1" }, [OPEN, ...Array.from({ length: 7 }, (_, i) => show(i * 10, 0))]);
  const order = g.calls.filter((c) => c.startsWith("frame ")).map((c) => c.slice(6));
  assert.equal(new Set(order.slice(0, 3)).size, 3);
  order.slice(3).forEach((frame, i) => assert.equal(frame, order[i]));
});

test("the frame on the panel is not written over, also when the display skips some without a word", () => {
  for (const HAL_SKIPS of [",2,4,6,8,10,12,", ",2,5,", ",3,6,9,", ",2,5,8,11,", ",3,5,8,10,"]) {
    const g = goggles({ HAL_SKIPS }, [OPEN, ...Array.from({ length: 14 }, (_, i) => show(i, 0))]);
    assert.ok(g.calls.includes("display_push_frame") && !g.calls.includes("over"), HAL_SKIPS);
  }
});

test("a frame the display refuses now and then is no error: the next one is shown, and the end counts them", () => {
  // the goggles refuse one with -1001 half a second after an O4 drone is armed (01.00.1600)
  const every = Array.from({ length: 40 }, (_, i) => show(i, 0)), refused = Array.from({ length: 20 }, (_, i) => 2 * i + 1);
  const g = goggles({ HAL_REFUSES: `,${refused.join(",")},` }, [OPEN, ...every]);
  assert.deepEqual(g.said.slice(1), every.map((_, i) => i % 2 ? "0" : "-1"));
  assert.deepEqual(shown(g.pane), [39, 0, 10, 10, 100]);
  assert.doesNotMatch(g.log, / E whoopgates/);
  assert.match(goggles({ HAL_REFUSES: ",2," }, [OPEN, show(0, 0), show(10, 0), show(20, 0), CLOSE]).log, /2 shown, 1 refused/);
});

test("frames refused before any was shown are counted at the end too", () => {
  assert.match(goggles({ HAL_FAIL: "display_push_frame" }, [OPEN, show(0, 0), show(10, 0), show(20, 0), CLOSE]).log, /the overlay is closed: 0 shown, 3 refused/);
  assert.doesNotMatch(goggles({}, [OPEN, CLOSE]).log, /the overlay is closed/, "nothing to tell");
});

test("a display that goes on refusing the overlay is an error, said once", () => {
  const g = goggles({ HAL_FAIL: "display_push_frame" }, [OPEN, ...Array.from({ length: 40 }, (_, i) => show(i, 0)), CLOSE]);
  assert.deepEqual(g.said, ["open", ...Array(40).fill("-1"), "closed"]);
  assert.equal(g.log.match(/ E whoopgates.*refuses the overlay: -7/g)?.length, 1);
});

test("whatever fails, there is no overlay, the layer is given back, and the log says why", () => {
  for (const call of ["initialize", "ion_open", "device_start", "mem_alloc", "mem_map", "device_open", "display_open", "display_aquire_plane", "display_plane_blending_set",
                      "display_register_frame_cycle_callback"]) {
    const g = goggles({ HAL_FAIL: call }, [OPEN]);
    assert.deepEqual(g.said, ["none"], call);
    assert.equal(g.calls.includes("display_release_plane"), g.calls.includes("display_aquire_plane") && call !== "display_aquire_plane", call);
    assert.match(g.log, / E whoopgates/, call);
  }
});

test("the calls that crash in DJI's library are never made", () => {
  // device/lib/ui/ui.c, screen_close: fw 01.00.1600, when the process has started the library itself
  for (const env of [{}, { HAL_FAIL: "display_aquire_plane" }] as Record<string, string>[]) {
    const { calls } = goggles(env, [OPEN, CLOSE].slice(0, "HAL_FAIL" in env ? 1 : 2));
    assert.ok(calls.includes("display_open") && !calls.includes("display_close") && !calls.includes("mem_free"), calls.join(" "));
  }
});

test("a layer other than the one asked for is given back", () => {
  const g = goggles({ HAL_OTHER_PLANE: "1" }, [OPEN]);
  assert.deepEqual([g.said, g.calls.includes("display_release_plane")], [["none"], true]);
});

test("without the display library, or with another one, there is no overlay", () => {
  const none = goggles({}, [OPEN], "/nowhere"), other = goggles({}, [OPEN], buildDisplay("WITHOUT_PUSH"));
  assert.deepEqual([none.said, other.said], [["none"], ["none"]]);
  assert.match(none.log, /no display library/);
  assert.match(other.log, /has no duss_hal_display_push_frame/);
});
