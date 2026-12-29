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
./build/order-book-replay --route-quotes fixtures/routes-cross-update.csv
./build/order-book-replay --route-quotes fixtures/routes-cross-snapshot.csv
```

With multi-configuration generators use `--config Release` when building, `-C Release` with CTest, and the binary in `build/Release`.

The headerless input uses `time,feed,event,sequence[,levels...]`. Logical time is a nondecreasing unsigned integer. A and B accept `snapshot` and `update` with the same level syntax as the single-book CLI. The shared channel accepts `gap` and `restore` without levels. Each feed has its own sequence state.

`--routes` prints the route states and reasons in the v0.2.0 CSV layout. `--route-quotes` appends four fields per book, populated only while that book's route is active. `spread` is the availability of a route that needs both books. `globalStop` shows the comparison with a whole-system stop. Exit 0 means the replay finished. Exit 2 means malformed input or an I/O failure.

Selected rows from the [crossing-update demo](../../fixtures/routes-cross-update.expected.csv):

```csv
time,feed,eventResult,A,B,spread,globalStop,A_bid_ticks,A_bid_quantity,A_ask_ticks,A_ask_quantity,B_bid_ticks,B_bid_quantity,B_ask_ticks,B_ask_quantity
2,A,update,STOP:A-crossed,ACTIVE,STOP:A-crossed,STOP,,,,,200,2,202,3
4,A,update,ACTIVE,STOP:B-stale,STOP:B-stale,STOP,100,2,102,3,,,,
5,B,update,ACTIVE,ACTIVE,ACTIVE,ACTIVE,100,2,102,3,199,8,199,1
```

At time 2 the contiguous A update crosses A. At time 4 a second contiguous A update removes the crossing level, but B has become stale. At time 5 B's best bid and ask are equal and both routes can quote. See the [recovery policy](ADR.md) and the [v0.2.0 case study](ARTICLE.md).
