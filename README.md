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

### Results

Release build, `tsc` 5.7.3, Node 24.21, Windows 11, median of 5–300 iterations (December 2026). Times are in ms per compile of one file. Absolute numbers vary by machine; the ratios are what matter.

The workload uses only what tscpp supports, and `tsc` does far more per file, so part of the gap is because tscpp does less.

Warm, in-process:

| Source size | tscpp | tsc transpile | tsc check, no lib | tsc check, +lib |
|---|---|---|---|---|
| 0.3 KB | 0.012 | 0.64 | 0.82 | 132 |
| 3 KB | 0.17 | 1.9 | 3.4 | 139 |
| 29 KB | 1.9 | 10.8 | 18.1 | 165 |
| 307 KB | 17.2 | 120 | 177 | 369 |
| 3.2 MB | 216 | 1721 | 1915 | 2172 |

On large inputs tscpp is about 6–8x faster than `tsc` transpile-only and about 9–10x faster than `tsc` type-checking without libs. Throughput is about 15 MB/s and scales close to linearly.

tscpp phase breakdown at 3.2 MB: lex 56, parse 54, semantic 64, codegen 35.

End-to-end process time (one invocation, including startup):

| Source size | tscpp | `tsc` CLI | Speedup |
|---|---|---|---|
| 0.3 KB | 10 | 364 | 36x |
| 29 KB | 11 | 417 | 38x |
| 307 KB | 38 | 879 | 23x |
| 3.2 MB | 228 | 2579 | 11x |

On small files this is mostly `tsc`'s Node and module-load startup.
