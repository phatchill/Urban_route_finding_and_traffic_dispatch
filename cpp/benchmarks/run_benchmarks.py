import argparse
import csv
import datetime as dt
import math
import os
import platform
import queue
import re
import shutil
import statistics
import subprocess
import sys
import threading
import time
from pathlib import Path


ALGORITHMS = (
    "bellman_ford",
    "bfs_fewest_segments",
    "zero_one_bfs_fewest_turns",
    "dfs_reachable",
    "connected_components",
    "dijkstra_array",
    "dijkstra_indexed_heap",
)
RUNS = 5
RAW_FIELDS = (
    "dataset",
    "nodes",
    "arcs",
    "algorithm",
    "run",
    "elapsed_ms",
    "checksum",
    "secondary_metric",
    "status",
    "detail",
)
SUMMARY_FIELDS = (
    "dataset",
    "nodes",
    "arcs",
    "algorithm",
    "requested_runs",
    "completed_runs",
    "status",
    "timeout_seconds",
    "mean_ms",
    "std_ms",
    "moe_95_ms",
    "mean_pm_moe_95_ms",
    "median_ms",
    "min_ms",
    "max_ms",
)
T_CRITICAL_95 = {
    2: 12.706204736,
    3: 4.302652730,
    4: 3.182446305,
    5: 2.776445105,
}
ROOT = Path(__file__).resolve().parents[2]
CPP_DIR = ROOT / "cpp"


def safe_folder_name(name):
    cleaned = re.sub(r"[^A-Za-z0-9._-]+", "_", name).strip(" ._")
    if not cleaned:
        cleaned = "unknown-pc"
    if cleaned.upper() in {
        "CON",
        "PRN",
        "AUX",
        "NUL",
        *(f"COM{index}" for index in range(1, 10)),
        *(f"LPT{index}" for index in range(1, 10)),
    }:
        cleaned = f"_{cleaned}"
    return cleaned


def configure_and_build(build_dir):
    cmake = shutil.which("cmake")
    if cmake is None:
        raise RuntimeError("CMake was not found on PATH. Install CMake, reopen the terminal, and retry.")

    configure = [cmake]
    compiler = shutil.which("g++")
    make_program = shutil.which("mingw32-make")
    if os.name == "nt" and compiler and make_program:
        configure.extend(
            [
                "-G",
                "MinGW Makefiles",
                f"-DCMAKE_CXX_COMPILER={compiler}",
                f"-DCMAKE_MAKE_PROGRAM={make_program}",
            ]
        )
    elif os.name == "nt":
        vswhere = (
            Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
            / "Microsoft Visual Studio"
            / "Installer"
            / "vswhere.exe"
        )
        if vswhere.is_file():
            version = subprocess.run(
                [
                    str(vswhere),
                    "-latest",
                    "-products",
                    "*",
                    "-requires",
                    "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                    "-property",
                    "installationVersion",
                ],
                check=False,
                capture_output=True,
                text=True,
            ).stdout.strip()
            major = version.split(".", maxsplit=1)[0]
            year_by_major = {"15": "2017", "16": "2019", "17": "2022", "18": "2026"}
            year = year_by_major.get(major)
            if year:
                configure.extend(
                    ["-G", f"Visual Studio {major} {year}", "-A", "x64"]
                )
    configure.extend(
        [
            "-S",
            str(CPP_DIR),
            "-B",
            str(build_dir),
            "-DCMAKE_BUILD_TYPE=Release",
        ]
    )
    subprocess.run(
        configure,
        check=True,
    )
    subprocess.run(
        [cmake, "--build", str(build_dir), "--config", "Release", "--target", "benchmark_worker"],
        check=True,
    )

    names = ("benchmark_worker.exe", "benchmark_worker")
    configurations = ("", "Release", "RelWithDebInfo", "Debug", "MinSizeRel")
    for configuration in configurations:
        folder = build_dir / configuration if configuration else build_dir
        for name in names:
            candidate = folder / name
            if candidate.is_file():
                return candidate
    raise RuntimeError(f"Build completed but benchmark_worker was not found under {build_dir}")


def discover_datasets(data_root, requested):
    if requested:
        names = requested
    else:
        names = [
            folder.name
            for folder in data_root.iterdir()
            if folder.is_dir()
            and (folder / "nodes.csv").is_file()
            and (folder / "edges.csv").is_file()
        ]
        names.sort(key=lambda name: (0, int(name[1:])) if re.fullmatch(r"V\d+", name) else (1, name.lower()))

    datasets = []
    for name in names:
        folder = data_root / name
        if not (folder / "nodes.csv").is_file() or not (folder / "edges.csv").is_file():
            raise ValueError(f"{folder} must contain nodes.csv and edges.csv")
        datasets.append((name, folder))
    if not datasets:
        raise ValueError(f"No dataset folders containing nodes.csv and edges.csv found in {data_root}")
    return datasets


