# Cache hierarchy simulator

A trace-driven memory-cache simulator built by a three-person team for TUM's
Computer Architecture laboratory in summer 2025. The C command-line frontend
feeds memory requests into a C++/SystemC simulation and reports simulated cycles,
hits and misses.

## Features

- Configurable one-, two- or three-level cache hierarchy.
- Direct-mapped or fully associative caches; LRU replacement in associative mode.
- Configurable cache-line sizes, line counts and access latencies.
- Read/write CSV traces, write-through handling and optional VCD signal traces.
- CLI and CSV input validation, plus a small assertion-based test harness.

This is an educational simulator. Reported cycles are model outputs, not hardware
benchmarks or evidence of production trading-system performance.

## Build and run

Requires a C/C++ toolchain, Make, and a compatible SystemC installation.
The current build uses C++14. Set `SYSTEMC_HOME` to the installation containing
`include/` and `lib/`; its compiler/standard must be compatible with the project.

```sh
export SYSTEMC_HOME=/path/to/systemc
make
./project --help
./project test/csv/valid.csv
make test
python3 test/smoke.py
```

Local verification on December 4, 2026 used macOS, Apple Clang and SystemC 2.3.4.
Other platforms have not been verified for this portfolio copy.

### Compare mapping strategies

```sh
./project --num-cache-levels 1 --cacheline-size 4 --num-lines-l1 16 \
  --latency-cache-l1 1 --mapping-strategy 0 test/lru/lru_test.csv
./project --num-cache-levels 1 --cacheline-size 4 --num-lines-l1 16 \
  --latency-cache-l1 1 --mapping-strategy 1 test/lru/lru_test.csv
```

The four requests access `0x1000`, `0x2000`, `0x3000`, then `0x1000` again.
All three blocks map to the same direct-mapped slot: **0 hits, 4 misses**.
With fully associative placement they coexist: **1 hit, 3 misses**.
This trace demonstrates conflict misses; it does not by itself test LRU eviction.

CSV files require the header `Type,Address,Data`. Addresses and write data may
be decimal or lowercase `0x`-prefixed hexadecimal. Reads leave the data field empty:

```csv
Type,Address,Data
W,0x1000,42
R,0x1000,
```

## Team and contributions

Attribution follows the [original team report](docs/original-team-report.md).

| Contributor | Coursework contributions |
|---|---|
| Kaite Zhou | C framework; CLI and CSV parsing; test framework; testing and debugging |
| Alwin Wu | Literature research and report; cache storage; testing and access-pattern analysis |
| Xingye Sheng | Cache and cache storage; LRU implementation; simulation; presentation; testing and debugging |

The original repository also contains course-provided scaffolding. This portfolio
snapshot does not claim that every line was independently authored by the team.

## Provenance and current limitations

Prepared from team repository `gra25sproject-t028`, commit
`57fb601640d2559ed9df2c63aa2b5dadb2c34057`. The original submission is retained
separately. This copy omits course handouts, slides, administrative files, original
Git metadata, editor settings and compiled binaries. The separate TLB project is
not part of this work.

Post-coursework, agent-assisted preparation on December 4, 2026:

- Added this English README and build-artifact exclusions.
- Corrected the enabled test's impossible five-outcome expectation for four
  requests to the direct-mapped result of zero hits and four misses.
- Made the harness return failure when a CSV fixture cannot be read.
- Added subprocess smoke checks for mapping behavior and existing parser fixtures.
- Updated the macOS library search path to use the configured SystemC installation.

The original C++ harness enables only one case; additional supplied fixtures are
not all automated cache-correctness tests. Full multilevel correctness, inclusion,
LRU eviction, data integrity and timing behavior have not been comprehensively
verified. No performance speedup is claimed. No new license is granted here;
public-release permission for the team/course material is still to be confirmed.
