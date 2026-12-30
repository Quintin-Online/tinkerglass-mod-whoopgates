// The display driver's texts, /proc/display/regcfg and /proc/display/plane, cut down from the platform's own
// sample (host/core/test/screen.test.ts). Addresses in regcfg are in 16-byte units.
import { closeSync, fstatSync, ftruncateSync, mkdirSync, openSync, renameSync, writeFileSync, writeSync } from "node:fs";
import { dirname, join } from "node:path";
import contract from "../../contract.json" with { type: "json" };

export interface Layer { panel: [number, number]; w: number; h: number; stride: number; address: number; x: number; y: number; crop?: [number, number, number, number]; on: boolean; format: string; /** the place of DJI's menus, plane 5; -1: the display has dropped them; null: they are off */ ui: number | null }

export function displayTexts(some: Partial<Layer>): { regcfg: string; plane: string } {
  const l: Layer = { panel: [1920, 1080], w: 1440, h: 1080, stride: 1536, address: 0x23a00000, x: 240, y: 0, on: true, format: "yuv420sp-8", ui: 2, ...some };
  const regs = {
    frame_fmt0_vactive: l.panel[1], frame_fmt0_hactive: l.panel[0], video_fmt_fmt: 29, video_res_vsize: l.h, video_res_hsize: l.w,
    video_rd_y_y_addr_addr: l.address / 16, video_rd_u_u_addr_addr: (l.address + l.stride * l.h) / 16, video_y_stride_stride: l.stride, video_uv_stride_stride: l.stride,
    video_crop_en: l.crop ? 1 : 0, video_crop_hoffset: l.crop?.[0] ?? 0, video_crop_voffset: l.crop?.[1] ?? 0, video_crop_size_h: l.crop?.[2] ?? 0, video_crop_size_v: l.crop?.[3] ?? 0,
    gfx_rd_y_y_addr_addr: "[ 50947328,48323840]", video_offset_voffset: l.y, video_offset_hoffset: l.x,
  };
  const body = Object.entries(regs).map(([k, v]) => `\t\t"${k}" : ${v} ,`).join("\n");
  return {
    regcfg: `================vop_id: 0===============\n{\n\t"lcdc" : {\n${body}\n\t}\n}\n================vop_id: 1===============\n{\n\t"lcdc" : {\n\t\t"frame_fmt0_hactive" : 640 ,\n\t\t"video_res_hsize" : 640 ,\n\t}\n}\n`,
    plane: `VOP 0 - vop_lcdc0:\n\tplane 4 - video:\n\t\tstatus   : user enabled, actually ${l.on ? "enabled" : "disabled"}, src: offline\n\t\tframe    : res: ${l.w}x${l.h}, fmt: ${l.format}, idx: 32427, phy: 0x23554000\n\t\tblending : pos: ${l.x}-${l.y}, order: 0, alpha: 255, alg: 0\n` +
      `\tplane 5 - gfx0:\n\t\tstatus   : user enabled, actually ${l.ui === null ? "disabled" : "enabled"}, src: offline\n\t\tframe    : res: 1920x1080, fmt: argb8888, idx: 0, phy: 0x30965000\n\t\tblending : pos: 0-0, order: ${l.ui ?? 2}, alpha: pixel, alg: 0\nVOP 1 - vop_lcdc1:\n\tplane 4 - video:\n\t\tstatus   : user enabled, actually enabled, src: offline\n\t\tframe    : res: 640x480, fmt: yuv420sp-8, idx: 1, phy: 0x1000\n`,
  };
}

/** /proc/iomem of the goggles (01.00.1600, 2026-12-28), cut down. */
export const IOMEM = `00000000-3b9fffff : System RAM
  00080000-00edffff : Kernel code
  01e00000-029fffff : Crash kernel
  1fed0000-3b9fffff : reserved
f0586000-f0586fff : ff211000.illegal_address_monitor illegal_address_monitor@ff211000
f3000000-f3057fff : f3000000.e3t-camera raw_fe_base
f9000000-f9007fff : usb@f9000000
  f9000000-f9007fff : xhci-hcd.3.auto usb@f9000000
ff211000-ff211fff : ff211000.illegal_address_monitor illegal_address_monitor@ff211000
`;

/** Makes the goggles below root show a picture, w x h bytes; without one there is no memory to read. */
export function putVideo(root: string, some: Partial<Layer>, picture?: Buffer): void {
  const l = { address: 0x23a00000, w: 1440, h: 1080, stride: 1536, ...some }, { regcfg, plane } = displayTexts(l);
  mkdirSync(join(root, "dev"), { recursive: true });
  if (picture) putMemory(join(root, "dev/mem"), l, picture);
  for (const [path, text] of [[contract.memory.ranges, IOMEM], [contract.display.regcfg, regcfg], [contract.display.plane, plane]]) {
    mkdirSync(dirname(join(root, path)), { recursive: true });
    writeFileSync(join(root, path) + ".part", text);
    renameSync(join(root, path) + ".part", join(root, path));
  }
}

/** Before the texts tell of it, and never smaller: a program may still read the picture before. */
function putMemory(path: string, l: { address: number; w: number; h: number; stride: number }, picture: Buffer): void {
  const fd = openSync(path, "a+"), rows = Buffer.alloc(l.stride * l.h, 99);
  closeSync(fd);
  const rw = openSync(path, "r+");
  for (let y = 0; y < l.h; y++) picture.copy(rows, y * l.stride, y * l.w, (y + 1) * l.w);
  ftruncateSync(rw, Math.max(fstatSync(rw).size, Math.ceil((l.address + rows.length) / 4096) * 4096));
  writeSync(rw, rows, 0, rows.length, l.address);
  closeSync(rw);
}