def read_hardware_template(label):
    template = CPP_DIR / "benchmarks" / "hardware_profile.template.txt"
    replacements = {
        "@COMPUTER_NAME@": label,
        "@OPERATING_SYSTEM@": platform.platform(),
        "@ARCHITECTURE@": platform.machine() or "fill in",
        "@PROCESSOR@": platform.processor() or "fill in",
        "@LOGICAL_CPUS@": str(os.cpu_count() or "fill in"),
    }
    contents = template.read_text(encoding="utf-8")
    for placeholder, value in replacements.items():
        contents = contents.replace(placeholder, value)
    return contents


def create_hardware_profile(profile_path, label):
    if profile_path.exists():
        return False
    profile_path.parent.mkdir(parents=True, exist_ok=True)
    profile_path.write_text(read_hardware_template(label), encoding="utf-8")
    return True


def new_run_directory(machine_dir):
    stamp = dt.datetime.now().astimezone().strftime("%Y%m%d_%H%M%S")
    candidate = machine_dir / f"run_{stamp}"
    suffix = 1
    while candidate.exists():
        candidate = machine_dir / f"run_{stamp}_{suffix:02d}"
        suffix += 1
    candidate.mkdir(parents=True)
    return candidate


def parse_worker_output(stdout):
    metadata = {}
    runs = []
    parse_errors = []
    for line in stdout.splitlines():
        if not line:
            continue
        fields = line.split(",")
        if fields[0] == "META" and len(fields) == 3:
            metadata = {"nodes": fields[1], "arcs": fields[2]}
        elif line == "WARMUP_DONE":
            continue
        elif fields[0] == "RUN" and len(fields) == 5:
            try:
                runs.append(
                    {
                        "run": int(fields[1]),
                        "elapsed_ms": float(fields[2]),
                        "checksum": float(fields[3]),
                        "secondary_metric": int(fields[4]),
                    }
                )
            except ValueError:
                parse_errors.append(f"Could not parse worker output: {line}")
        else:
            parse_errors.append(f"Unexpected worker output: {line}")
    return metadata, runs, parse_errors


def count_csv_data_rows(path):
    with path.open(newline="", encoding="utf-8-sig") as source:
        rows = csv.reader(source)
        next(rows, None)
        return sum(1 for row in rows if any(cell.strip() for cell in row))


def format_vietnamese_number(value, decimals=6):
    if not math.isfinite(value):
        return str(value)
    formatted = f"{value:,.{decimals}f}"
    return formatted.replace(",", "\0").replace(".", ",").replace("\0", ".")


def format_vietnamese_integer(value):
    return f"{value:,}".replace(",", ".")


def sample_std(values):
    if len(values) < 2:
        return None
    return statistics.stdev(values)


def margin_of_error_95(values):
    count = len(values)
    if count < 2:
        return None
    critical_value = T_CRITICAL_95.get(count)
    if critical_value is None:
        raise ValueError(f"No 95% t critical value configured for {count} samples")
    standard_error = sample_std(values) / math.sqrt(count)
    return critical_value * standard_error


def _pump_stream(stream, target_queue):
    try:
        for line in stream:
            target_queue.put(line.rstrip("\r\n"))
    finally:
        stream.close()
        target_queue.put(None)


def _collect_stderr(stream, chunks):
    try:
        chunks.append(stream.read())
    finally:
        stream.close()


