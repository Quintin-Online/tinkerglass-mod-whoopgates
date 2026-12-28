// Files that a program under test makes, replaces and removes while a test looks at them.
import { readFileSync } from "node:fs";

/** What is in it now; undefined: it is not there. */
export function contentOf(path: string): Buffer | undefined {
  try {
    return readFileSync(path);
  } catch (e) {
    if ((e as NodeJS.ErrnoException).code === "ENOENT") return undefined;
    throw e;
  }
}

/** The same as text; "": it is not there. */
export const textOf = (path: string): string => contentOf(path)?.toString() ?? "";
