# reeltm · tagged readings over UDP

A C++11 experiment in batching sensor readings. The sender takes the first
reading for each tag in a 20 ms frame. A full datagram can leave early, but
the sender remembers which tags it has already seen until the frame ends.

This repository preserves the 2018–2019 agent history and adds a small
loopback demonstration. The demo uses the agent's packet admission rules and
wire format with a process-local buffer. It needs no Lua installation,
background service or external network connection.

## Run the example

Use CMake 3.20+ and a C++11 compiler on Linux or macOS. From the repository root:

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

| Input time | Tag | Value | Sender decision |
|---:|---:|---:|---|
| 0 ms | 70001 | 214 | Open a frame and keep the reading. |
| 5 ms | 12 | −7 | Add a different tag to the same packet. |
| 9 ms | 70001 | 999 | Keep the earlier value and discard this duplicate. |
| 20 ms | 70001 | 215 | Send the first frame and accept the new value. |

The caller supplies monotonic timestamps so the boundary case is reproducible.
The last datagram leaves on an explicit flush. An idle producer must arrange its
own flush, since no timer runs in the background.

If a sink throws, the writer retains the buffered readings and their tags.
An explicit retry of the flush sends the same bytes. A sink that completes
delivery before reporting an error can therefore deliver a duplicate.
The [retry test](tests/frame.cpp) checks both the failed flush and the next frame.

## Why the packet boundary matters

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

## Measure the local path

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

## Code and history

| Start here | What to look for |
|---|---|
| [Shared wire definitions](reeltm_agent/level1/wire.h) | Admission decisions, field widths, byte order and packed layout. |
| [Frame adapter](demo/frame.h) | Per-frame tag state, per-packet space, explicit flush and strict int32 decoding. |
| [Loopback harness](demo/loopback.cpp) | UDP sockets, repeatable workload and end-to-end verification. |
| [Historical agent](reeltm_agent/level1/packet.cpp) | Shared-memory packet rotation, locking and table-backed tag lookup. |
| [Lua workload](reeltm_agent/hello.lua) | Original producer calls for several numeric widths and strings. |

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