def run_batch(worker, dataset, dataset_dir, algorithm, timeout_seconds):
    process = subprocess.Popen(
        [str(worker), str(dataset_dir), algorithm],
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        encoding="utf-8",
        errors="replace",
        bufsize=1,
    )
    stdout_queue = queue.Queue()
    stderr_chunks = []
    stdout_thread = threading.Thread(
        target=_pump_stream, args=(process.stdout, stdout_queue), daemon=True
    )
    stderr_thread = threading.Thread(
        target=_collect_stderr, args=(process.stderr, stderr_chunks), daemon=True
    )
    stdout_thread.start()
    stderr_thread.start()

    stdout_lines = []
    timed_out = False
    timeout_stage = ""
    phase_ms = 0.0
    eof = False

    def next_phase_label():
        if not any(line.startswith("META,") for line in stdout_lines):
            return "graph load"
        if "WARMUP_DONE" not in stdout_lines:
            return "warmup"
        completed = sum(1 for line in stdout_lines if line.startswith("RUN,"))
        return f"run {completed + 1}"

    while not eof:
        phase_label = next_phase_label()
        phase_start = time.perf_counter()
        try:
            line = stdout_queue.get(timeout=timeout_seconds)
        except queue.Empty:
            phase_ms = (time.perf_counter() - phase_start) * 1000.0
            timed_out = True
            timeout_stage = phase_label
            process.kill()
            break
        if line is None:
            eof = True
        else:
            stdout_lines.append(line)

    process.wait()
    stdout_thread.join(timeout=5.0)
    stderr_thread.join(timeout=5.0)
    stdout = "\n".join(stdout_lines)
    stderr = "".join(stderr_chunks)
    metadata, runs, parse_errors = parse_worker_output(stdout)

    complete = not timed_out and process.returncode == 0 and len(runs) == RUNS and not parse_errors
    status = "OK" if complete else ("TLE" if timed_out else "ERROR")
    detail = ""
    if timed_out:
        detail = f"{timeout_stage} exceeded {timeout_seconds:g}s limit"
    elif process.returncode != 0:
        detail = stderr.strip() or f"worker exited with code {process.returncode}"
    elif parse_errors:
        detail = "; ".join(parse_errors)
    elif len(runs) != RUNS:
        detail = f"expected {RUNS} run records, received {len(runs)}"

    nodes = int(metadata["nodes"]) if metadata.get("nodes") else count_csv_data_rows(
        dataset_dir / "nodes.csv"
    )
    arcs = int(metadata["arcs"]) if metadata.get("arcs") else ""
    raw_rows = [
        {
            "dataset": dataset,
            "nodes": format_vietnamese_integer(nodes),
            "arcs": format_vietnamese_integer(arcs) if arcs != "" else "",
            "algorithm": algorithm,
            "run": measurement["run"],
            "elapsed_ms": format_vietnamese_number(measurement["elapsed_ms"]),
            "checksum": format_vietnamese_number(measurement["checksum"]),
            "secondary_metric": format_vietnamese_integer(
                measurement["secondary_metric"]
            ),
            "status": "OK",
            "detail": "",
        }
        for measurement in runs
    ]

    if status != "OK":
        raw_rows.append(
            {
                "dataset": dataset,
                "nodes": format_vietnamese_integer(nodes),
                "arcs": format_vietnamese_integer(arcs) if arcs != "" else "",
                "algorithm": algorithm,
                "run": status,
                "elapsed_ms": format_vietnamese_number(phase_ms, 3) if timed_out else "",
                "checksum": "",
                "secondary_metric": "",
                "status": status,
                "detail": detail,
            }
        )

    return {
        "dataset": dataset,
        "nodes": format_vietnamese_integer(nodes),
        "arcs": format_vietnamese_integer(arcs) if arcs != "" else "",
        "algorithm": algorithm,
        "status": status,
        "completed_runs": len(runs),
        "times": [measurement["elapsed_ms"] for measurement in runs],
        "detail": detail,
        "raw_rows": raw_rows,
    }


def summarize_batch(batch, timeout_seconds):
    times = batch["times"]
    mean = statistics.mean(times) if times else None
    std = sample_std(times)
    moe = margin_of_error_95(times)
    mean_display = format_vietnamese_number(mean) if mean is not None else ""
    std_display = format_vietnamese_number(std) if std is not None else ""
    moe_display = format_vietnamese_number(moe) if moe is not None else ""
    timeout_display = (
        format_vietnamese_integer(int(timeout_seconds))
        if timeout_seconds.is_integer()
        else format_vietnamese_number(timeout_seconds, 3)
    )
    return {
        "dataset": batch["dataset"],
        "nodes": batch["nodes"],
        "arcs": batch["arcs"],
        "algorithm": batch["algorithm"],
        "requested_runs": RUNS,
        "completed_runs": batch["completed_runs"],
        "status": batch["status"],
        "timeout_seconds": timeout_display,
        "mean_ms": mean_display,
        "std_ms": std_display,
        "moe_95_ms": moe_display,
        "mean_pm_moe_95_ms": (
            f"{mean_display} ± {moe_display}" if mean is not None and moe is not None else ""
        ),
        "median_ms": (
            format_vietnamese_number(statistics.median(times)) if times else ""
        ),
        "min_ms": format_vietnamese_number(min(times)) if times else "",
        "max_ms": format_vietnamese_number(max(times)) if times else "",
    }


