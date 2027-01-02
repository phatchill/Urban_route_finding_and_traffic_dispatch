# C++ algorithm benchmarks

This runner benchmarks the algorithms available on `main` and the two Dijkstra
implementations. It does not run Floyd-Warshall.

## Run it

Requirements: Python 3, CMake, and a C++17 compiler. On Windows, either an
MSYS2 `g++` plus `mingw32-make` or Visual Studio with its C++ workload works.
The runner uses only Python's standard library; no pip packages are needed.

From the repository root in PowerShell:

```powershell
python cpp/benchmarks/run_benchmarks.py
```

The script configures and builds the C++ `benchmark_worker` in Release mode,
then runs five repetitions for every dataset folder under `data/bench`.
Each individual run has a 60-second wall-clock limit (so up to 300 seconds total
for the five measured runs; graph loading and the warmup call each have the same
60-second limit). If a run times out, it is recorded as `TLE`, remaining runs for
that batch are skipped, and the runner continues with the remaining batches.

The default machine label is the computer's hostname. To choose a clearer name:

```powershell
python cpp/benchmarks/run_benchmarks.py --machine-name "VH-Laptop"
```

For a quick smoke test, select a small dataset:

```powershell
python cpp/benchmarks/run_benchmarks.py --datasets V100
```

Each run gets a timestamped folder:

```text
results/<machine-name>/run_<timestamp>/
```

It contains:

- `raw_timings.csv`: each completed run, plus any TLE/error marker.
- `summary.csv`: mean, sample standard deviation (`std_ms`, `ddof=1`), 95% MOE, mean ± MOE, median, minimum, and maximum time by dataset and algorithm.
- `run_metadata.txt`: build/run settings and the source commit.
- `hardware_profile.txt`: a copy of the machine's hardware profile.

The first run also creates `results/<machine-name>/hardware_profile.txt`.
Fill in the physical CPU core count, RAM, and GPU there. Future runs copy that
profile into their timestamped result folders. Existing result folders are not
overwritten.

The summary reports both the sample standard deviation (`std_ms`, `ddof=1`) and
a two-sided **95% Student-t margin of error** (`moe_95_ms`, `mean_pm_moe_95_ms`)
for the mean timing, computed from the completed runs. If fewer than two runs
completed, `std_ms`, `moe_95_ms`, and `mean_pm_moe_95_ms` are left blank. CSV
files use semicolons between columns and Vietnamese number formatting (for
example `1.234,5`), so decimal commas remain unambiguous in spreadsheet
programs.

## What is timed

The C++ worker loads each graph before timing, performs one untimed warmup
call (not recorded in the CSV or summary), and then uses `steady_clock` around
each of the five measured algorithm calls, so CSV loading and process startup
are not included in the reported algorithm time. Dijkstra's graph-to-adjacency
conversion is also outside its timed calls. The Python runner enforces the
60-second limit separately for graph loading, the warmup call, and each of the
five timed runs (up to 300 seconds for the five timed runs).

Algorithms run from node `0` to the final node where a source and target are
needed. Bellman-Ford and Dijkstra use `LENGTH`; Dijkstra checks that its edge
weights are finite and non-negative. The two Dijkstra variants are
`dijkstra_array` and `dijkstra_indexed_heap`. If a target node is unreachable,
Bellman-Ford reports `1e18` while Dijkstra reports `inf`.

## Run reporting tests

Run the unit tests from the repository root (so `cpp` is importable as a
package):

```bash
python -m unittest cpp/benchmarks/test_reporting.py -v
```

On Linux/macOS, use `python3` if `python` is not available.

To benchmark on another computer, use the same commands from that machine's
clone. The hostname creates a separate output folder automatically; use
`--machine-name` if you want to set the label manually.

The algorithms have different goals, so their times are not all direct
like-for-like comparisons. The two Dijkstra versions are directly comparable;
Bellman-Ford can also be compared on the same LENGTH weights. BFS and DFS
measure different tasks.
