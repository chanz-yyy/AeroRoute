# Design and viva guide

## Problem statement
Deliver tagged bags to their assigned flight loading stations in a directed conveyor network, minimizing congestion and late delivery while respecting belt availability, capacity, screening and reservations.

## Data structures

| Structure | Purpose | Complexity |
|---|---|---|
| Adjacency list (edge array with next indices) | Directed conveyor graph | O(V+E) graph storage |
| Indexed binary min-heap | Dijkstra distance updates | O(log V) insert/update/extract |
| Indexed binary min-heap | Dispatch waiting bags by priority | O(log B) per heap operation |
| Intrusive linked FIFO | Physical conveyor queue; bag stores next index | O(1) enqueue/dequeue |
| Open-addressed hash table (linear probing) | Unique baggage tags | Expected O(1) lookup, worst O(B) |
| Binary min-heap of timestamped events | Next conveyor completion | O(log K) insertion/removal |
| Fixed arrays | Flight destinations, deadlines and bag records | O(1) indexed access |

The teaching model has 10 nodes, 16 edges, 3 flights and up to 1,000 baggage records. Graph adjacency lists use indices rather than pointers to simplify ownership and memory management. The heap has fixed maximum storage, but Dijkstra initializes only the first V positions. Event storage grows dynamically. Overall storage is O(V+E+B+K) conceptually, with fixed maximum buffers for bags, graph, heaps and the hash registry. K includes obsolete events until discarded. The 80-entry operational log is a circular buffer.

## Routing

Each edge models a serial service station. `time` is its per-bag service duration in virtual seconds, `load` includes the active bag and committed queued bags, and `cap` is maximum committed occupancy. Service rate is 1/time. The static policy uses the base service time; adaptive policy uses:

    cost = time + load * time + 6 * (load/cap)^2

This estimates queued work and adds a nonlinear congestion penalty. It does not measure actual remaining work on the active bag. All edge costs are positive. Failed, incompatible reserved and full edges are excluded from the candidate path. Dijkstra uses a distance array, predecessor edge array and indexed min-heap to compute a minimum-cost path for the current state. Complexity O((V+E) log V), excluding fixed buffer allocation. This is a snapshot heuristic, not a guarantee of globally optimal future routing. The entire remaining path must be feasible at planning time; this conservative choice may delay admission when a downstream belt is temporarily full.

The graph is a fixed directed acyclic network, with E0 the mandatory screening edge. Bags cannot travel backwards or enter the wrong destination. The next edge is recomputed at each dispatch, including after completion, arrival, failure, repair and reservation changes. Reroute count records a changed next edge compared with a previous stored plan, not initial route choices.

## Scheduling

FIFO policies rank waiting bags by original registration time and registration order. Slack policies rank by `deadline - now - estimated remaining cost`; lower values have higher priority. The estimate is recomputed at dispatch boundaries. When the capacity-constrained route is unavailable, the scheduler estimates a path ignoring occupancy if possible, but dispatch still requires a feasible path. Priorities are frozen within each dispatch batch; routing is recalculated for each admitted bag. Ties use registration order. Physical conveyor queues always process FIFO. Priority cannot overtake bags already committed to a conveyor.

For B registered bags and W waiting bags, a dispatch scans B records, builds a heap using repeated insertion (O(W log W)), and invokes O(W) Dijkstra computations (with a constant-factor increase for slack estimation). Overall dispatch O(B + W log W + W(V+E) log V). This is more expensive than original O(C) shortest-queue allocation, but solves a richer graph problem. Starvation is possible under continuous urgent traffic; no fairness guarantee is claimed.

## Event simulation and fault recovery

The engine advances to the next timestamp, completes all valid events at that timestamp in sequence order, then dispatches waiting bags. Events carry a generation number. A failure invalidates a pending completion by incrementing the edge generation, freezes the active bag's remaining service time, and retains the entire queue. Repair schedules a new completion with the remaining time. Stale events cannot deliver bags twice. Other bags route around failures if a feasible path exists. If no route exists, bags wait at junctions until the topology or capacity changes. The fixed DAG and unlimited node holding buffers avoid circular resource waits; the model does not implement general cyclic-network deadlock detection.

## Security and validation

Unique tag checking uses FNV-1a hashing and linear probing (not cryptographic hashing). Input tags are restricted to 1–31 letters, digits, hyphens and underscores. The simulation rejects unknown flights and duplicate IDs. Every admitted bag must complete E0 screening; a failed result enters a terminal security-hold state. A destination check ensures delivery only after clearance and at the correct flight. Reservations affect future edge admissions, not bags already committed. The last 80 events are visible and exportable in snapshots. This is not a tamper-proof audit log, actual screening technology or authentication system.

## Benchmark and limitations

Four policies are compared on the same topology, arrival sequence, deadlines and failure schedule for a seed: static/FIFO, adaptive/FIFO, static/slack and adaptive/slack. The benchmark creates a synthetic burst, fails E1 at the first arrival at or after t=20, repairs at the first arrival at or after t=45 (or at t=45 after the final arrival if necessary), and runs all pending movement. It reports delivered, on-time, late, unfinished, average and 95th-percentile delivery time, route calls, reroutes, peak waiting, elapsed virtual time and throughput. Mean/P95 apply only to delivered bags. A bag arriving after a loading deadline is recorded as late rather than actually loaded onto a departed flight; the final station represents arrival at the loading area. No real-world performance claims are made.

The dashboard talks to the native executable via a local Python HTTP bridge. JavaScript displays the data, never computes routes. WebAssembly is not included because it adds compiler/toolchain complexity. The project intentionally omits a topology editor, production deployment, cryptographic audit chains and machine learning. All state is in memory; exports are snapshots, not restart checkpoints.

## Viva questions

- Why use an adjacency list instead of an adjacency matrix? Sparse graphs store only actual edges and allow efficient outgoing-edge iteration.
- Why not BFS? Edges have unequal positive costs; BFS minimizes number of hops, not weighted cost.
- Why not use a priority queue on the physical belt? A physical conveyor cannot overtake committed baggage. Priority is used before admission.
- What happens if a conveyor fails mid-service? Generation invalidates the old event, remaining service time is saved, and repair schedules completion without moving the bag artificially.
- How is duplicate baggage detected? Hash lookup before registration; collisions resolve by linear probing.
- What happens if no route exists? Hold at the current node, or remain on a failed committed edge until repair; no teleportation.
- Why compare four policies? Separates the effects of congestion-aware routing and deadline-aware scheduling.
- Is the adaptive algorithm always better? No; it can increase rerouting or tail latency. Results depend on workload and model assumptions.