def write_csv(path, fields, rows):
    with path.open("w", newline="", encoding="utf-8-sig") as output:
        writer = csv.DictWriter(output, fieldnames=fields, delimiter=";", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


def write_run_metadata(path, label, timeout_seconds, datasets):
    started = dt.datetime.now().astimezone().isoformat(timespec="seconds")
    try:
        commit = subprocess.run(
            ["git", "rev-parse", "--short", "HEAD"],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
        ).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        commit = "unknown"

    try:
        dirty_output = subprocess.run(
            ["git", "status", "--porcelain"],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
        ).stdout.strip()
        repo_state = "dirty" if dirty_output else "clean"
    except (OSError, subprocess.CalledProcessError):
        repo_state = "unknown"

    lines = [
        f"Machine label: {label}",
        f"Started: {started}",
        f"Repository commit: {commit}",
        f"Repository state: {repo_state}",
        f"Python: {platform.python_version()}",
        "Build configuration: Release",
        "Runs per algorithm/dataset: 5",
        f"Timeout per run: {timeout_seconds:g} seconds wall clock (up to {timeout_seconds * RUNS:g} seconds for {RUNS} measured runs; graph load and warmup each have the same {timeout_seconds:g}s limit)",
        "MOE: two-sided 95% Student-t interval half-width; sample standard deviation divided by sqrt(n), using completed runs.",
        "CSV locale: semicolon-delimited; Vietnamese number format uses dot thousands and comma decimals.",
        "Floyd-Warshall: excluded",
        "Algorithm timing: C++ steady_clock around each algorithm call after 1 untimed warmup call; CSV loading is outside the timed interval.",
        "Dijkstra adjacency conversion: performed once before its five timed calls.",
        "Dijkstra weights: LENGTH; the worker rejects negative or non-finite lengths.",
        "Benchmark input source and start/target: node 0; target is the final node.",
        f"Hardware profile: ../hardware_profile.txt",
        "Datasets: " + ", ".join(name for name, _ in datasets),
        "",
    ]
    path.write_text("\n".join(lines), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(
        description="Build and run five-repeat C++ benchmarks on all data/bench datasets."
    )
    parser.add_argument(
        "--machine-name",
        help="Output folder label; defaults to this computer's hostname.",
    )
    parser.add_argument(
        "--timeout-seconds",
        type=float,
        default=60.0,
        help="Wall-clock limit for each run (also applied to graph load and warmup; default: 60s, max 300s for 5 measured runs).",
    )
    parser.add_argument(
        "--datasets",
        nargs="+",
        help="Optional dataset names, such as V100 V200; default is every valid dataset folder.",
    )
    parser.add_argument(
        "--results-root",
        type=Path,
        default=ROOT / "results",
        help="Results parent folder (default: repository results folder).",
    )
    args = parser.parse_args()

    if not math.isfinite(args.timeout_seconds) or args.timeout_seconds <= 0:
        parser.error("--timeout-seconds must be a finite number greater than zero")

    data_root = ROOT / "data" / "bench"
    try:
        datasets = discover_datasets(data_root, args.datasets)
        label = safe_folder_name(args.machine_name or platform.node() or "unknown-pc")
        machine_dir = args.results_root.resolve() / label
        profile_path = machine_dir / "hardware_profile.txt"

        build_dir = CPP_DIR / "build-benchmark"
        worker = configure_and_build(build_dir)
        profile_created = create_hardware_profile(profile_path, label)
        run_dir = new_run_directory(machine_dir)

        raw_rows = []
        summary_rows = []
        batch_count = len(datasets) * len(ALGORITHMS)
        batch_index = 0
        for dataset, dataset_dir in datasets:
            for algorithm in ALGORITHMS:
                batch_index += 1
                print(
                    f"[{batch_index}/{batch_count}] {dataset} / {algorithm}",
                    flush=True,
                )
                batch = run_batch(
                    worker,
                    dataset,
                    dataset_dir,
                    algorithm,
                    args.timeout_seconds,
                )
                raw_rows.extend(batch["raw_rows"])
                summary_rows.append(summarize_batch(batch, args.timeout_seconds))
                print(
                    f"  {batch['status']}: {batch['completed_runs']}/{RUNS} completed",
                    flush=True,
                )

        write_csv(run_dir / "raw_timings.csv", RAW_FIELDS, raw_rows)
        write_csv(run_dir / "summary.csv", SUMMARY_FIELDS, summary_rows)
        write_run_metadata(
            run_dir / "run_metadata.txt", label, args.timeout_seconds, datasets
        )
        shutil.copy2(profile_path, run_dir / "hardware_profile.txt")

        if profile_created:
            print(
                f"Created hardware profile template: {profile_path}\n"
                "Fill in the physical-core, RAM, and GPU fields; the current run contains the initial template.",
                flush=True,
            )
        print(f"Results saved to: {run_dir}", flush=True)
        return 1 if any(row["status"] == "ERROR" for row in summary_rows) else 0
    except (OSError, RuntimeError, ValueError, subprocess.CalledProcessError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
