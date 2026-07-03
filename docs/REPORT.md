# Design Report: Memory-Efficient Versioned File Indexer

## 1. Introduction

The goal of this project is a robust, memory-efficient C++ system for indexing
large text-based log files without exceeding strict memory constraints. In
many real-world software and data engineering scenarios, log files and data
dumps can grow to several gigabytes in size. Loading such files entirely into
RAM is impractical and often impossible on resource-constrained systems. This
project addresses that challenge with a disciplined, buffer-driven approach to
file processing.

The system builds a word-level frequency index by reading the input file
incrementally through a fixed-size buffer. The buffer size is configurable
within the allowed range of 256 KB to 1024 KB. This constraint ensures the
program's memory footprint remains constant with respect to file size,
regardless of whether the input file is 10 MB or 10 GB. The index stores each
distinct alphanumeric token (word) as a key and maps it to the number of times
it appears in the file.

Beyond basic indexing, the system supports three analytical query types:

- a **word count** query that retrieves the frequency of a specific word in a
  given version,
- a **top-K** query that lists the K most frequent words sorted by frequency,
  and
- a **diff** query that computes how the frequency of a word has changed
  between two different versions of a file.

Together these allow the system to act as a lightweight log-analysis tool
capable of tracking changes across file versions.

From a software engineering perspective, the design emphasizes modularity,
scalability, and clean separation of concerns. The implementation uses
several user-defined classes, an abstract base class hierarchy, runtime
polymorphism via virtual functions, a function template, two overloaded
helper functions, and comprehensive exception handling.

## 2. System Design and Architecture

The architecture follows an object-oriented design philosophy. Each logical
responsibility is encapsulated within a dedicated class, making the codebase
easy to maintain, test, and extend. Class boundaries were planned up front so
that no single class is overloaded with responsibilities it shouldn't own.

### 2.1 `FileBufferReader`

`FileBufferReader` (`include/file_buffer_reader.hpp`, `src/file_buffer_reader.cpp`)
is the lowest-level component and is responsible entirely for file I/O. Its
role is to abstract away the details of buffered reading from the rest of the
program.

Upon construction it validates the requested buffer size (must be between
256 KB and 1024 KB) and allocates a raw heap buffer of that size with `new[]`.
If the provided size is outside the valid range, the constructor throws a
`std::runtime_error` immediately, preventing the object from being created in
an invalid state. The destructor releases this heap memory via `delete[]`,
ensuring there are no leaks.

`processFile` opens the target file in binary mode and reads it in chunks
equal to the buffer size. After each read, it scans the characters in the
current chunk to extract alphanumeric tokens. A `leftover` string is
maintained across iterations to handle the case where a token is split across
two consecutive buffer reads — the most critical correctness concern in
buffered text processing (see §3.1).

**Indexing.** The indexing logic lives inside `processFile` and uses a
`std::unordered_map<string, int>` as the underlying data structure, mapping
each unique lowercase word to an integer count. `std::unordered_map` is
chosen deliberately: it provides average O(1) time complexity for both
insertion and lookup, which matters when processing files containing millions
of tokens. A `std::map` (red-black tree) would cost O(log n) per operation and
be measurably slower at scale.

### 2.2 Version Management

To support versioned file analysis, the program maintains a parent map of
type `std::unordered_map<string, unordered_map<string, int>>` — a map of
maps, where the outer key is the version name (e.g. `v1`, `v2`) supplied on
the command line, and the inner map is the word-frequency index for that
version. This allows multiple files to be indexed independently within the
same run. Version names are entirely user-defined. The structure is passed by
const reference to each query object at execution time.

### 2.3 Query Hierarchy

The query subsystem (`include/query.hpp` and friends) is a polymorphic class
hierarchy. The abstract base class `Query` declares a single pure virtual
function, `execute()`. Three concrete derived classes —
`WordCountQuery`, `DiffQuery`, and `TopKQuery` — each provide their own
implementation. `main()` holds a base-class `Query*` and invokes the correct
behavior at runtime via dynamic dispatch, without needing to know the
concrete type. This follows the Open/Closed Principle: new query types can be
added by introducing a new derived class, without modifying existing code.

