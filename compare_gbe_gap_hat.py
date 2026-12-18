"""Compare the \\widehat{Gap} bounds with the GBe bounds, for every k.

For each k, reads
    output/ancestors_new_<k>_gap_hat.csv   (this project: column gap_hat, runtime_s in seconds)
    output/results_GBe_<k>.csv             (GBe: column family_gapII, runtime in ms)
The two files list the same ancestors in the same order (GBe has no xi column,
so the rows are matched by position, and the n column is checked to agree).

Since \\widehat{Gap} is the exact limit of the family and GBe only an upper
estimate, we must have gap_hat <= GBe: an error is raised otherwise.

Writes output/comparison_GBe_gap_hat.csv with, for every k:
    k, ancestors, ub_max_GBe, ub_max_gap_hat, runtime_GBe_s, runtime_gap_hat_s,
    gap_hat_smaller_than_GBe
"""

import csv
from pathlib import Path

OUTPUT_DIR = Path(__file__).parent / "output"
TOLERANCE = 1e-6  # gap_hat is written with 10 digits, GBe has rounding noise


def read_rows(path):
    with open(path, newline="") as file:
        return list(csv.DictReader(file))


def gbe_runtime_in_seconds(text):
    """GBe runtimes are written like '60.69ms'."""
    if not text.endswith("ms"):
        raise ValueError(f"Unexpected GBe runtime unit: {text!r}")
    return float(text[:-2]) / 1000.0


def compare(k):
    gap_hat_rows = read_rows(OUTPUT_DIR / f"ancestors_new_{k}_gap_hat.csv")
    gbe_rows = read_rows(OUTPUT_DIR / f"results_GBe_{k}.csv")

    if len(gap_hat_rows) != len(gbe_rows):
        raise ValueError(f"k={k}: {len(gap_hat_rows)} Gap-hat rows but {len(gbe_rows)} GBe rows")

    violations = []
    smaller = 0
    for row, (gap_hat_row, gbe_row) in enumerate(zip(gap_hat_rows, gbe_rows), start=1):
        if gap_hat_row["n"] != gbe_row["n"]:
            raise ValueError(f"k={k}, row {row}: n differs ({gap_hat_row['n']} vs {gbe_row['n']}), "
                             "the files are not in the same order")
        if gap_hat_row["gap_hat"] == "":
            raise ValueError(f"k={k}, row {row}: no Gap-hat value ({gap_hat_row['error']})")

        gap_hat = float(gap_hat_row["gap_hat"])
        gbe = float(gbe_row["family_gapII"])
        if gap_hat > gbe + TOLERANCE:
            violations.append(f"row {row}: gap_hat = {gap_hat} > GBe = {gbe}")
        elif gap_hat < gbe - TOLERANCE:
            smaller += 1

    if violations:
        raise ValueError(f"k={k}: Gap-hat is strictly larger than GBe in {len(violations)} rows:\n  "
                         + "\n  ".join(violations[:10]))

    return {
        "k": k,
        "ancestors": len(gap_hat_rows),
        "ub_max_GBe": max(float(r["family_gapII"]) for r in gbe_rows),
        "ub_max_gap_hat": max(float(r["gap_hat"]) for r in gap_hat_rows),
        "runtime_GBe_s": sum(gbe_runtime_in_seconds(r["runtime"]) for r in gbe_rows),
        "runtime_gap_hat_s": sum(float(r["runtime_s"]) for r in gap_hat_rows),
        "gap_hat_smaller_than_GBe": smaller,
    }


def main():
    statistics = []
    k = 3
    while (OUTPUT_DIR / f"results_GBe_{k}.csv").exists():
        if (OUTPUT_DIR / f"ancestors_new_{k}_gap_hat.csv").exists():
            statistics.append(compare(k))
            print(f"k={k}: OK")
        else:
            print(f"k={k}: no Gap-hat file, skipped")
        k += 1

    result_path = OUTPUT_DIR / "comparison_GBe_gap_hat.csv"
    with open(result_path, "w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=statistics[0].keys())
        writer.writeheader()
        writer.writerows(statistics)
    print(f"Statistics written to {result_path}")


if __name__ == "__main__":
    main()
