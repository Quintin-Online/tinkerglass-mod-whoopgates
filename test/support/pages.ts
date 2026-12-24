// Reads a PDF file of pdf.c back into its pages, in millimetres from the top left.
export interface Box { x: number; y: number; w: number; h: number }
export interface Page { width: number; height: number; boxes: Box[]; texts: { x: number; y: number; size: number; text: string }[] }

export const streams = (file: string) => [...file.matchAll(/\/Length (\d+) >>\nstream\n([\s\S]*?)\nendstream/g)].map((m) => ({ says: Number(m[1]), body: m[2] }));

export function pages(file: string): Page[] {
  const mm = (pt: string) => Number(pt) * 25.4 / 72, bodies = streams(file);
  return [...file.matchAll(/\/MediaBox \[0 0 (\S+) (\S+)\]/g)].map(([, w, h], i) => {
    const width = mm(w), height = mm(h), { body } = bodies[i];
    return { width, height,
      boxes: [...body.matchAll(/^(\S+) (\S+) (\S+) (\S+) re$/gm)].map((b) => ({ x: mm(b[1]), y: height - mm(b[2]) - mm(b[4]), w: mm(b[3]), h: mm(b[4]) })),
      texts: [...body.matchAll(/^BT \/F1 (\S+) Tf (\S+) (\S+) Td \((.*)\) Tj ET$/gm)].map((t) => ({ size: mm(t[1]), x: mm(t[2]), y: height - mm(t[3]), text: t[4] })) };
  });
}
