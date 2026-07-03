# Versioned File Indexer

A memory-efficient C++ command-line tool for indexing large text/log files
using a fixed-size buffer. It supports multiple named **versions** of a file
and can answer word-frequency, cross-version diff, and top-K queries — all
while keeping memory usage independent of file size.

```
Version: v1
Word 'error' frequency: 605079

Allocated buffer size: 512 KB
Total execution time: 19.0034 seconds
```

## Why

Log files and data dumps can grow to many gigabytes. Loading them fully into
memory isn't practical on constrained systems. This tool reads input through
a configurable fixed-size buffer (256 KB–1024 KB) and builds a word-frequency
index incrementally, so memory usage scales with **vocabulary size**, not
**file size**. See [`docs/REPORT.md`](docs/REPORT.md) for the full design
write-up and [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for diagrams.

## Features

- **Fixed-size buffered reads** (256 KB–1024 KB, user-configurable) with
  correct handling of tokens split across buffer boundaries.
- **Case-insensitive indexing and querying** — `Error`, `ERROR`, and `error`
  all resolve to the same entry.
- **Multiple file versions** indexed independently in a single run, enabling
  cross-version comparison.
- **Three query types**: word count, version diff, and top-K most frequent
  words.
- Reports buffer size and total execution time on every run.

## Project Layout

```
.
├── include/              # Public headers, one per component
├── src/                  # Implementation files + CLI entry point (main.cpp)
├── tests/
│   ├── run_smoke_tests.sh   # Build + behavioral smoke tests
│   └── sample_data/         # Sample log files used by docs and tests
├── docs/
│   ├── REPORT.md            # Design write-up (architecture, complexity analysis)
│   ├── ARCHITECTURE.md       # Class diagram, data-flow diagram, component table
│   └── images/                # Captured sample run
├── Makefile
└── .github/workflows/ci.yml  # Build + test on push/PR
```

## Build

Requires a C++17 compiler (g++ or clang++).

```bash
make            # builds build/analyzer
make test       # builds, then runs tests/run_smoke_tests.sh
make clean      # removes build artifacts
```

Or invoke the compiler directly:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude -o build/analyzer src/*.cpp
```

## Usage

```
analyzer --file <path> --version <name> --buffer <KB> --query word --word <token>
analyzer --file1 <path> --version1 <name> --file2 <path> --version2 <name> \
         --buffer <KB> --query diff --word <token>
analyzer --file <path> --version <name> --buffer <KB> --query top --top <K>
```

| Flag | Applies to | Description |
|---|---|---|
| `--file` | word, top | Path to the log file to index |
| `--version` | word, top | Version label to associate with `--file` |
| `--file1` / `--file2` | diff | Paths to the two files being compared |
| `--version1` / `--version2` | diff | Version labels for `--file1` / `--file2` |
| `--buffer` | all | Read buffer size in KB (256–1024) |
| `--query` | all | One of `word`, `diff`, `top` |
| `--word` | word, diff | Token to look up (case-insensitive) |
| `--top` | top | Number of top words to report (default 10) |

### Examples

Word count:
```bash
./build/analyzer --file tests/sample_data/test_logs.txt --version v1 \
                  --buffer 512 --query word --word error
```

Diff between two versions:
```bash
./build/analyzer --file1 tests/sample_data/test_logs.txt --version1 v1 \
                  --file2 tests/sample_data/verbose_logs.txt --version2 v2 \
                  --buffer 512 --query diff --word error
```

Top-K most frequent words:
```bash
./build/analyzer --file tests/sample_data/test_logs.txt --version v1 \
                  --buffer 512 --query top --top 10
```

## Testing

```bash
make test
```

This builds the project and runs [`tests/run_smoke_tests.sh`](tests/run_smoke_tests.sh),
which exercises all three query types against the sample logs in
`tests/sample_data/` and checks for expected output and a clean exit code.

## Design Notes

- **Split-token handling**: when a buffer boundary falls mid-word, the
  partial token is carried over (`leftover`) and prepended to the next
  chunk, so no token is ever corrupted or dropped.
- **Polymorphic queries**: `Query` is an abstract base class with
  `WordCountQuery`, `DiffQuery`, and `TopKQuery` overriding `execute()`,
  dispatched at runtime via a `Query*`.
- **Complexity**: indexing is O(N) in file length; top-K adds a one-time
  O(V log V) sort over the vocabulary.

Full rationale, complexity analysis, and implementation notes live in
[`docs/REPORT.md`](docs/REPORT.md).

## License

See [`LICENSE`](LICENSE).
