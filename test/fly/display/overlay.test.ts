// overlay.c: what is drawn goes to the panel, and what is told of a race fits what is beside the picture.
import assert from "node:assert/strict";
import { readFileSync, rmSync } from "node:fs";
import { linuxC } from "../../../../../host/testing.ts";
import { tmpDir } from "../../../../../host/leftovers.ts";
import { Flight } from "../../support/flight.ts";
import { onGoggles } from "../../support/layer.ts";
import { buildDisplay } from "../../support/unit.ts";

const { after, before, test } = linuxC;
const TMP = tmpDir("whoopgates-overlay-");
let f: Flight, display = "";
before(() => { f = new Flight(); display = buildDisplay(); });
after(() => rmSync(TMP, { recursive: true, force: true }));

test("three races are told in the bar beside a 4:3 picture, one over a 16:9 picture", () => {
  const boxes = (from: number) => {
    const { said, pane } = onGoggles(f, TMP, { LD_LIBRARY_PATH: display }, [["overlay", [from]]]), px = readFileSync(pane), lit = (y: number) => px.readUInt32LE(4 * (y * 1920 + 120)) !== 0;
    assert.deepEqual(said, ["0"]);
    return Array.from({ length: 1079 }, (_, y) => y).filter((y) => !lit(y) && lit(y + 1)).length;
  };
  assert.deepEqual([boxes(240), boxes(0)], [3, 1]);
});

/** What the driver says of a film's pictures (flight.c, scene). */
const film = (command: string, pictures: string, wide = 1920, env = {}) => onGoggles(f, TMP, { LD_LIBRARY_PATH: display, ...env }, [[command, [wide], pictures]]).said[0];

test("boxes beside the picture that tell the same are neither drawn nor copied again, but for the lap's, whose time runs", () => {
  // each picture is shown as new, then for the lap, the times and the first race whether the pixel is still on the canvas, and whether it came to the panel
  for (const same of ["t", "n"]) assert.equal(film("overlay_film", `r===m${same}?`)?.trim(), "1111100 10 10", same);
});

test("when something else is told they are drawn anew", () => {
  for (const other of ["b", "r", "9", "-=", "x=", "o"]) assert.match(film("overlay_film", `r===m${other}?`)!, /1{5,}00 00 00 $/, other);
});

test("each picture is as if all of it were drawn from nothing, whatever was told before", () => {
  const pictures = "=t=rt=btr=t9t=r4=t6=tr4t-=t=-x=tx-=tb=o=trbt=9-4=x9=4r=nt=w=nt4=e=t=e=9e=te4e=-=e=c=cc=t9c=w=c=4h=t=h=hh9h=h4h-=x=hy=r=t=h=y=r=l=L=ll-LL-=xLx=9l=L4=k=K=rkkK=-K=tk9k=K4=";
  assert.equal(film("overlay_film", pictures), "1".repeat(pictures.length));
});

test("under a window as large as the panel the boxes beside the picture stay, all of them", () => {
  // as before: the lap's box, the times' and the first race's
  assert.equal(film("overlay_film", "r==WWW"), "111111");
});

test("so it is with a gate's glow up to the picture's sides, also where a box and the picture share a tile", () => {
  const pictures = "=t=rt==btr=t=9t=r=4=t=6=tr=b=t4t=r=6=9==4==n=w=t=b==4=w=9=e=t=4=e=e=6=w=e=4=h=hh=t=6=h=w=hh=4ry=h=t=9=4=yh=";
  for (const wide of [1920, 1909]) assert.equal(film("glow_film", pictures, wide), "1".repeat(pictures.length), `${wide}`);
});

test("so it is when the display is late now and then, so that a buffer was not used for a while", () => {
  // the display leaves out the pictures it skips, and does not give their buffers back at once
  for (const apart of Array.from({ length: 9 }, (_, i) => i + 1)) for (const how of ["b", "b=", "bb=", "br", "brr"]) {
    const second = 2 + apart, pictures = `r${how.repeat(second)}`.slice(0, second + 6), shown = film("glow_film", pictures, 512, { HAL_SKIPS: `,2,${second},` })!;
    assert.equal([...shown].filter((_, i) => i !== 1 && i !== second - 1).join(""), "1".repeat(pictures.length - 2), `${how} ${apart}: ${shown}`);
  }
});
