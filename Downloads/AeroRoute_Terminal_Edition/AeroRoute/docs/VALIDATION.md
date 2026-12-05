# Release validation

The delivered source was built and tested in a Linux environment. The following checks passed:

- GCC C11 compilation with `-Wall -Wextra -Wpedantic -Werror`.
- Clang C11 compilation and execution of the regression tests.
- C regression suite covering indexed heap updates/ties, exact static path cost, congestion avoidance, reservation compatibility, screening clearance, duplicate/invalid registration, mid-service freeze and repair, rerouting, disconnected graph recovery, deadline priority versus FIFO, and invariants across 180 bags for each of four policies.
- AddressSanitizer and UndefinedBehaviorSanitizer run of the C regression suite.
- Native CLI demo: six delivered, one security hold, no unfinished bags.
- Standard-library HTTP test: static assets, native API, demo, invalid commands, duplicates, failure rerouting, reset, correct destination.
- JavaScript syntax check (`node --check frontend/app.js`).
- Chromium DOM interaction test using the actual dashboard and live C API via a test binding: demo, fail/repair, stepping, run, duplicate rejection, policy reset, registration, selected bag details, no JavaScript errors, and 390px mobile viewport without horizontal page overflow. Direct localhost browser navigation was blocked by the test environment's administrator policy, so browser rendering was tested with HTML/CSS/JS loaded into Chromium and API requests forwarded through Python. The normal HTTP endpoints were independently tested directly.
- Reproducible benchmark: seed 42 / 120 bags returned byte-identical CSV on repeat; all four policies delivered all 120 bags. Seed 43 / 1,000 bags also delivered all bags under all four policies.

## Sample results (synthetic, seed 42, 120 bags)

| Policy | On time | Late | Mean delivery (s) | P95 (s) |
|---|---:|---:|---:|---:|
| Static FIFO | 110 | 10 | 76.94 | 128 |
| Adaptive FIFO | 110 | 10 | 75.95 | 128 |
| Static slack | 120 | 0 | 81.31 | 231 |
| Adaptive slack | 120 | 0 | 76.40 | 219 |

These results demonstrate a trade-off: urgency-based dispatch reduced late deliveries in this scenario but increased tail latency. They are not proof of superiority for every workload. Refer to the included CSV for exact metrics.

## Release boundaries

- Windows execution could not be tested directly here; the launcher uses portable C11 and Python standard-library APIs, with Windows executable naming and instructions. A Windows GCC/Clang installation and Python are prerequisites.
- This source-only distribution intentionally omits precompiled executables. The launcher builds for your machine.
- The fixed network, synthetic timings, single-process in-memory state, local server and bounded demo log are deliberate simplifications for a third-semester DSA project. General deadlock detection, cryptographic audit logs, WebAssembly and public deployment are outside the implemented scope.
