// The overlay's units on a fake goggles tree: what they answer, what they left there, and which calls they made.
import { mkdirSync, mkdtempSync } from "node:fs";
import { join } from "node:path";
import device from "../../../../contract/device.json" with { type: "json" };
import { textOf } from "./files.ts";
import type { Flight } from "./flight.ts";
import { putAr } from "./unit.ts";

export type Cmd = [string, ...(number[] | string)[]];
export const AR = "dji.arhome_service";

/** Asks on goggles whose AR service runs; props: other ones. */
export function onGoggles(f: Flight, tmp: string, env: Record<string, string>, cmds: Cmd[], props: Record<string, string> = {}) {
  const root = mkdtempSync(join(tmp, "goggles-")), pane = join(root, "pane"), calls = join(root, "calls"), log = join(root, device.paths.log);
  mkdirSync(log, { recursive: true });
  putAr(root, props);
  const said = f.ask({ TG_ROOT: root, WG_PANE: pane, HAL_CALLS: calls, ...env }, ...cmds);
  return { said, pane, ar: textOf(join(root, "props", AR)), calls: textOf(calls).split("\n"), log: textOf(join(log, device.files.log)) };
}
