import { existsSync } from "node:fs";
import { execSync } from "node:child_process";
import path from "node:path";

export function typescriptDir() {
  if (process.env.TS_DIR) return process.env.TS_DIR;
  const candidates = process.env.PATH.split(path.delimiter).map((d) => path.join(d, "node_modules", "typescript"));
  candidates.push(path.join(execSync("npm root -g", { encoding: "utf8" }).trim(), "typescript"));
  const found = candidates.find((d) => existsSync(path.join(d, "lib", "tsc.js")));
  if (!found) throw new Error("typescript not found; set TS_DIR to its package directory");
  return found;
}
