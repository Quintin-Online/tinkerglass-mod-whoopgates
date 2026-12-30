// The program on a fake goggles tree, driven button by button as the platform's tg ui does (docs/dev.md, Driving the UI).
import { type ChildProcess, spawn } from "node:child_process";
import { once } from "node:events";
import { mkdirSync, mkdtempSync, readdirSync, readFileSync, symlinkSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { setTimeout as sleep } from "node:timers/promises";
import device from "../../../../contract/device.json" with { type: "json" };
import contract from "../../contract.json" with { type: "json" };
import { textOf } from "./files.ts";
import { PLATFORM } from "./unit.ts";

export async function until<T>(what: string, f: () => T | undefined | false | null): Promise<T> {
  for (const end = Date.now() + 5000; Date.now() < end; await sleep(10)) { const v = f(); if (v) return v; }
  throw new Error(`timed out waiting for ${what}`);
}

const running: Goggles[] = [];
export class Goggles {
  private readonly child: ChildProcess;
  private readonly state: string;
  readonly root: string;
  readonly menu: string;           // where core.menu finds launch requests
  constructor(bin: string, tmp: string, env: Record<string, string | undefined>, args: string[] = [], root = mkdtempSync(join(tmp, "goggles-"))) {
    this.root = root;
    const run = join(root, device.paths.run);
    this.menu = join(run, dirname(device.files.launch));
    for (const d of [join(root, device.paths.log), join(run, dirname(device.files.popup)), this.menu]) mkdirSync(d, { recursive: true });
    writeFileSync(join(run, device.files.ui_state_req), "test");
    this.state = join(run, device.files.ui_state);
    this.child = spawn(bin, args, { stdio: ["pipe", "ignore", "ignore"],
      env: { ...process.env, TG_ROOT: root, TG_UI_KEYS: "-", TG_UI_FONTS: join(PLATFORM, "device/lib/ui/font"), ...env } });
    this.child.stdin!.on("error", () => {});            // keys pressed after the program has ended
    running.push(this);
  }
  press(...keys: string[]) { this.child.stdin!.write(keys.map((k) => k + "\n").join("")); }
  screen(): string { return textOf(this.state); }
  async shows(what: string) {
    try { await until(what, () => this.screen().includes(what)); } catch (e) { throw new Error(`${(e as Error).message} in ${this.screen()}`); }
  }
  over(): boolean { return this.child.exitCode !== null || this.child.signalCode !== null; }
  /** Its exit status, once it has ended. */
  async ended(): Promise<number | null> {
    await until("the program to end", () => this.over());
    return this.child.exitCode;
  }
  /** What core.menu has been asked to start. */
  asked(): string[] { return readdirSync(this.menu).map((f) => readFileSync(join(this.menu, f), "utf8")); }
  stop(signal: NodeJS.Signals = "SIGTERM") { this.child.kill(signal); }
  async off() { this.child.kill("SIGKILL"); await this.ended(); }
}

/** The Analog FPV mod's service runs on the goggles below root: its lock is held; with -s only its menu looks whether it does, and shares it. Returns what stops it. */
export async function analogOn(root: string, how: "-x" | "-s" = "-x"): Promise<() => Promise<void>> {
  const lock = join(root, device.paths.analog_dir, contract.analog.lock);
  mkdirSync(dirname(lock), { recursive: true });
  const service = spawn("flock", [how, lock, "sh", "-c", "echo held; exec cat"], { stdio: ["pipe", "pipe", "inherit"] });
  const over = once(service, "close");
  await Promise.race([once(service.stdout, "data"), over.then(() => { throw new Error("the lock is not held"); })]);
  return async () => { service.stdin.end(); await over; };
}

/** What is where the goggles below root mount the microSD card. */
export function putCard(root: string, slot: string): void {
  const at = join(root, contract.card.path);
  mkdirSync(dirname(at), { recursive: true });
  symlinkSync(slot, at);
}

/** Ends every program a test has left running. */
export async function allOff() { for (const g of running.splice(0)) await g.off(); }

/** What tinkerglass's file of its menu, or of another of its windows, begins with (device/sdk/tg_popup.h, tg_popup_hdr), for one there. */
export const popupAt = (x: number, y: number, w: number, h: number) => { const b = Buffer.alloc(40); b.writeUInt32LE(0x32504754); [2, x, y, w, h].forEach((v, i) => b.writeInt32LE(v, 4 + 4 * i)); return b; };
