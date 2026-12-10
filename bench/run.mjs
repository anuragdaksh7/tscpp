import { spawnSync } from "node:child_process";
import { mkdirSync, writeFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { generate } from "./gen.mjs";
import { typescriptDir } from "./tsdir.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const exe = path.join(root, "build-bench", process.platform === "win32" ? "tscpp_bench.exe" : "tscpp_bench");
const tscJs = path.join(typescriptDir(), "lib", "tsc.js");
const outDir = process.env.BENCH_OUT ?? path.join(root, "build-bench", "workloads");
mkdirSync(outDir, { recursive: true });

const sizes = (process.env.UNITS ?? "1,10,100,1000,10000").split(",").map(Number);
const cliRuns = Number(process.env.CLI_RUNS ?? 7);

const itersFor = (units) => (units >= 10000 ? 5 : units >= 1000 ? 20 : units >= 100 ? 100 : 300);

function child(cmd, args) {
  const t0 = process.hrtime.bigint();
  const r = spawnSync(cmd, args, { encoding: "utf8" });
  const wall = Number(process.hrtime.bigint() - t0) / 1e6;
  if (r.status !== 0) throw new Error(`${cmd} ${args.join(" ")}\n${r.stdout}${r.stderr}`);
  return { wall, stdout: r.stdout.trim() };
}

const med = (a) => [...a].sort((x, y) => x - y)[Math.floor(a.length / 2)];
const fmt = (n) => (n >= 100 ? n.toFixed(0) : n >= 10 ? n.toFixed(1) : n >= 1 ? n.toFixed(2) : n.toFixed(3));

const rows = [];
for (const units of sizes) {
  const file = path.join(outDir, `w${units}.ts`);
  writeFileSync(file, generate(units));
  const iters = itersFor(units);

  const ours = JSON.parse(child(exe, [file, String(iters), path.join(outDir, `w${units}.ours.js`)]).stdout);
  const inproc = {};
  for (const mode of ["transpile", "check-nolib", "check-lib"]) {
    inproc[mode] = JSON.parse(child("node", [path.join(root, "bench", "tsc_inproc.mjs"), mode, file, String(iters)]).stdout);
  }

  const oursCli = med(Array.from({ length: cliRuns }, () => child(exe, [file, "1"]).wall));
  const tscCli = med(Array.from({ length: cliRuns }, () =>
    child("node", [tscJs, "--target", "ES2022", "--outDir", path.join(outDir, "tsc-out"), "--skipLibCheck", file]).wall));

  rows.push({ units, bytes: ours.bytes, tokens: ours.tokens, ours, inproc, oursCli, tscCli });
}

console.log("\nIn-process, warm (median ms per compile of one file; lower is better)");
console.log("units | bytes   | tscpp total | tsc transpile | tsc check noLib | tsc check +lib | transpile/tscpp | check-noLib/tscpp");
for (const r of rows) {
  const o = r.ours.total;
  console.log([
    String(r.units).padStart(5), String(r.bytes).padStart(7),
    fmt(o).padStart(11), fmt(r.inproc.transpile.median).padStart(13),
    fmt(r.inproc["check-nolib"].median).padStart(15), fmt(r.inproc["check-lib"].median).padStart(14),
    (r.inproc.transpile.median / o).toFixed(1).padStart(14) + "x",
    (r.inproc["check-nolib"].median / o).toFixed(1).padStart(16) + "x",
  ].join(" | "));
}

console.log("\ntscpp phase breakdown (median ms)");
console.log("units | lex    | parse  | semantic | codegen");
for (const r of rows) {
  console.log([String(r.units).padStart(5), fmt(r.ours.lex).padStart(6), fmt(r.ours.parse).padStart(6), fmt(r.ours.semantic).padStart(8), fmt(r.ours.codegen).padStart(7)].join(" | "));
}

console.log("\nCold, first compile in a fresh process (ms)");
console.log("units | tscpp  | tsc transpile | tsc check noLib | tsc check +lib");
for (const r of rows) {
  console.log([String(r.units).padStart(5), fmt(r.ours.first).padStart(6), fmt(r.inproc.transpile.first).padStart(13), fmt(r.inproc["check-nolib"].first).padStart(15), fmt(r.inproc["check-lib"].first).padStart(14)].join(" | "));
}

console.log(`\nEnd-to-end process wall time, median of ${cliRuns} (ms)`);
console.log("units | tscpp  | tsc CLI | speedup");
for (const r of rows) {
  console.log([String(r.units).padStart(5), fmt(r.oursCli).padStart(6), fmt(r.tscCli).padStart(7), (r.tscCli / r.oursCli).toFixed(1).padStart(6) + "x"].join(" | "));
}