## 3. Implementation Details

### 3.1 Incremental Processing and the Split-Word Problem

The most technically demanding part of this implementation is the
split-word problem inherent to all buffered text processing. Consider a file
containing the word "connection". If a buffer boundary falls between `con`
and `nection`, a naive implementation would index two fragments — neither of
which is the correct token — silently corrupting the index with no error
message.

The fix is a persistent `leftover` string. At the end of each buffer read, if
the last character processed was part of an incomplete word (the buffer
ended mid-token), that partial token is saved into `leftover`. On the next
iteration, `leftover` is prepended to the new chunk before processing begins.
This guarantees no token is ever split or lost, regardless of where buffer
boundaries fall. The end-of-file edge case is handled separately: if a word
is still being built when `file.eof()` is reached, it is immediately added to
the index.

### 3.2 Tokenization and Case Normalization

A "word" is a contiguous sequence of alphanumeric characters. `isalnum()`
determines whether a character belongs to a token; everything else (spaces,
punctuation, newlines, symbols) is a delimiter and is discarded. Every
accepted character is lowercased with `tolower()` before being appended to
the current token, so `"Error"`, `"ERROR"`, `"error"`, and `"ErRoR"` all
collapse to the same key.

Because index keys are always lowercase, case-insensitivity must also be
enforced on the query side: the `--word` argument is normalized to lowercase
via `toLowerCopy()` (`include/string_utils.hpp`) in `main()` before being
passed to `WordCountQuery` or `DiffQuery`. Without this step, `--word ERROR`
would fail to match the lowercase `error` entries already in the index.
`--word error`, `--word ERROR`, and `--word DEVOPs` all resolve to the same
index entry regardless of the casing used on the command line.

### 3.3 Query Execution Model

Each query type is instantiated as a heap-allocated object behind a base
`Query*` pointer, chosen based on the `--query` argument. Once instantiated,
`execute()` is called with the full versioned index map passed by const
reference; C++'s vtable-based dynamic dispatch ensures the correct override
runs. The query object is explicitly deleted afterward to avoid leaks. This
pattern cleanly separates query *construction* (parsing CLI arguments) from
query *execution* (operating on the index), keeping `main()` free of
query-specific conditional logic.

## 4. C++ Language Feature Demonstrations

### 4.1 Inheritance and Runtime Polymorphism

`Query` declares `execute()` as pure virtual (`= 0`), making it an abstract
class that cannot be instantiated directly. `WordCountQuery`, `DiffQuery`,
and `TopKQuery` each override `execute()` with query-specific logic. In
`main()`, a `Query*` holds whichever query object was created, and
`q->execute(versionedIndices)` resolves to the correct implementation at
runtime — a direct demonstration of polymorphism.

### 4.2 Function Overloading

Genuine overloading is demonstrated by a pair of free functions named
`printQueryResult` sharing a name but differing in parameter list:

```cpp
void printQueryResult(const string& version, const string& word, int count);
void printQueryResult(const string& v1, const string& v2, const string& word, int diff);
```

The first formats a single-version word-count result; the second formats a
two-version diff result. The compiler resolves which overload to call based
purely on the arguments at the call site — `WordCountQuery::execute()` calls
the three-argument version, `DiffQuery::execute()` calls the four-argument
version. This is compile-time overload resolution, distinct from the
`Query` subclass constructors and from the `displayMetric<T>` template
described next.

### 4.3 Templates

`displayMetric<T>` (`include/reporting.hpp`) formats and prints execution
statistics at the end of the run. The template parameter `T` lets the same
function handle both integer values (buffer size in KB) and floating-point
values (elapsed time in seconds) without code duplication — a meaningful use
of templates in the program's actual output path, not a toy example.

### 4.4 Exception Handling

