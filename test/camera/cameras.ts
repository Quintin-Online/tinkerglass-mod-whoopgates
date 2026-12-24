// The drone cameras sight.c simulates. Angles: dji.com/o4-air-unit/specs (O4, O4 Pro), BetaFPV's pages (O4
// Wide, C03), taken as corner to corner. good: a clean picture (digital: noise in steps of 255; analog: carrier
// over noise in dB, 26 is the "strong" stream of the Analog FPV mod's own test); poor: worse ones.
export const CAMERAS = [
  { name: "DJI O4", args: ["digital", "117.6"], good: "0", poor: ["25"] },
  { name: "DJI O4 Pro", args: ["digital", "155"], good: "0", poor: ["25"] },
  { name: "DJI O4 Wide", args: ["digital", "159"], good: "0", poor: ["25"] },
  { name: "BetaFPV C03, analog", args: ["analog", "160"], good: "26", poor: ["16", "10", "6"] },
];
