# Potassium

Potassium is a C/C++ dependency surface analyzer.

It helps you find dependencies that may be oversized for how little your project actually uses them.

If your codebase pulls in a large dependency for a tiny utility, Potassium helps surface it in about 30 seconds.

```bash
potassium scan .
```

Example output:

```txt
Potassium Dependency Surface Report
===================================

Scanned files: 1

High-suspicion dependencies:

boost
  Headers:
    boost/algorithm/string.hpp
  Assessment:
    High-suspicion candidate
  Confidence:
    High
  Why flagged:
    Used in only 1 file.
    Only 1 external include was detected.
    Header belongs to a known large dependency.
    Usage appears string-helper related.
  Caution:
    Potassium has not verified behavior equivalence. Add tests before replacing dependency code.
```

Potassium is the user-facing project and binary name. The current implementation still uses the internal `dep_audit` namespace and directory layout.

## What It Does

- Recursively scans C/C++ source and header trees
- Parses `#include <...>` and `#include "..."` directives
- Groups external-looking includes by top-level dependency
- Separates standard-library-style headers
- Emits human-readable and JSON reports
- Flags review candidates with confidence and caution text

## Installation

Build from source today:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

With Ninja:

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Release binaries for Windows and Linux are the intended next distribution step.

## Quick Start

```bash
potassium scan .
potassium scan . --json
potassium scan . --show-files
potassium scan . --top 5
potassium scan . --ignore build --ignore third_party
```

## Example Report

The clearest demo in the repo is:

```bash
potassium scan examples/boost_string_split --show-files
```

That example intentionally uses Boost only for string splitting so the replacement-potential signal is easy to understand.

```txt
High-suspicion dependencies:

boost
  Assessment:
    High-suspicion candidate
  Confidence:
    High
  Why flagged:
    Used in only 1 file.
    Header belongs to a known large dependency.
    Usage appears string-helper related.
```

## Current Limitations

- Analysis is based on include surface, not semantic usage
- Heuristics are intentionally simple and conservative
- Potassium does not verify drop-in behavioral equivalence
- Internal code still uses the `dep_audit` namespace

## Roadmap

- Stable release binaries for Windows and Linux
- `compile_commands.json` support
- Richer heuristics for common utility-only dependency patterns
- CI and automation features built on the JSON report

## Contributing

Issues and pull requests are welcome, especially around heuristics, fixture projects, and report quality.

## Project Layout

```txt
include/dep_audit/   Public headers
src/                 CLI and implementation
examples/            Demo projects that show the value quickly
tests/sample_projects/ Small fixture trees for manual verification
docs/                Spec and roadmap notes
```
