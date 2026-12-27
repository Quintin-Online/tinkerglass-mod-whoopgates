// ar.c: DJI's AR service, against a stand-in for Android's properties.
import assert from "node:assert/strict";
import { rmSync } from "node:fs";
import { linuxC } from "../../../../../../host/testing.ts";
import { tmpDir } from "../../../../../../host/leftovers.ts";
import { Flight } from "../../../support/flight.ts";
import { AR, type Cmd, onGoggles } from "../../../support/layer.ts";

const { after, before, test } = linuxC;
const TMP = tmpDir("whoopgates-ar-");
let f: Flight;
before(() => { f = new Flight(); });
after(() => rmSync(TMP, { recursive: true, force: true }));
const STOP: Cmd = ["ar", [40, 0]], START: Cmd = ["ar_start"];
const goggles = (env: Record<string, string>, cmds: Cmd[], props = {}) => onGoggles(f, TMP, env, cmds, props);

test("the AR service is stopped, and started again after", () => {
  assert.deepEqual([goggles({}, [STOP]).ar, goggles({}, [STOP, START]).ar], ["0", "1"]);
});

test("a service another mod has stopped is left to that mod, one a killed run of ours has stopped is not", () => {
  const stopped = { [AR]: "0", "init.svc.dji_arhome": "stopped" };
  assert.equal(goggles({}, [STOP, START], stopped).ar, "0");
  assert.equal(goggles({}, [["ar", [40, 1]], START], stopped).ar, "1");
});

test("a service that cannot be told, stopped or waited for is said to be", () => {
  const ar = (env: Record<string, string>, props = {}) => { const g = goggles(env, [STOP], props); return [g.said[0], g.log.match(/(cannot tell|cannot stop|does not stop)/)?.[0]]; };
  assert.deepEqual(ar({}, { [AR]: "" }), ["-1", "cannot tell"]);
  assert.deepEqual(ar({ PROP_REFUSED: "0" }), ["-1", "cannot stop"]);
  assert.deepEqual(ar({ AR_STUCK: "1" }), ["-1", "does not stop"]);
  assert.match(goggles({ PROP_REFUSED: "1" }, [STOP, START]).log, /cannot start DJI's AR service again/);
});
