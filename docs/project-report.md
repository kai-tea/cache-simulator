# Project report: Memory cache in SystemC

English translation of the team's summer 2025 report, prepared with agent
assistance on December 4, 2026. The [German original](original-team-report.md)
is preserved unchanged. This translation retains the report's design descriptions
and background claims; it is not a new verification of hardware characteristics
or implementation correctness. See [verification notes](portfolio-notes.md).

## 1. Introduction and assignment

Our task in the introductory Computer Architecture laboratory was to implement
a multilevel, inclusive memory-cache system in SystemC. The system was required
to handle reads and writes and support both direct-mapped and fully associative
placement. It also needed a write-through strategy that forwarded writes to main
memory, correct cache-miss handling, and realistic simulated access latencies.

A C17-based framework was to expose configuration through command-line arguments
and exercise memory accesses from trace files. Our aim was to build a testable
cache module with realistic functionality. Before implementation, we first
studied how modern cache systems work.

## 2. Background research

Caches are a central part of modern computer architecture. Frequent transfers
between the CPU and main memory can cause substantial delays because memory
bandwidth is limited. Small, faster intermediate stores retain frequently used
data to reduce this main-memory bottleneck.

Modern processors typically have several cache levels, such as L1, L2 and L3.
L1 is the smallest and fastest. An access first checks L1, then subsequent levels
if the data is absent. If none contains the data, it must be fetched from main
memory. We chose three levels because an L1–L3 hierarchy is common in modern
multicore processors, including Intel architectures discussed in our research.

### 2.1 Cache sizes, lines and latencies

Caches are divided into small blocks called **cache lines**, often 32 or 64 bytes
in the examples considered in the original report. **Latency** is the delay
between starting an operation and obtaining its result. Higher cache levels
generally have longer access latencies.

The original report gave these approximate ranges for modern CPUs such as Intel
Core and AMD Ryzen; they are illustrative background, not simulator measurements:

| Cache level | Size | Access latency (cycles) |
|---|---|---|
| L1 | 32–64 KB | 1–5 |
| L2 | 256 KB–1 MB | 4–15 |
| L3 | 4–64 MB | 20–60 |

Source cited by the original report:
[Agner Fog — The microarchitecture of Intel, AMD and VIA CPUs](https://www.agner.org/optimize/microarchitecture.pdf).

### 2.2 Mapping strategies

**Direct-mapped:** Each memory block maps to one specific cache line, determined
by its address. This is straightforward and fast, but blocks that map to the
same line can repeatedly evict one another.

**Fully associative:** A memory block can occupy any cache line. This flexibility
reduces placement conflicts but requires a more involved search and a replacement
policy to decide which entry to evict when the cache is full.

### 2.3 Replacement policies

Bélády's optimal policy evicts the entry whose next use lies furthest in the
future. Because future accesses are generally unknown, it cannot usually be
implemented in practice. We considered the following practical alternatives.

| Policy | Rule and assumption | Advantages | Disadvantages |
|---|---|---|---|
| Least Recently Used (LRU) | Evict the entry unused for the longest time; recent use predicts near-future use | Exploits temporal locality; widely used | Requires access-history tracking |
| Least Frequently Used (LFU) | Evict the entry with the fewest accesses; frequent use predicts future demand | Useful for regularly accessed data | Requires per-entry counters |
| Random Replacement (RR) | Evict a randomly selected entry | Simple and fast; no recency structure | Does not explicitly exploit spatial or temporal locality |

The original report describes LRU and approximations such as NRU and PLRU as
common in modern systems, and random replacement as an option in some small,
low-latency caches, including ARM examples. We selected **LRU** for this project
to exploit memory-access locality and represent typical access patterns.

## 3. Module structure

| Component | Responsibility |
|---|---|
| `Cache` | Coordinates L1–L3 and main-memory accesses, handles misses, forwards requests and implements write-through handling |
| `CacheStorage` | Represents cache storage, mapping and LRU replacement |
| `MainMemory` | Models main memory and services requests when the caches miss |
| `Simulation` | Initializes the hierarchy, drives simulation from trace requests and evaluates hit behavior and access time |
| CLI and CSV parsing | Parses command-line options and converts trace-file records into structured requests |

### 3.1 Operation

1. **Trace input:** CSV files describe memory accesses. `csv_parsing.c` converts
   them into request structures.
2. **Initialization:** The simulation creates the cache hierarchy and main memory.
   Command-line options configure parameters such as cache size and cycle budget.
3. **Request processing:** The simulation passes requests to the cache module.
   The hierarchy checks L1, then L2 and L3 as needed, and finally main memory if
   all cache levels miss. For reads, the first cache hit supplies the data.
   Writes follow the write-through strategy, updating caches and main memory.
4. **LRU replacement:** When an associative cache is full, an entry is evicted
   according to the LRU policy.
5. **Logging:** The simulation tracks accesses and reports hits, misses and cycles.

## 4. Division of work

The project was developed as a team. The original report records this allocation:

| Contributor | Responsibilities |
|---|---|
| Alwin Wu | Background research; writing the original report; cache-storage implementation; testing and analysis of memory-access behavior |
| Kaite Zhou | Framework; test framework; CSV and CLI parsing; testing and debugging |
| Xingye Sheng | Cache and cache storage; LRU implementation; simulation; presentation; testing and debugging |

## 5. Conclusion

The project helped us understand the structure and operation of cache memories.
It also demonstrated the importance of testing and debugging in software
development.
