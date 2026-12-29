// Pictures of a marker's sheet in a room, for a camera that turns: something to see everywhere, so that the turn can be measured.
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { Flight, rad, Swing } from "./flight.ts";

/** What a camera of so many degrees from corner to corner, 1440 x 1080, sees in dir's made-up room once it has turned so many degrees to the side, since it had the marker right ahead, mm away; marked: whether that is there at all. */
export function room(dir: string, { fov, marker, mm }: { fov: number; marker: number; mm: number }, turned: number, marked = true): Buffer {
  const sheet = join(dir, "sheet"), out = join(dir, "room"), focal = Math.hypot(1440, 1080) / rad(fov);
  if (marked) new Flight().ask(["marker_picture", [marker, fov, 0, turned, 0, mm], sheet]);
  new Swing().ask(["room", [focal, rad(turned)], marked ? sheet : "-", out]);
  return readFileSync(out);
}
