# Changelog

All notable changes to this project are documented in this file.

## [1.1.0]

### Fixed
- Query-side case normalization: the `--word` argument is now lowercased
  with `toLowerCopy()` before lookup, so `--word ERROR` and `--word Error`
  correctly match the lowercase keys produced by the tokenizer.

### Changed
- Restructured the codebase from a single translation unit into a
  multi-file layout (`include/` headers + `src/` implementations) for
  clarity and incremental builds.
- Added a `Makefile`, smoke test suite, and CI workflow.

## [1.0.0]

### Added
- Initial implementation: `FileBufferReader` for fixed-size buffered file
  reads (256 KB–1024 KB), incremental tokenization with split-word
  handling, and a versioned `unordered_map<string, unordered_map<string, int>>`
  index.
- `Query` abstract base class with `WordCountQuery`, `DiffQuery`, and
  `TopKQuery` implementations.
- Overloaded `printQueryResult` helpers and the `displayMetric<T>` template
  for run-summary output.
- Exception handling for invalid buffer sizes and missing files.
