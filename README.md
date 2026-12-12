# COB — C Build System

A lightweight build system written in C that tracks compilation tasks and dependencies, performs incremental rebuild checks, and can export build graphs in DOT and interactive HTML formats. The repository also contains a small compiler/virtual-machine benchmark suite used as a sample multi-target project.

## Features

- **Incremental builds:** records hashes for inputs, compiler commands, dependencies, and combined build state so unchanged targets can be reused.
- **Dependency tracking:** scans source/header relationships and connects compilation and link tasks in a dependency graph.
- **SHA-256 content hashing:** uses SHA-256 hashes when evaluating file and build state changes.
- **Optional semantic-token hashing:** `--llvm-ast` / `--semantic-hash` invokes Clang token dumping and hashes the resulting token stream. This can avoid rebuilds for changes limited to comments or formatting when the token stream is unchanged. It requires `clang` to be installed and available on `PATH`.
- **Parallel task execution:** runs independent ready-to-build tasks concurrently; `-jN` sets the requested job count.
- **Build explanations:** inspect why a task is cached or rebuilt, preview commands, or ask which targets are affected by a file.
- **Build graph export:** writes `build/graph.dot` and `build/graph.html` for graph inspection and visualization.
- **Self-rebuild support:** the `COB_GO_REBUILD` entry-point macro checks whether the build tool itself needs rebuilding.

## Repository layout

```text
.
├── cob.c                       # Project build description / entry point
├── cob.h                       # COB build-system implementation and API
├── shared.h                    # Shared configuration and implementation setup
├── example_project/
│   └── src/                    # Small example application
└── cob_engine_benchmark/
    ├── include/                # Core, data-structure, crypto, compiler and VM headers
    └── src/
        ├── core/               # Memory, arena, strings, logging, thread-pool interface
        ├── ds/                 # Vector, hashmap and bitset
        ├── crypto/             # SHA-256, BLAKE3 and CRC32 demo modules
        ├── compiler/           # Lexer, AST, parser, type-check and IR-generation modules
        ├── vm/                 # Bytecode, stack, interpreter and GC module
        └── apps/               # Compiler CLI, VM runner, benchmark and test suite
```

## Requirements

- A POSIX-like environment (the build implementation uses POSIX process, file and directory APIs).
- GCC or Clang.
- `make` is not required; the project build description is compiled directly.
- `clang` is additionally required only when semantic-token hashing is enabled.
- Graphviz (`dot`) is optional and is only needed if you want to render the exported DOT graph to an image yourself.

## Build

From the repository root, compile the build description:

```bash
gcc -std=gnu11 -O2 -Wall -Wextra -Wpedantic cob.c -o cob
```

Then run it:

```bash
./cob
```

The build description in `cob.c` defines these output targets under `build/`:

| Target | Purpose |
|---|---|
| `build/app` | Example application |
| `build/compiler_cli` | Small compiler/AST demonstration CLI |
| `build/vm_runner` | Virtual-machine bytecode demonstration |
| `build/benchmark_runner` | Core, data-structure and crypto demonstration runner |
| `build/test_suite` | Assertion-based smoke tests for selected components |

## Run the outputs

```bash
./build/app
./build/compiler_cli
./build/vm_runner
./build/benchmark_runner
./build/test_suite
```

The VM example emits the result of adding two sample integer values. The test executable runs basic assertions for arena allocation, vector access, and bitset operations. These are demonstration/smoke tests, not an exhaustive validation suite.

## Command-line options

Pass options to the `cob` executable after compiling it:

| Option | Description |
|---|---|
| `--clean` | Remove generated build outputs/state handled by the build system. |
| `--dry-run` | Show the build plan without executing compilation tasks. |
| `--verbose` | Print more detailed build information. |
| `--explain [FILE]` | Explain build decisions; optionally focus on a file. |
| `--llvm-ast` | Enable Clang-based semantic-token hashing. |
| `--semantic-hash` | Alias for `--llvm-ast`. |
| `--visualize` | Export the build graph. |
| `--graph` | Alias for `--visualize`. |
| `-jN` or `-j N` | Request `N` parallel jobs, for example `-j4`. |
| `--what-affects FILE` | Report build targets affected by a source/header file. |
| `--reconfigure` | Force build configuration to be reconsidered. |
| `--no-color` | Disable colored terminal output. |

Examples:

```bash
# Preview the build plan
./cob --dry-run

# Build using four parallel jobs
./cob -j4

# Explain build decisions
./cob --explain

# Check which targets depend on a file
./cob --what-affects example_project/src/utils.h

# Enable semantic-token hashing (requires Clang)
./cob --llvm-ast

# Export the dependency graph
./cob --visualize
```

## Build graph

When visualization is enabled, COB exports:

- `build/graph.dot` — Graphviz DOT representation of the task/dependency graph.
- `build/graph.html` — interactive HTML graph view.

If Graphviz is installed, the DOT file can also be rendered manually:

```bash
dot -Tpng build/graph.dot -o build/graph.png
```

## How incremental decisions work

For each build task, COB records hashes associated with the input, command, dependencies, and composite build state. On a later run, it compares the current state with the recorded state to decide whether the task can be reused or must be rebuilt. With semantic-token hashing enabled, Clang's token output is also considered where a prior semantic hash is available.

This means a source change can trigger rebuilding of the affected task and dependent targets, while unrelated cached tasks can remain untouched.

## Benchmark-suite scope

The `cob_engine_benchmark` directory is a compact demonstration suite, not a production compiler or VM. It includes:

- Core utilities: memory helpers, arena allocator, string helpers, logger and thread-pool interface.
- Data structures: vector, hash map and bitset.
- Compiler components: lexer, AST helpers, parser/type-check/optimization stubs and IR generation.
- VM components: bytecode helpers, stack, interpreter and GC module.
- Small executable drivers and a smoke-test program.

The crypto files in this benchmark directory are demonstration implementations and should not be used for security-sensitive cryptographic work. COB's own build-state hashing is implemented separately in `cob.h`.

## Current scope and limitations

- The example build description and benchmark programs are intentionally small demonstrations.
- The compiler and VM modules are experimental components, not a complete production compiler/runtime.
- Semantic-token hashing depends on Clang and the source file's compilation include flags being suitable for tokenization.
- The implementation targets POSIX-like systems; native Windows support is not established by this repository.

## Contributing

Issues, bug reports, and improvements are welcome. When changing the build system, include a small reproducible example and tests for the affected behavior where practical.

## License

No license file is currently included. Unless a license is added, all rights remain with the copyright holder; check with the repository owner before reusing or redistributing this code.
