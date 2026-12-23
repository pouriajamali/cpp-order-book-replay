# C++20 Order Book Replay

[Two-book route recovery · v0.2.0](https://github.com/pouriajamali/cpp-order-book-replay/releases/tag/v0.2.0) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

<!-- portfolio-case-T3 -->
## Two-book route recovery

A + shared → A lane · B + shared → B lane · A + B + shared → spread.

[Offline demo and local checks](docs/routes/README.md) · [Design decision](docs/routes/ADR.md) · [Case study](docs/routes/ARTICLE.md)

Author and maintainer: [Pouria Jamali](https://github.com/pouriajamali).

A single-instrument replay tool that stops emitting bid and ask quotes when an update is missing. Run a synthetic stream from a file, inspect the decision for every record, and see a complete snapshot restore the quote.

**Author and maintainer** · [Pouria Jamali](https://github.com/pouriajamali) · [MIT License](LICENSE)

## Quickstart

Use a C++20 compiler and CMake 3.20 or newer. From the source root, build and run the recovery example.

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/order-book-replay fixtures/recovery.csv
```

With a multi-configuration generator, run the executable from `build/Release/` instead. With MSVC it is `build/Release/order-book-replay.exe`.

The output includes these rows. A missing update makes all four quote fields empty until a valid snapshot restores synchronization.

```csv
line,sequence,result,synchronized,bid_ticks,bid_quantity,ask_ticks,ask_quantity
3,101,duplicate,true,100,2,102,3
4,103,gap,false,,,,
5,104,waiting-for-snapshot,false,,,,
6,103,stale-snapshot,false,,,,
7,104,invalid-snapshot,false,,,,
8,104,snapshot,true,98,5,103,4
```

```mermaid
flowchart LR
    A[Snapshot 100] --> B[Update 101]
    B --> C[Update 103 creates a gap]
    C --> D[Quote unavailable]
    D --> E[Valid snapshot 104]
    E --> F[Bid 98, ask 103]
```

## Input and output

Input is a headerless, comma-separated text file. A snapshot replaces the complete book, with zero or more distinct price levels. An update sets the absolute quantity of one price level. A quantity of zero removes that level. Prices are positive integer ticks. The sequence is an unsigned 64-bit integer. Empty lines and lines beginning with `#` are skipped. Whitespace in fields and CSV quoting are unsupported.

```text
snapshot,100,bid:99:4,ask:102:3
update,101,bid:100:2
```

The tool applies sequential updates and ignores older updates. It recognizes an identical repeat of the most recent applied update. A different payload at that sequence, an invalid contiguous update, or a gap makes the book unsynchronized. While waiting, each observed update raises the minimum acceptable snapshot sequence if its sequence is newer. A valid snapshot at or above that minimum replaces the book. A synchronized book still needs both sides to emit a quote.

The first column reports the physical input line. The command exits `0` after a complete replay, including scenarios where quotes are unavailable. It exits `2` for malformed input or an I/O error. Rows emitted before an error can remain on stdout. CTest matches output and exit behavior against six fixtures, including duplicate, gap, snapshot recovery, conflicting update, sequence limits and malformed input.

## Scope

This is an in-memory reference for one synthetic instrument on an ordered input stream. It has no feed connection, matching engine, venue-specific recovery policy, or benchmark claim. A crossed quote check, history-wide payload conflict detection, and sequence wrap handling are outside the algorithm implemented here.

If you try the recovery example, an issue with your compiler version and any difference from `fixtures/recovery.expected.csv` makes review straightforward.
