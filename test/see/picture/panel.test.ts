// panel.c: the video layer from the display driver's own texts and memory, on a fake goggles tree.
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import device from "../../../../../contract/device.json" with { type: "json" };
import { linuxC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import contract from "../../../contract.json" with { type: "json" };
import { textOf } from "../../support/files.ts";
import { Flight } from "../../support/flight.ts";
import { displayTexts, type Layer, putVideo } from "../../support/display.ts";

const { after, before, test } = linuxC;
const TMP = tmpDir("whoopgates-panel-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

function parse(layer: Partial<Layer>, change = (s: string) => s) {
  const dir = mkdtempSync(join(TMP, "texts-")), { regcfg, plane } = displayTexts(layer);
  writeFileSync(join(dir, "r"), change(regcfg));
  writeFileSync(join(dir, "p"), change(plane));
  return f.ask(["video", join(dir, "r"), join(dir, "p")])[0];
}

test("the picture's place in memory and on the panel", () => {
  assert.equal(parse({}), "1920 1080 1440 1080 1536 23a00000 240 0");
  assert.equal(parse({ panel: [1280, 720], w: 1280, h: 720, stride: 1280, x: 0 }), "1280 720 1280 720 1280 23a00000 0 0");
});

test("a cropped picture keeps its pixels' places", () => assert.equal(parse({ crop: [40, 8, 1360, 1064], x: 280, y: 8 }), "1920 1080 1440 1080 1536 23a00000 240 0"));

test("without a video layer, or one of another kind, there is no picture", () => {
  assert.equal(parse({ on: false }), "none");
  assert.equal(parse({ format: "yuv420sp-10" }), "none");
  assert.equal(parse({ address: 0 }), "none");
  assert.equal(parse({ w: 0 }), "none");
  assert.equal(parse({ stride: 1000 }), "none");
  assert.equal(parse({}, () => ""), "none");
  assert.equal(parse({}, () => "rubbish"), "none");
});

/** The rows' sums of what the panel shows, all of it or x, y, w, h. */
function panel(layer: Partial<Layer>, memory: boolean, part: number[] = []) {
  const root = mkdtempSync(join(TMP, "root-")), l = { w: 32, h: 4, stride: 64, ...layer };
  putVideo(root, l, memory ? Buffer.concat(Array.from({ length: l.h }, (_, y) => Buffer.alloc(l.w, y + 1))) : undefined);
  process.env.TG_ROOT = root;
  try { return f.ask(["panel", part])[0]; } finally { delete process.env.TG_ROOT; }
}

test("the brightness is read row by row, also from an address inside a memory page", () => {
  assert.equal(panel({}, true), "32 64 96 128");
  assert.equal(panel({ address: 0x23a00410 }, true), "32 64 96 128");
});

test("a turn is measured from a few rows of the picture, read from memory as the panel has them", () => {
  const small = (layer: Partial<Layer>, env: Record<string, string> = {}) => {
    const root = mkdtempSync(join(TMP, "small-")), l = { w: 1440, h: 1080, stride: 1536, ...layer };
    // a row's tenth, and 100 more in the second sixteen columns
    putVideo(root, l, Buffer.concat(Array.from({ length: l.h }, (_, y) => Buffer.alloc(l.w, y / 10).fill(100 + y / 10, 16, 32))));
    return f.ask({ TG_ROOT: root, ...env }, ["panel_small"])[0];
  };
  assert.equal(small({}), "66 0 100 104", "rows 8 to 1048");
  assert.equal(small({ stride: 1440, address: 0x23a00410 }), "66 0 100 104");
  assert.equal(small({}, { FAULT_MMAP: "1" }), "unread");
  assert.equal(small({ w: 80, h: 60, stride: 128 }), "unread", "too narrow");
});

test("a driver whose texts say something else, or that are missing, shows no picture", () => {
  const without = (name: string, layer: Partial<Layer> = {}) => parse(layer, (s) => s.replace(new RegExp(`\t\t"${name}" : \\S+ ,?\n`), "\n"));
  assert.equal(parse({}, (s) => s.replace("VOP 0", "VOP 7")), "none");
  assert.equal(parse({}, (s) => s.replace("plane 4 -", "plane 3 -")), "none");
  assert.equal(parse({}, (s) => s.replace("vop_id: 0", "vop_id: 7")), "none");
  for (const name of ["video_crop_hoffset", "video_crop_voffset"]) assert.equal(without(name, { crop: [40, 8, 1360, 1064] }), "none", name);
  assert.equal(parse({ w: 5000, stride: 5120 }), "none");
  assert.equal(parse({ stride: 9000 }), "none");
  for (const text of Object.values(contract.display).filter((v) => String(v).startsWith("/proc"))) {
    const root = mkdtempSync(join(TMP, "root-"));
    putVideo(root, { w: 32, h: 4, stride: 64 }, Buffer.alloc(128));
    rmSync(join(root, text as string));
    assert.equal(f.ask({ TG_ROOT: root }, ["panel"])[0], "none", String(text));
  }
});

test("whether there is a video layer is asked ten times a second, where its picture is each time", () => {
  const root = mkdtempSync(join(TMP, "root-")), l = { w: 32, h: 4, stride: 64 };
  putVideo(root, l, Buffer.alloc(128));
  const plane = join(root, contract.display.plane);
  // looks, then the layer's text goes: looks at once, and after so many ms
  assert.equal(f.ask({ TG_ROOT: root }, ["panel_later", [30, 150], plane])[0], "seen seen none");
});

test("another display's registers are not taken for the panel's", () => {
  assert.equal(parse({}, (s) => s.replace(/\t\t"video_res_hsize" : 1440 ,\n/, "")), "none");
});

test("memory that cannot be mapped is not read", () => {
  process.env.FAULT_MMAP = "1";
  try { assert.equal(panel({}, true), "unread"); } finally { delete process.env.FAULT_MMAP; }
});

test("a part of the picture can be read, but nothing beside it", () => {
  assert.equal(panel({}, true, [30, 1, 2, 3]), "4 6 8");
  assert.equal(panel({}, true, [30, 1, 3, 3]), "unread");
  assert.equal(panel({}, true, [0, 2, 1, 3]), "unread");
  for (const part of [[-1, 0, 2, 2], [0, -1, 2, 2], [0, 0, 2, 0]]) assert.equal(panel({}, true, part), "unread", part.join());
});

test("the whole picture is read at half its size, or not at all", () => {
  const root = mkdtempSync(join(TMP, "half-"));
  putVideo(root, { address: 0x23a00410, w: 6, h: 4, stride: 64 }, Buffer.from([1, 3, 5, 7, 9, 11, ...Array(6).fill(99), 20, 22, 24, 26, 28, 30, ...Array(6).fill(99)]));
  assert.equal(f.ask({ TG_ROOT: root }, ["panel_half"])[0], "2 6 10 21 25 29");
  assert.equal(f.ask({ TG_ROOT: root, FAULT_MMAP: "1" }, ["panel_half"])[0], "unread");
});

test("without the memory there is nothing to open", () => assert.equal(panel({}, false), "closed"));

const log = (root: string) => textOf(join(root, device.paths.log, device.files.log));
/** Goggles whose memory list says this, or that have none, and a picture at an address. */
function listed(iomem: string | null, address: number) {
  const root = mkdtempSync(join(TMP, "listed-")), list = join(root, contract.memory.ranges);
  mkdirSync(join(root, device.paths.log), { recursive: true });
  putVideo(root, { w: 32, h: 4, stride: 64, address }, Buffer.alloc(128, 1));
  if (iomem === null) rmSync(list); else writeFileSync(list, iomem);
  return root;
}

test("a picture that is not in the goggles' memory is none, is never read, and the log says so once", () => {
  const root = listed("00000000-0fffffff : System RAM\n", 0x23a00000), refused = / E whoopgates.*the picture is not in the goggles' memory: 23a00000 to 23a000ff/g;
  assert.equal(f.ask({ TG_ROOT: root }, ["panel"])[0], "none");
  assert.equal(log(root).match(refused)?.length, 1);
  const again = listed("00000000-0fffffff : System RAM\n", 0x23a00000);
  assert.equal(f.ask({ TG_ROOT: again }, ["panel_later", [1, 1], "/none"])[0], "none none none");
  assert.equal(log(again).match(refused)?.length, 1);
});

test("a picture that only begins in the memory is none either", () => {
  assert.equal(f.ask({ TG_ROOT: listed("00000000-23a000ff : System RAM\n", 0x23a00000) }, ["panel"])[0], "32 32 32 32");
  assert.equal(f.ask({ TG_ROOT: listed("00000000-23a000fe : System RAM\n", 0x23a00000) }, ["panel"])[0], "none");
});

test("without the list of what is memory nothing is read, and the log says why", () => {
  for (const iomem of [null, "", "f3000000-f3057fff : f3000000.e3t-camera raw_fe_base\n"]) {
    const root = listed(iomem, 0x23a00000);
    assert.equal(f.ask({ TG_ROOT: root }, ["panel"])[0], "closed", String(iomem));
    assert.match(log(root), / E whoopgates.*it is not known what is memory/);
  }
});
