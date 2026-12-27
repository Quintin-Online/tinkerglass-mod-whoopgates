// The gates chosen on the mod's page in the web app, and how the goggles save their sheets (src/sheets.c).
import type { PanelClient } from "#tg/panel";
import contract from "../contract.json" with { type: "json" };
import mod from "../mod.json" with { type: "json" };

const { shapes, sizes, colours, sides, alike: ALIKE } = contract.gate;
export interface Gate { shape: string; size: string; colour: string; side: string }

/** The i-th new gate, as the goggles' Design gates screen has it (src/course/course.c, wg_course_fill): the next colour, then the next shape, size and side. */
export function fresh(i: number): Gate {
  const next = (words: string[]) => { const word = words[i % words.length]; i = Math.floor(i / words.length); return word; };
  const colour = next(colours), shape = next(shapes), size = next(sizes), side = next(sides);
  return { shape, size, colour, side };
}

/** Whether more gates look the same than have AprilTags of their own. */
export function tooAlike(gates: Gate[]): boolean {
  const seen = new Map<string, number>();
  for (const { shape, size, colour, side } of gates) {
    const look = [shape, size, colour, side].join(" ");
    seen.set(look, (seen.get(look) ?? 0) + 1);
  }
  return Math.max(0, ...seen.values()) > ALIKE;
}

/** As src/print/request.h has it. */
const request = (gates: Gate[], paper: string) =>
  paper + " " + gates.map((g) => [shapes.indexOf(g.shape), sizes.indexOf(g.size), colours.indexOf(g.colour), sides.indexOf(g.side)].join(" ") + ";").join("") + "\n";

const [SAVED, ...REFUSALS] = contract.page.answers;
const WHY = ["No microSD card. Put one in the goggles and try again.", "The card is full. Nothing was saved.", "The card could not be written. Nothing was saved.",
  "Not enough memory on the goggles for the sheets.", "The goggles did not understand the gates. Install Whoop Gates again."];

export type Answer = { file: string } | { problem: string };
function told(line: string): Answer {
  if (line.startsWith(SAVED + " ")) return { file: line.slice(SAVED.length + 1) };
  return { problem: WHY[REFUSALS.indexOf(line)] ?? `The goggles said: ${line}.` };
}

type Goggles = Pick<PanelClient, "launch"> & { stream: PanelClient["stream"] };
async function hear(stream: Goggles["stream"]): Promise<string> {
  for (let said = "";;) {
    said += new TextDecoder().decode(await stream.recv());
    if (said.endsWith("\n")) return said.slice(0, -1);
  }
}

/** Has the goggles make the sheets and put them on the microSD card: the file's name, or what went wrong. */
export async function save({ launch, stream }: Goggles, gates: Gate[], paper: string): Promise<Answer> {
  try {
    const { pid } = await launch(mod.menu.findIndex((m) => m.run === "sheets"));
    try {
      await stream.open({ pid });
      await stream.send(new TextEncoder().encode(request(gates, paper)));
      return told(await hear(stream));
    } finally { await stream.close(); }
  } catch (e) {
    return { problem: `The goggles did not answer: ${e instanceof Error ? e.message : String(e)}.` };
  }
}
