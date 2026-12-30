# reeltm · tagged readings over UDP

*System design and experimental results · Rob Linton*

## Introduction

A sensor can report the same tag several times before a telemetry collector needs its next sample. Sending every update spends packet space on values the collector will discard. Waiting for one large batch introduces a second problem. A sampling interval can contain more distinct readings than fit into one UDP datagram.

reeltm is a C++11 experiment in keeping the **first reading for each tag in a time frame**, even when the frame spans several datagrams. The example uses 20 ms frames. If a gauge reports 214 and then 999 within the same frame, the receiver gets 214. A reading exactly 20 ms after the first opens a new frame and can carry a fresh value for that tag.

## Design summary

- **Time determines which readings count.** The writer remembers every tag it has admitted since the frame began.
- **Space determines when to send.** A datagram holds up to 133 signed 32-bit samples. Sending a full packet preserves the frame's tag set.
- **The wire format separates values from their description.** A four-byte header locates a trailing index. Each index entry gives the value's position, 32-bit tag and type.
- **Verification spans the socket boundary.** The loopback benchmark decoded and verified 128,000 readings in 2,000 datagrams. The median of five recorded runs was **28.37 ms**.

## Index

1. [System architecture](#system-architecture)
2. [Frame admission](#frame-admission)
3. [Datagram layout](#datagram-layout)
4. [Flush and recovery](#flush-and-recovery)
5. [Performance measurements](#performance-measurements)
6. [Run the example](#run-the-example)
7. [History and scope](#history-and-scope)
8. [Maintainer and licence](#maintainer-and-licence)

## System architecture

The [historical agent](reeltm_agent/level1/packet.cpp) and the [single-writer demonstration](demo/frame.h) share the [admission rules and packed wire definitions](reeltm_agent/level1/wire.h). They differ in where they keep the state between readings.

```text
                         one frame
                 ┌──────────────────────┐
time, tag, value → admission → seen tags │
                 │    ↓                 │
                 │ packet buffer        │
                 │ values + index       │
                 └────┬─────────────────┘
                      ↓ split or flush
                 datagram sink → UDP loopback → decode → verify
```

The [Lua workload](reeltm_agent/hello.lua) demonstrates the original producer calls for several numeric widths and strings. The [Lua adapter](reeltm_agent/agent/lua.cpp) feeds the agent. Its packet manager coordinates [shared memory](reeltm_agent/core/shared_memory.cpp), [locking](reeltm_agent/core/lock.cpp) and a [table](reeltm_agent/complex/table.cpp) for tag lookups and packet rotation.

The current [CMake targets](CMakeLists.txt) isolate the protocol in a process-local writer. Its state consists of a frame start time, a set of tags, a value buffer and a vector of index entries. A callback receives each completed datagram. Tests can capture those bytes in memory, while the [loopback harness](demo/loopback.cpp) sends them over UDP. Neither path needs Lua or a background service.

## Frame admission

The [classifier](reeltm_agent/level1/wire.h) tests elapsed time before checking for a duplicate. This ordering allows a tag to reappear exactly at the next frame boundary. Within a frame it checks for a duplicate before testing capacity, so a repeated tag cannot force a full packet out early.

| Input time | Tag | Value | Sender decision |
|---:|---:|---:|---|
| 0 ms | 70001 | 214 | Open a frame and keep the reading. |
| 5 ms | 12 | −7 | Add a different tag to the same packet. |
| 9 ms | 70001 | 999 | Keep the earlier value and discard this duplicate. |
| 20 ms | 70001 | 215 | Send the first frame and accept the new value. |

The caller supplies monotonic timestamps so the boundary case is reproducible.
The last datagram leaves on an explicit flush. An idle producer must arrange its
own flush, since no timer runs in the background.

The first reading anchors the interval. An input after a long pause starts a fresh frame without emitting empty datagrams for the gap. The writer rejects a timestamp that moves backwards.

## Datagram layout

A tag is a 32-bit sensor identifier. The example uses 70001 to exercise the
upper half of the field. The wire header gives the offset of the index and
its entry count. Values come first, followed by one index entry per value.
All multibyte fields use network byte order.

```text
  4 bytes                  4 bytes × N           7 bytes × N
┌────────────────────────┬─────────────────────┬───────────────────────────────┐
│ index offset  │ count  │  int32 readings     │ position │ tag     │ type     │
│ uint16        │ uint16 │  in arrival order   │ uint16   │ uint32  │ uint8    │
└────────────────────────┴─────────────────────┴───────────────────────────────┘
```

At a 1,472-byte UDP payload budget, a packet holds 133 readings
(`4 + 133 × 11 = 1,467` bytes). Reading 134 starts a second datagram.
A repeated tag from the first datagram must still be suppressed. The
[split test](tests/frame.cpp) checks this case alongside the exact time
boundary, malformed indexes, signed extrema and a byte-for-byte reference packet.

The trade-off is deliberate. Preserving the first sample loses later changes
within a frame. The sender also keeps a set of distinct tags until the next
frame. Its memory use scales with the number of tags in that frame, even though
each datagram is bounded. UDP provides no recovery from loss, and this format
has no sequence number for reordering.

In the first example packet the four-byte header and two values occupy 12 bytes. The header therefore holds an index offset of 12 and a count of 2. The two index entries point to positions 4 and 8. Their 14 bytes bring the datagram to **26 bytes**. The second datagram carries one value in **15 bytes**.

The [decoder](demo/frame.h) checks the total length, index offset, record count, type and position before accepting the values. The [byte-level test](tests/frame.cpp) compares a negative value and a tag greater than 65,535 with a fixed expected packet. This catches a width or byte-order error even if the encoder and decoder make the same mistake.

## Flush and recovery

A split sends the current packet and retains the frame's tags. A successful explicit flush also clears the tag set, so the next reading can begin a new frame immediately. Flushing an empty writer sends nothing.

If a sink throws, the writer retains the buffered readings and their tags.
An explicit retry of the flush sends the same bytes. A sink that completes
delivery before reporting an error can therefore deliver a duplicate.
The [retry test](tests/frame.cpp) checks both the failed flush and the next frame.

## Performance measurements

```sh
./build/reeltm-demo --benchmark
```

Each run verifies **128,000 readings in 2,000 datagrams**, with 64 values per
datagram. The sender advances the sample clock synthetically without sleeping.
A monotonic wall clock measures encoding, local UDP send and receive, decoding,
and value checks. The benchmark processes one datagram at a time.

Five consecutive Release runs on an Apple M3 Pro, native arm64, Apple Clang
17 and CMake 3.28.3 took 41.93, 24.65, 27.96, 28.37 and 28.42 ms. The median
was **28.37 ms** for the workload, or **14.18 µs per datagram** averaged
across that run. These measurements cover one machine's loopback path.
They exclude sensor acquisition, Lua, shared memory, remote network delay
and frame waiting time. There is no performance threshold in CI.

Each benchmark datagram is 708 bytes. The 20 ms input interval describes the sampling policy, while the **14.18 µs** result describes average processing time within the median run. A lightly loaded sender can still hold a reading for most of a frame, or longer if the producer goes idle without flushing.

## Run the example

Use CMake 3.20+ and a C++11 compiler on Linux or macOS. Run these commands from the repository root.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/reeltm-demo
```

On Apple silicon, an Intel build of CMake can select the translated x86_64 toolchain. To build natively, add `-DCMAKE_OSX_ARCHITECTURES=arm64` to the configure command in a fresh build directory.

The program binds two UDP sockets to kernel-assigned ports on `127.0.0.1`.
It sends, receives, decodes and checks each datagram. A mismatch or a
receive timeout produces a nonzero exit status.

```text
datagram 1  26 bytes  tag 70001 = 214  tag 12 = -7
datagram 2  15 bytes  tag 70001 = 215
PASS  4 inputs, 1 duplicate suppressed, 3 values verified on UDP loopback
```

The two [CTest targets](CMakeLists.txt) exercise the frame and wire invariants and the socket round trip. The [workflow](.github/workflows/ci.yml) provides the build and test commands.

## History and scope

The first eight commits retain the original author and committer dates from
January 2018 through June 2019. The history omits generated builds, IDE state,
working notes, an unrelated menu and an unused timer. The current build extracts
the admission checks from `packet::add_data` and shares the packet definitions
with the historical agent. It also fixes a mismatch where the 2019 sender
narrowed a 32-bit tag to 16 bits during encoding.

The supported target is the single-writer int32 example. The original
multi-process Lua agent and server are historical references. Their full
runtime, shared-memory concurrency and compatibility with older datagrams
have not been validated. The example uses synthetic values exclusively.

## Maintainer and licence

Rob Linton maintains the agent and this standalone demonstration. The [MIT licence](LICENSE) covers the first-party C++ software. Lua, the operating system interfaces and any other external dependencies keep their own terms.

See the [security policy](SECURITY.md) for safe use and private reporting.
