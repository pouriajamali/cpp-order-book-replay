# Stop the routes that depend on missing data

**Decision.** Choose explicitly modeled route dependencies over stopping every path on an isolated gap. Stop all three paths for the synthetic shared gap because all consume that channel. Report the global-stop alternative for comparison.

**Quote rule.** A book is crossed when its highest bid is strictly above its lowest ask. Equal prices form a locked, usable quote. Both sides must exist and the last accepted snapshot or contiguous update must be at most two logical steps old. Only an active route can emit a quote.

**Crossed update.** Apply the contiguous update to the internal book and advance its sequence. Withhold the quote as long as the book stays crossed. A subsequent contiguous update that produces a complete, uncrossed book or an accepted replacement snapshot can restore the quote. If a gap or conflict intervenes, a valid snapshot is required.

**Crossed snapshot.** A fresh snapshot with valid levels and a crossed best quote blocks a previously synchronized book immediately. The snapshot cannot install its levels or refresh the book. A complete, valid, uncrossed replacement snapshot at or above the recovery floor is required. The crossed snapshot raises the floor to its sequence, and updates observed while waiting may raise it further. When the book was already waiting for synchronization, it retains that stop reason. Old snapshots, incomplete snapshots and invalid level sets leave the current book and freshness unchanged. Snapshot checks run in this order after parsing: sequence, level validity and uniqueness, both sides, then crossing.

**Stop reason order.** A shared gap takes precedence on every route until a restore marker reaches its sequence. Otherwise each book reports its sequence or snapshot stop, then a missing side, then a crossed update, then staleness. A sequence or snapshot stop is `unsynchronized` for an uninitialized book or a sequence failure, and `crossed` when a rejected crossed snapshot halted a synchronized book. The spread reports both blocked dependencies in A-then-B order. Stale events and duplicates cannot refresh a quote. The shared marker clears only the shared stop, so the resulting route states reflect each book's current condition.

**Ownership.** The Tech Lead chooses route dependencies and recovery prerequisites. Simulated Market Data Operations supplies evidence of snapshot/sequence recovery. This offline replay does not have live order controls or operator authentication.
