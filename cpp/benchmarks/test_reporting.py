import csv
import tempfile
import unittest
from pathlib import Path

from cpp.benchmarks.run_benchmarks import (
    RAW_FIELDS,
    format_vietnamese_number,
    format_vietnamese_integer,
    margin_of_error_95,
    summarize_batch,
    write_csv,
)


class BenchmarkReportingTests(unittest.TestCase):
    def test_vietnamese_number_format(self):
        self.assertEqual(format_vietnamese_number(1234.5, 1), "1.234,5")
        self.assertEqual(format_vietnamese_number(0.75, 2), "0,75")
        self.assertEqual(format_vietnamese_integer(100000), "100.000")

    def test_margin_of_error_for_five_runs(self):
        expected = 2.776445105 * (2.5**0.5) / (5**0.5)
        self.assertAlmostEqual(margin_of_error_95([1, 2, 3, 4, 5]), expected)

    def test_margin_of_error_requires_at_least_two_runs(self):
        self.assertIsNone(margin_of_error_95([]))
        self.assertIsNone(margin_of_error_95([4.2]))

    def test_summary_displays_mean_plus_margin_of_error(self):
        batch = {
            "dataset": "V100",
            "nodes": "100",
            "arcs": "318",
            "algorithm": "dijkstra_indexed_heap",
            "status": "OK",
            "completed_runs": 5,
            "times": [1, 2, 3, 4, 5],
        }
        summary = summarize_batch(batch, 60.0)
        self.assertEqual(summary["mean_ms"], "3,000000")
        self.assertTrue(summary["mean_pm_moe_95_ms"].startswith("3,000000 ± "))
        self.assertEqual(summary["timeout_seconds"], "60")

    def test_csv_uses_semicolon_columns_with_decimal_comma(self):
        row = {field: "" for field in RAW_FIELDS}
        row["elapsed_ms"] = format_vietnamese_number(1234.5, 1)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "raw.csv"
            write_csv(path, RAW_FIELDS, [row])
            with path.open(newline="", encoding="utf-8-sig") as source:
                written = next(csv.DictReader(source, delimiter=";"))
        self.assertEqual(written["elapsed_ms"], "1.234,5")


if __name__ == "__main__":
    unittest.main()
