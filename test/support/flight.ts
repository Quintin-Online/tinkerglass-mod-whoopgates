// The flight tests' driver (flight.c): commands in, numbers out.
import { ask, buildFlight, buildSwing, places } from "./unit.ts";

export type Lens = [fx: number, fy: number, cx: number, cy: number, k1: number, k2: number];
/** A 1440 x 1080 picture of a wide lens, about what a DJI O4 shows. */
export const LENS: Lens = [860, 850, 730, 530, -0.03, 0.004];
export const rad = (degrees: number) => degrees * Math.PI / 180;

/** What wg_calibration_see says (src/lens/calibrate.h). */
export const TODO = { SHOW_PAGE: 0, CLOSER: 1, FURTHER: 2, LEFT: 3, RIGHT: 4, UP: 5, DOWN: 6, SLOWER: 7, TILT: 8, TAKEN: 9 };
/** The calibration page once round the picture, as a hand would: places of a picture divided in 3 x 3, the corners first. */
export const ROUND = [0, 2, 8, 6, 1, 7, 3, 5, 4];
/** The page's pose in the middle of such a place, far mm away, tilted another way in each. */
export function pagePose([fx, fy]: Lens, [w, h]: [number, number], place: number, far: number, tilt: number): number[] {
  const x = (place % 3 - 1) / 3 * w / fx, y = (Math.floor(place / 3) - 1) / 3 * h / fy;
  return [-y + (place % 2 ? tilt : -tilt), x + tilt * (place % 3 - 1), 0.05 * place, far * Math.sin(x) * Math.cos(y), far * Math.sin(y), far * Math.cos(x) * Math.cos(y)];
}

type Cmd = [string, ...(number[] | string)[]];
class Driver {
  readonly bin: string;
  constructor(bin: string) { this.bin = bin; }
  /** The answers to commands, each a name and its fields. */
  ask(...cmds: Cmd[]): string[];
  ask(env: Record<string, string>, ...cmds: Cmd[]): string[];
  ask(first: Record<string, string> | Cmd, ...more: Cmd[]): string[] {
    const [env, cmds] = Array.isArray(first) ? [{}, [first, ...more]] : [first, more];
    return ask(this.bin, env, ...cmds.map(([name, ...fields]) => [name, ...fields.map((f) => typeof f === "string" ? f : f.join(" "))]));
  }
  numbers(...cmd: Cmd): number[] {
    const [said] = this.ask(cmd);
    if (!/^[-0-9. e+]+$/.test(said)) throw new Error(`${cmd[0]}: ${said}`);
    return said.split(" ").map(Number);
  }
}
export class Flight extends Driver {
  constructor() { super(buildFlight()); }
  /** The marker of a gate, "circle medium green right". */
  marker(gate: string): number { return this.numbers("number", places(gate))[0]; }
}
/** The driver of swing.c: how the camera turned. */
export class Swing extends Driver { constructor() { super(buildSwing()); } }

export function near(got: number[], want: number[], off: number, what = ""): void {
  if (got.length !== want.length || got.some((v, i) => !(Math.abs(v - want[i]) <= off))) throw new Error(`${what} got ${got.join(" ")}, want ${want.join(" ")} within ${off}`);
}
