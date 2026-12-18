# McastGuard

**A fixed-memory C++20 packet sequencing engine with bitmap-based gap detection, out-of-order recovery, and redundant A/B feed arbitration.**

McastGuard is a compact systems-programming project that models a core component of a market-data feed handler. It processes sequenced packets, detects missing messages, buffers out-of-order arrivals, and releases packets in sequence order.

It also implements redundant A/B feed arbitration, ensuring that only the first valid copy of a sequence number is accepted.

## Features

- **Bitmap-based tracking:** Uses a 64-bit bitmap to track packet arrivals within a fixed 64-packet window.
- **Out-of-order recovery:** Buffers future packets and emits them in sequence order when gaps are filled.
- **Gap detection:** Identifies gaps in the incoming sequence.
- **Duplicate suppression:** Rejects repeated sequence numbers.
- **Stale packet rejection:** Rejects packets older than the expected sequence.
- **Window boundary enforcement:** Rejects packets outside the supported reorder window.
- **Redundant feed arbitration:** Supports A/B feed copies with first-valid-copy-wins behavior.
- **Fixed-capacity storage:** Uses `std::array` for packet buffering and feed history.
- **Statistics:** Tracks packet reception, emission, duplicates, gaps, stale packets, and window overflows.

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

- `next_expected`: the next sequence number required for ordered delivery.
- `received_bitmap`: a 64-bit bitmap representing packet arrivals relative to `next_expected`.
- A fixed array of 64 packet slots.

Bit `i` represents the arrival state of sequence number:

`next_expected + i`

When a future packet arrives, its corresponding bit is set and the packet is stored in its fixed slot.

When the expected packet arrives, it is emitted immediately. The bitmap shifts, and any newly contiguous buffered packets are emitted.

The engine therefore performs constant-time bitmap checks and processes buffered packets only when they become deliverable.

## Build

### Requirements

- C++20 compiler
- CMake 3.20 or newer
- Windows with Visual Studio 2022, or a compatible C++ toolchain

### Configure

```powershell
cmake -S . -B build
```

### Build

```powershell
cmake --build build --config Release
```

### Run tests

```powershell
ctest --test-dir build -C Release --output-on-failure
```

## Project Structure

```text
McastGuard/
├── include/
│   └── mcastguard/
│       ├── packet.hpp
│       ├── reorder_engine.hpp
│       └── feed_arbiter.hpp
├── src/
│   ├── reorder_engine.cpp
│   └── feed_arbiter.cpp
├── tests/
│   └── engine_tests.cpp
├── docs/
│   └── design.md
├── CMakeLists.txt
└── README.md
```

## Design Constraints

- Fixed 64-packet reorder window.
- Single-threaded processing.
- No sequence-number wraparound support.
- Callback-based packet emission.
- The engine's buffering and sequencing path uses fixed-capacity storage and does not dynamically allocate.
- The callback and test harness may allocate independently.
- Packet arrivals are simulated through the API; this project does not implement a live UDP socket receiver.

## Scope

McastGuard focuses on packet sequencing, reorder recovery, and redundant-feed arbitration. It is an educational systems-programming implementation, not a production market-data handler.

## Technologies

- C++20
- CMake
- CTest
- Fixed-size data structures
- Bitwise operations
- Git and GitHub
