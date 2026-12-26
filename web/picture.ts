// The small picture of a gate and its AprilTag on the mod's page: a sketch, not to the scale the goggles draw it in.
import contract from "../contract.json" with { type: "json" };
import type { Gate } from "./gates.ts";

const { shapes, sizes, colours, rgb, openings_mm } = contract.gate;
const TAG = 220, GAP = 80, FOOT = 60, ROUND = 90;

const line = (points: [number, number][]) => points.map(([x, y], i) => `${i ? "L" : "M"}${x.toFixed(1)} ${y.toFixed(1)}`).join("");
/** n equal sides, flat at the top, r from the middle. */
const sides = (n: number, r: number) => line(Array.from({ length: n }, (_, i) => {
  const a = -Math.PI / 2 + Math.PI / n + 2 * Math.PI * i / n, corner = r / Math.cos(Math.PI / n);
  return [corner * Math.cos(a), corner * Math.sin(a)];
})) + "Z";

const outlines: Record<string, (r: number) => string> = {
  square: (r) => `M${ROUND - r} ${-r}H${r - ROUND}A${ROUND} ${ROUND} 0 0 1 ${r} ${ROUND - r}V${r - ROUND}A${ROUND} ${ROUND} 0 0 1 ${r - ROUND} ${r}H${ROUND - r}A${ROUND} ${ROUND} 0 0 1 ${-r} ${r - ROUND}V${ROUND - r}A${ROUND} ${ROUND} 0 0 1 ${ROUND - r} ${-r}Z`,
  circle: (r) => `M${-r} 0A${r} ${r} 0 0 1 ${r} 0A${r} ${r} 0 0 1 ${-r} 0Z`,
  arch: (r) => `M${-r - FOOT} ${r}L${-r} ${r - FOOT}V0A${r} ${r} 0 0 1 ${r} 0V${r - FOOT}L${r + FOOT} ${r}`,
  hexagon: (r) => sides(6, r),
  octagon: (r) => sides(8, r),
};

/** The gate's line round 0, 0, where its AprilTag is, and the middle of both. */
export function picture({ shape, size, colour, side }: Gate) {
  if (!shapes.includes(shape) || !(shape in outlines)) throw new Error(`no picture of a ${shape}`);
  const r = openings_mm[sizes.indexOf(size)] / 2, far = r + GAP + TAG / 2;
  const [x, y] = { left: [far, 0], right: [-far, 0], above: [0, far], below: [0, -far] }[side]!;
  return { path: outlines[shape](r), colour: "#" + rgb[colours.indexOf(colour)], tag: { x, y, size: TAG }, middle: { x: x / 2, y: y / 2 } };
}
