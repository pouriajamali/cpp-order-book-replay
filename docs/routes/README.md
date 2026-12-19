# Route-aware book replay

Pouria Jamali · C++20, two independent synthetic books and a synthetic shared channel

| Path | Dependencies |
| --- | --- |
| A | Valid, fresh A book and recovered shared channel |
| B | Valid, fresh B book and recovered shared channel |
| A/B | Both books and the shared channel |

From the repository root using CMake 3.20+ and a C++20 compiler:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/order-book-replay --routes fixtures/routes-isolated.csv
./build/order-book-replay --routes fixtures/routes-shared.csv
```

With multi-configuration generators use `--config Release` when building, `-C Release` with CTest, and the binary in `build/Release`. CSV shows each path's state and reason. `globalStop` shows what a whole-system stop would do for comparison. Exit 0 means input replay finished. Exit 2 means a malformed input or I/O failure. [ADR](ADR.md) · [Article](ARTICLE.md)