`FileBufferReader`'s constructor throws `std::runtime_error` if the buffer
size is outside 256–1024 KB, preventing an incorrectly configured reader from
being created. `processFile` throws `std::runtime_error` if the target file
can't be opened (bad path, missing permissions, missing file). All exceptions
are caught in `main()`'s top-level `catch` block, which prints the error to
`std::cerr` and returns exit code 1 — the program fails gracefully rather than
crashing or producing undefined behavior.

## 5. Memory and Performance Analysis

### 5.1 Memory Complexity

The core guarantee is that memory usage is independent of file size. The only
buffer allocated for reading is the fixed-size `char` array (256 KB–1024 KB),
reused across every iteration of the read loop. No portion of the file is
retained beyond what fits in this single buffer at any given time. Total heap
memory therefore grows only with the number of *unique* words in the dataset,
not with file size. For a typical English-language log file, vocabulary size
is several orders of magnitude smaller than total file size.

As an example: a 1 GB log file might contain 10 million total words but only
50,000 unique tokens. With an average word length of 8 characters and 4 bytes
per integer count, the index consumes roughly 600 KB of memory — regardless
of whether the file is 100 MB or 10 GB.

### 5.2 Time Complexity

Indexing runs in **O(N)** time, where N is the total character count of the
file: each character is read once, processed in constant time, and either
appended to the current token or discarded. Token insertion/lookup in
`std::unordered_map` is O(1) amortized, so per-token overhead stays constant
as vocabulary grows.

`TopKQuery` involves a one-time sort of the index contents, running in
**O(V log V)** where V is vocabulary size. Since V is typically small
relative to file size, this sort is fast in practice.

## 6. Sample Run

The commands below were run against `tests/sample_data/test_logs.txt` (and
`verbose_logs.txt` for the diff query); see `docs/images/sample_run.jpg` for
a captured terminal session with representative output.

**Word count query**
```bash
./build/analyzer --file test_logs.txt --version v1 --buffer 512 --query word --word error
```

**Diff query**
```bash
./build/analyzer --file1 test_logs.txt --version1 v1 \
                  --file2 verbose_logs.txt --version2 v2 \
                  --buffer 512 --query diff --word error
```

**Top-K query**
```bash
./build/analyzer --file test_logs.txt --version v1 --buffer 512 --query top --top 10
```

Case-insensitive matching was additionally verified with uppercase and
mixed-case queries (`--word ERROR`, `--word DEVOPs`), which return identical
counts to the corresponding lowercase queries — confirming the normalization
path described in §3.2.

## 7. Conclusion

This project's core challenge was processing arbitrarily large files on
memory-constrained systems without sacrificing correctness or analytical
capability. The Memory-Efficient Versioned File Indexer achieves this through
disciplined buffer management, correct handling of tokens split across
buffer boundaries, and an object-oriented architecture that separates file
reading, indexing, version management, and query execution into distinct,
well-defined components.

`std::unordered_map` keeps both indexing and querying near-constant-time,
even on large datasets. The abstract `Query` class and its derived types
demonstrate a practical application of runtime polymorphism, letting the
system be extended with new query types without modifying existing code. The
overloaded `printQueryResult` functions, the `displayMetric` template, and
comprehensive exception handling round out the implementation's robustness.

More broadly, the project reinforces a principle that generalizes well beyond
this codebase: memory usage should scale with *vocabulary*, not *file size*.
Incremental processing with a fixed-size buffer plus hash-map aggregation are
foundational techniques in systems programming — the same patterns underpin
real-world search indexers, log aggregators, and streaming data pipelines.

Overall, the implementation processes files incrementally with a fixed-size
buffer, correctly handles tokens split across buffer boundaries, supports
case-insensitive matching on both the indexing and query side, supports three
analytical query types with clear output formatting, and demonstrates
inheritance, runtime polymorphism, function overloading, templates, and
exception handling — while reporting buffer size and execution time at the
end of every run.
