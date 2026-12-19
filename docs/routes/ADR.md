# Stop the routes that depend on missing data

**Decision.** Choose explicitly modeled route dependencies over stopping every path on an isolated gap. Stop all three paths for the synthetic shared gap because all consume that channel. Report the global-stop alternative for comparison.

**Stop and resume.** An affected book needs a snapshot at or beyond its sequence floor, with both sides present and uncrossed. A route requires a book with both sides and data no older than two logical steps. The spread needs both fresh books. The shared channel needs its own recovery marker at or beyond the gap. These are fixture conventions.

**Ownership.** The Tech Lead chooses route dependencies and recovery prerequisites. Simulated Market Data Operations supplies evidence of snapshot/sequence recovery. This offline replay does not have live order controls or operator authentication.
