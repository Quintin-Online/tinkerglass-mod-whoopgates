// The race while the gates are shown, on a fake goggles tree: with these switches and this track saved.
import { mkdirSync, mkdtempSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import device from "../../../../contract/device.json" with { type: "json" };
import contract from "../../contract.json" with { type: "json" };
import { textOf } from "./files.ts";
import type { Flight } from "./flight.ts";
import { putSchema } from "./unit.ts";

export type Cmd = [string, ...(string | number[])[]];
const DATA = "/data-dir";
type Switches = { learn?: number; game?: string; laps?: number; time?: number; numbers?: number; debug?: number };

/** records: what that file has. */
export function racingGoggles(f: Flight, tmp: string, on: Switches = {}, track?: number[], records?: string) {
  const root = mkdtempSync(join(tmp, "goggles-")), config = join(root, device.paths.config), data = join(root, DATA), conf = join(config, "whoopgates.conf"), popup = join(root, device.paths.run, device.files.popup);
  for (const d of [config, data, join(root, device.paths.log), dirname(popup)]) mkdirSync(d, { recursive: true });
  const set = (values: Record<string, number | string>) => Object.entries(values).map(([k, v]) => k + "=" + v + "\n").join("");
  writeFileSync(conf, set(on));
  const file = join(data, contract.store.track), best = join(data, contract.store.records);
  if (track) writeFileSync(file, track.join(" ") + "\n");
  if (records !== undefined) writeFileSync(best, records);
  const env = { TG_ROOT: root, ...putSchema(root) };
  return { root, data, conf, popup, ask: (...cmds: Cmd[]) => f.ask(env, ["racing", [on.debug ?? 0], data], ...cmds, ["racing_close"]).slice(1, -1),
           saved: () => textOf(file), records: () => textOf(best), settings: () => readFileSync(conf, "utf8"), log: () => textOf(join(root, device.paths.log, device.files.log)) };
}

export const fly = (ms: number, ...markers: number[]): Cmd => ["racing_fly", [ms, ...markers]], shows = (ms: number): Cmd => ["racing_shows", [ms]], see = (ms: number): Cmd => ["racing_see", [ms]];
