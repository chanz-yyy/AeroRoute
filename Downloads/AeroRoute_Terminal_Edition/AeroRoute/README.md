# AeroRoute — Adaptive Airport Baggage Routing Simulator

A third-semester Data Structures and Algorithms project written in C11. This upgraded version of the Airport Baggage Router replaces independent shortest-queue allocation with a directed, weighted conveyor network, dynamic path finding, priority scheduling, discrete-event simulation, and a browser dashboard driven by the actual C engine.

## Quick start (Windows / VS Code)

1. Extract the ZIP. Open the **AeroRoute** folder in VS Code (the folder containing this README and Makefile).
2. Install Python 3.10+ and a C compiler (GCC or Clang). If you do not have GCC, install MSYS2 from https://www.msys2.org/; in the MSYS2 UCRT64 terminal run `pacman -S --needed mingw-w64-ucrt-x86_64-gcc` after following MSYS2's update instructions. Add `C:\msys64\ucrt64\bin` to your Windows PATH (adjust if installed elsewhere). Restart VS Code.
3. In the VS Code PowerShell terminal verify `python --version` and `gcc --version` (or `clang --version`). If Python is available as `py` instead, use `py` below.
4. Run:

```powershell
python tools/serve.py
```

The launcher compiles the C program and opens **http://127.0.0.1:8765** in your browser. If the browser does not open automatically, enter that URL manually. Keep the terminal open while using it; Ctrl+C stops the server. No pip, npm or other project dependencies are needed. If the port is busy, use `python tools/serve.py --port 8766` and open the corresponding URL.

Do not open frontend/index.html directly or use Live Server: the dashboard needs the native C API served by the launcher. The server is local-only and is not intended for public hosting. All tabs share a single simulation; Reset and Load demo replace the current simulation.

## Linux / macOS

Install Python 3 and GCC/Clang, then run `python3 tools/serve.py`. Alternatively run `make` and then `python3 tools/serve.py --no-build`. The Makefile is optional on Windows.

## Best demonstration for evaluation

1. Start the dashboard. Keep **Adaptive · Min slack** selected. Click **Load demo**. Seven bags arrive together, destined for three flights; BAG-105 is marked for security hold.
2. Click BAG-101 in the tracking table to show its current route plan. Select conveyor E1 (Screened → Upper sorter), then click **Fail belt** before advancing. The belt turns red.
3. Click **Next event** repeatedly or **Auto play** to advance virtual time. Inspect the changed planned routes and rerouting messages. All routing is executed by C, not JavaScript.
4. Click **Run to idle**. Since E1 has alternatives, six bags reach the appropriate flight and one remains on security hold. Repair E1 to restore the network.
5. To demonstrate physical failure recovery, load the demo again, select E0 (Check-in → Screened), fail it, click **+10 seconds**, and observe that committed bags remain on E0. Repair E0 and run to idle. The interrupted service resumes; bags do not teleport.
6. Register `BAG-101` again and show duplicate rejection. Register a new bag with screening set to Security hold; run and show that it cannot reach a flight.
7. For priority scheduling, reset the adaptive/min-slack policy; fail E0, set flight C's deadline to 20 seconds, register FIRST for A, then URGENT for C. Repair E0 and inspect its queue: URGENT is first. Repeat with Static Dijkstra · FIFO after resetting, and FIRST is first. Once on the belt, FIFO applies regardless of urgency.
8. Export a JSON snapshot if desired. To compare policies quantitatively, use the benchmark command below.

See `docs/ALGORITHMS.md` for explanation, complexity, design assumptions and viva preparation. See `docs/VALIDATION.md` for test results and limitations.

## Compile manually and run tests (PowerShell)

```powershell
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude src/main.c src/engine.c src/heap.c src/output.c -o aeroroute.exe
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude tests/test_engine.c src/engine.c src/heap.c src/output.c -o test_engine.exe
.\test_engine.exe
.\aeroroute.exe --demo
.\aeroroute.exe --benchmark 42 120
```

On Linux/macOS: `make all test`, `./aeroroute --demo`, `make benchmark`. The terminal demo prints a JSON state snapshot. The benchmark prints CSV. To save results in PowerShell use ` .\aeroroute.exe --benchmark 42 120 | Set-Content -Encoding utf8 benchmark.csv`; on Linux/macOS use `./aeroroute --benchmark 42 120 > benchmark.csv`.

A deterministic 120-bag sample is included in `scenarios/benchmark_seed42.csv`. A different seed or workload can produce different outcomes. Up to 1,000 unique bags can be registered per simulation.

## Terminal interface

Run `.\aeroroute.exe --json` or `./aeroroute --json`. Type one command per line; each command returns one JSON snapshot. This is the same interface used by the browser's Python bridge.

| Command | Action |
|---|---|
| `status` | Current simulation |
| `reset 3` | Reset using adaptive / min slack (0 static FIFO, 1 adaptive FIFO, 2 static slack, 3 adaptive slack) |
| `demo` | Reset current policy and load seven example bags |
| `add BAG-200 A pass` | Register a bag, flight A/B/C, screening pass or hold |
| `fail 1` / `repair 1` | Fail / repair edge E1 |
| `reserve 1 A` / `release 1` | Reserve new admissions on E1 for A / release reservation |
| `deadline C 50` | Set absolute virtual loading deadline (seconds) |
| `step` | Process next timestamp of pending events |
| `advance 30` | Advance to absolute time 30 seconds |
| `run` | Process all runnable events; blocked bags may remain |
| `quit` | Exit |

## Structure

- `include/engine.h`: data structures and interfaces
- `src/engine.c`: graph, Dijkstra, linked queues, hash registry, scheduling, simulation, screening and failure recovery
- `src/heap.c`: indexed binary min-heap
- `src/output.c`: state serialization, metrics and deterministic benchmark
- `src/main.c`: native command interface
- `frontend/`: dashboard (rendering and controls only)
- `tools/serve.py`: local HTTP bridge and automatic build
- `tests/`: C regression suite and Python API smoke test
- `scenarios/`: sample benchmark output
- `docs/`: algorithms, limitations and validation

This is an academic model, not production airport control software. All times, capacities, flight identifiers, and arrivals are synthetic.
