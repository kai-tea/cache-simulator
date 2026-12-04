# Portfolio preparation notes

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
