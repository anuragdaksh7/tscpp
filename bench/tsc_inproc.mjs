import { createRequire } from "node:module";
import { readFileSync } from "node:fs";
import { typescriptDir } from "./tsdir.mjs";
import path from "node:path";

const [mode, file, iterArg] = process.argv.slice(2);
const iterations = Number(iterArg ?? 1);
const tsPath = path.join(typescriptDir(), "lib", "typescript.js");
const ts = createRequire(import.meta.url)(tsPath);

const source = readFileSync(file, "utf8");
const fileName = path.resolve(file);
const options = {
  target: ts.ScriptTarget.ES2022,
  module: ts.ModuleKind.None,
  noEmitOnError: false,
  types: [],
  skipLibCheck: true,
};

const libCache = new Map();
function makeHost(noLib) {
  const host = ts.createCompilerHost(options, true);
  const out = {};
  host.getSourceFile = (name, languageVersion) => {
    if (path.resolve(name) === fileName) return ts.createSourceFile(name, source, languageVersion, true);
    if (noLib) return undefined;
    let text = libCache.get(name);
    if (text === undefined) { text = ts.sys.readFile(name) ?? ""; libCache.set(name, text); }
    return ts.createSourceFile(name, text, languageVersion, true);
  };
  host.writeFile = (name, text) => { out.js = text; };
  host.fileExists = (name) => path.resolve(name) === fileName || (!noLib && ts.sys.fileExists(name));
  host.readFile = (name) => (path.resolve(name) === fileName ? source : ts.sys.readFile(name));
  return { host, out };
}

const runners = {
  transpile() {
    return ts.transpileModule(source, { compilerOptions: options }).outputText;
  },
  "check-nolib"() {
    const { host, out } = makeHost(true);
    const program = ts.createProgram([fileName], { ...options, noLib: true }, host);
    const sf = program.getSourceFile(fileName);
    const diags = [...program.getSyntacticDiagnostics(sf), ...program.getSemanticDiagnostics(sf)];
    if (diags.length) throw new Error(ts.flattenDiagnosticMessageText(diags[0].messageText, "\n"));
    program.emit(sf);
    return out.js;
  },
  "check-lib"() {
    const { host, out } = makeHost(false);
    const program = ts.createProgram([fileName], options, host);
    const sf = program.getSourceFile(fileName);
    const diags = [...program.getSyntacticDiagnostics(sf), ...program.getSemanticDiagnostics(sf)];
    if (diags.length) throw new Error(ts.flattenDiagnosticMessageText(diags[0].messageText, "\n"));
    program.emit(sf);
    return out.js;
  },
};

const run = runners[mode];
if (!run) throw new Error(`unknown mode ${mode}`);

const times = [];
for (let i = 0; i < iterations; i++) {
  const t0 = process.hrtime.bigint();
  run();
  times.push(Number(process.hrtime.bigint() - t0) / 1e6);
}
const sorted = [...times].sort((a, b) => a - b);
console.log(JSON.stringify({ mode, iterations, first: times[0], median: sorted[Math.floor(sorted.length / 2)], min: sorted[0] }));
