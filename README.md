# McastGuard

[![McastGuard CI](https://github.com/RUSHIT305/McastGuard/actions/workflows/ci.yml/badge.svg)](https://github.com/RUSHIT305/McastGuard/actions/workflows/ci.yml)

**A fixed-memory C++20 packet sequencing engine with bitmap-based gap detection, out-of-order recovery, and redundant A/B feed arbitration.**

McastGuard is a compact systems-programming project that models a core component of a market-data feed handler. It processes sequenced packets, detects missing messages, buffers out-of-order arrivals, and releases packets in sequence order.

It also implements redundant A/B feed arbitration, ensuring that only the first accepted copy of a sequence number is processed.

## Features

- **Bitmap-based tracking:** Uses a `uint64_t` bitmap to track packet arrivals within a fixed 64-packet window.
- **Out-of-order recovery:** Buffers future packets and emits them in sequence order when gaps are filled.
- **Gap detection:** Identifies missing packets in the incoming sequence.
- **Duplicate suppression:** Rejects repeated sequence numbers.
- **Stale packet rejection:** Rejects packets older than the expected sequence.
- **Window boundary enforcement:** Rejects packets outside the supported reorder window.
- **Redundant feed arbitration:** Supports A/B feed copies with first-valid-copy-wins behavior.
- **Fixed-capacity storage:** Uses `std::array` for packet buffering and feed history.
- **Statistics:** Tracks packet reception, emission, duplicates, gaps, stale packets, and window overflows.
- **CLI demonstration:** Provides an executable scenario demonstrating packet buffering, duplicate suppression, and ordered recovery.
- **Cross-platform CI:** Automatically builds, tests, and executes the demo on Windows and Ubuntu Linux.

## Architecture

```text
             Incoming Packets
                    |
                    v
             +--------------+
             | FeedArbiter  |
             |              |
             | A/B duplicate|
             | suppression  |
             +--------------+
                    |
                    v
             +--------------+
             | ReorderEngine|
             |              |
             | 64-bit bitmap|
             | Fixed window |
             | Gap tracking |
             +--------------+
                    |
                    v
             Ordered Packet
                 Emission
```

## Reordering Algorithm

The reorder engine maintains:

- `next_expected`: The next sequence number required for ordered delivery.
- `received_bitmap`: A 64-bit bitmap representing packet arrivals relative to `next_expected`.
- A fixed array of 64 packet slots.

Bit `i` represents the arrival state of sequence number:

```text
next_expected + i
```

When a future packet arrives, its corresponding bit is set and the packet is stored in its fixed slot.

When the expected packet arrives, it is emitted immediately. The bitmap shifts, and any newly contiguous buffered packets are emitted.

### Complexity

- Packet classification and bitmap checks: O(1).
- Packet buffering: O(1).
- Contiguous packet release: O(k), where k is the number of buffered packets released (at most 64 per processing call).

The engine uses fixed-capacity storage and does not dynamically allocate in its sequencing and buffering path.

## CLI Demonstration

McastGuard includes a runnable demonstration of out-of-order delivery and redundant A/B feed arbitration.

### Build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

### Execute on Windows

```powershell
.\build\Release\mcastguard_demo.exe
```

### Execute on Linux

```bash
./build/mcastguard_demo
```

### Demonstration scenario

The demo submits the following simulated packet arrivals:

```text
Feed A: Packet 100
Feed A: Packet 102
Feed B: Packet 102
Feed B: Packet 101
```

Expected behavior:

```text
Feed A: Packet 100
  EMIT: 100
  RESULT: ACCEPTED

Feed A: Packet 102
  RESULT: BUFFERED

Feed B: Packet 102
  RESULT: DUPLICATE SUPPRESSED

Feed B: Packet 101
  EMIT: 101
  EMIT: 102
  RESULT: ACCEPTED
```

The final delivery order is:

```text
100 -> 101 -> 102
```

This demonstrates gap recovery, ordered packet emission, and duplicate suppression across redundant feeds.

## Build and Test

### Requirements

- C++20 compiler
- CMake 3.20 or newer
- Visual Studio 2022 with C++ tools on Windows, or GCC/Clang on Linux

### Configure

```bash
cmake -S . -B build
```

### Build

```bash
cmake --build build --config Release
```

### Run tests

**Windows:**

```powershell
ctest --test-dir build -C Release --output-on-failure
```

**Linux:**

```bash
ctest --test-dir build --output-on-failure
```

## Continuous Integration

GitHub Actions automatically builds and validates the project on:

- Windows (`windows-latest`)
- Ubuntu Linux (`ubuntu-latest`)

Each CI job:

1. Checks out the repository.
2. Configures the CMake project.
3. Builds the library, tests, and CLI executable.
4. Runs the automated test suite.
5. Executes the CLI demonstration.

[View GitHub Actions](https://github.com/RUSHIT305/McastGuard/actions)

## Project Structure

```text
McastGuard/
├── .github/
│   └── workflows/
│       └── ci.yml
├── include/
│   └── mcastguard/
│       ├── packet.hpp
│       ├── reorder_engine.hpp
│       └── feed_arbiter.hpp
├── src/
│   ├── reorder_engine.cpp
│   ├── feed_arbiter.cpp
│   └── demo.cpp
├── tests/
│   └── engine_tests.cpp
├── docs/
│   └── design.md
├── CMakeLists.txt
├── .gitignore
└── README.md
```

## Design Constraints

- Fixed 64-packet reorder window.
- Single-threaded processing.
- No sequence-number wraparound support.
- Callback-based packet emission.
- Fixed-capacity storage in the engine's sequencing and buffering path.
- The callback and test harness may allocate independently.
- Packet arrivals are simulated through the API; this project does not implement a live UDP socket receiver.

## Scope

McastGuard focuses on packet sequencing, reorder recovery, and redundant-feed arbitration.

It is a compact systems-programming implementation, not a production market-data handler or a live UDP receiver.

## Technologies

- C++20
- CMake
- CTest
- GitHub Actions
- Fixed-size data structures
- Bitwise operations
- Git and GitHub
