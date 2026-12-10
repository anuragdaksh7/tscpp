# tscpp

A compiler for a small subset of TypeScript, written in C++23. It lexes, parses and type-checks TypeScript source and emits JavaScript.

## Pipeline

`lexer` → `parser` → `semantic analyzer` → `JS generator`

An IR layer (`src/ir`) with a generator, optimizer, verifier and printer also exists.

## Supported subset

- Declarations: `let`, `const`, `function`
- Types: `number`, `string`, `boolean`, `void`, `any`
- Statements: `return`, `if` / `else`, `while`
- Expressions: literals, identifiers, function calls, assignment, arithmetic and comparison operators

## Build

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Benchmark

Compares tscpp against the installed `tsc` (`npm i -g typescript`) on generated workloads of increasing size. It reports in-process warm and cold compile time, a tscpp per-phase breakdown, and end-to-end process time.

```
cmake -S . -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-bench --target tscpp_bench
node bench/run.mjs
```

| Variable | Default | Purpose |
|---|---|---|
| `UNITS` | `1,10,100,1000,10000` | Workload sizes, in repeated code units |
| `CLI_RUNS` | `7` | Process launches per end-to-end measurement |
| `TS_DIR` | found via `PATH` / `npm root -g` | TypeScript package directory |
| `BENCH_OUT` | `build-bench/workloads` | Where generated inputs and outputs go |

`tsc` is measured three ways: `transpile` (parse and emit only), `check-nolib` (type-check without `lib.d.ts`, the closest match to tscpp) and `check-lib` (type-check with the default libs).
