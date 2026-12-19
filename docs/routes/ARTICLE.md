# One Feed Went Dark. Which Strategies Should Stop?

The first gap in my replay belonged to A. That made the A strategy unsafe to continue. The spread depended on A and B, so it stopped too. The question was what to do with B, whose own feed was still fresh. With a global stop, B would go quiet for a fault it could not observe. I kept it active while its dependencies were healthy.

I drew the dependency table before writing the replay. The A path needs a valid A book and the shared channel. B uses B and that same shared channel. The spread needs all three. That made the second incident easy to reason about. A gap on the shared channel stopped every path because it really did affect every path.

| Incident | A | B | A/B | Global-stop comparison |
| --- | --- | --- | --- | --- |
| A sequence gap, B fresh | Stop | Active | Stop | Stop all |
| Valid A snapshot, B stale | Active | Stop | Stop | Stop all |
| Shared channel gap | Stop | Stop | Stop | Stop all |

Recovery needed a stronger rule than simply seeing data again. An old snapshot could not clear A’s sequence floor. An incomplete or crossed snapshot could not restore a usable book. When A finally recovered, B had aged out, so the spread waited for B to advance too. For the second incident I used a distinct recovery marker for the shared channel, with its own sequence floor.

I compared the two replay traces against CSV expectations, line by line. On GCC 15.2 and CMake 4.2.3, both new cases passed together with all six original C++20 cases. The freshness window is two logical steps, chosen for the fixture. The example also assumes I already know which feeds every route consumes. It provides no evidence about production recovery times or exchange failover.

The [two runnable route demos](README.md) build on [C++20 Order Book Replay v0.1.0](https://github.com/pouriajamali/cpp-order-book-replay/tree/f19b63ed481de566afd5ec0c1e5c488d9abfbbe1).
