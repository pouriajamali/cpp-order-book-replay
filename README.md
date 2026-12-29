# C++20 Order Book Replay

[Release v0.3.0](https://github.com/pouriajamali/cpp-order-book-replay/releases/tag/v0.3.0) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

<!-- portfolio-case-T3 -->
A C++20 replay for developers testing which quote consumers should pause during a market-data incident. Replay synthetic sequence gaps and crossed quotes locally and inspect the first event that makes each route usable again.

**Author and maintainer** · [Pouria Jamali](https://github.com/pouriajamali) · [MIT License](LICENSE)

## Two-book route recovery

A route uses its own book and the shared channel. The A/B spread route uses both books and the shared channel. If A's best bid exceeds its best ask, A and the spread stop while a healthy B can keep quoting. A shared gap stops all three.

```mermaid
flowchart LR
    A["Book A crosses"] --> QA["A quote stops"]
    A --> S["A/B spread stops"]
    B["Book B stays fresh"] --> QB["B quote stays active"]
    R["A recovers while B stays fresh"] --> ALL["All routes active"]
```

## Quickstart

Use a C++20 compiler and CMake 3.20 or newer. The project has no third-party build dependencies. From the source root, build and run the crossed-quote and single-book recovery examples.

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/order-book-replay --route-quotes fixtures/routes-cross-update.csv
./build/order-book-replay fixtures/recovery.csv
```

With a multi-configuration generator, run the executable from `build/Release/` instead. With MSVC it is `build/Release/order-book-replay.exe`.

With `--route-quotes`, the row for A's crossing update shows `STOP:A-crossed` for A and the spread, all four of A's quote fields are empty, and B still shows `200,2,202,3`. The full input, expected CSV, reason order and recovery rules are in the [route demo](docs/routes/README.md) and [design decision](docs/routes/ADR.md).

## Single-book recovery

A missing update makes all four quote fields empty until a valid snapshot restores synchronization.

```csv
line,sequence,result,synchronized,bid_ticks,bid_quantity,ask_ticks,ask_quantity
3,101,duplicate,true,100,2,102,3
4,103,gap,false,,,,
5,104,waiting-for-snapshot,false,,,,
6,103,stale-snapshot,false,,,,
7,104,invalid-snapshot,false,,,,
8,104,snapshot,true,98,5,103,4
```

### Single-book input and output

Input is a headerless, comma-separated text file. A snapshot replaces the complete book, with zero or more distinct price levels. An update sets the absolute quantity of one price level. A quantity of zero removes that level. Prices are positive integer ticks. The sequence is an unsigned 64-bit integer. Empty lines and lines beginning with `#` are skipped. Whitespace in fields and CSV quoting are unsupported.

```text
snapshot,100,bid:99:4,ask:102:3
update,101,bid:100:2
```

The tool applies sequential updates and ignores older updates. It recognizes an identical repeat of the most recent applied update. A different payload at that sequence, an invalid contiguous update, or a gap makes the book unsynchronized. While waiting, each observed update raises the minimum acceptable snapshot sequence if its sequence is newer. A valid snapshot at or above that minimum replaces the book. A synchronized book still needs both sides to emit a quote.

The first column reports the physical input line. Both replay modes exit `0` after a complete replay, including scenarios where quotes are unavailable. They exit `2` for malformed input or an I/O error. Rows emitted before an error can remain on stdout. CTest checks both modes against exact CSV, including the original six single-book fixtures.

## Versions and source downloads

Version 0.3.0 defines crossed-quote handling for the two-book profile and adds `--route-quotes` to display gated top-of-book prices and quantities. Use the [v0.3.0 release](https://github.com/pouriajamali/cpp-order-book-replay/releases/tag/v0.3.0) for the signed commit and tag, source ZIP and `SHA256SUMS.txt`. Compare the ZIP digest with `sha256sum -c SHA256SUMS.txt` or PowerShell's `Get-FileHash -Algorithm SHA256`. The original route recovery release is [v0.2.0](https://github.com/pouriajamali/cpp-order-book-replay/releases/tag/v0.2.0). Its [case study](docs/routes/ARTICLE.md) describes that release.

## Scope

This is an in-memory replay for ordered, synthetic streams. The freshness window uses logical time. The spread output reports route availability. Feed connectivity, matching, venue-specific recovery, history-wide payload conflict detection and sequence wrap handling are outside the scope. These examples support no production or benchmark claims.

If you try the recovery example, an issue with your compiler version and any difference from `fixtures/recovery.expected.csv` makes review straightforward.
