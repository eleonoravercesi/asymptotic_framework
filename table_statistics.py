"""Print the GBe vs \\widehat{Gap} statistics table (LaTeX) and save it as a CSV.

For each k, reads
    output/ancestors_new_<k>_gap_hat.csv   (gap_hat, runtime_s in seconds, fractional_negligible)
    output/results_GBe_<k>.csv             (family_gapII, iterations, runtime in ms)
The two files list the same ancestors in the same order (checked on the n column).

Columns, one row per k:
    k                    k in n + k
    ancestors            |A_k|, number of ancestors
    runtime_GBe_s        total GBe runtime (s)
    runtime_gap_hat_s    total Gap-hat runtime (s)
    gap_hat_lt_GBe_pct   % of ancestors with Gap-hat < GBe bound
    GBe_extra_iter_pct   % of ancestors needing at least one extra GBe iteration (iterations >= 1)
    gap_hat_4_3_pct      % of ancestors with Gap-hat = 4/3
    FN_pct               % of ancestors certified fractional negligible (Lemma 4.3)

Gap-hat files without the fractional_negligible column give an empty FN_pct in the CSV
and -- in the LaTeX table.
"""

import csv
from pathlib import Path

OUTPUT_DIR = Path(__file__).parent / "output"
CSV_PATH = OUTPUT_DIR / "table_statistics.csv"
FOUR_THIRDS = 4 / 3
TOLERANCE = 1e-6  # gap_hat is written with 10 digits, GBe has rounding noise


def read_rows(path):
    with open(path, newline="") as file:
        return list(csv.DictReader(file))


def gbe_runtime_in_seconds(text):
    """GBe runtimes are written like '60.69ms'."""
    if not text.endswith("ms"):
        raise ValueError(f"Unexpected GBe runtime unit: {text!r}")
    return float(text[:-2]) / 1000.0


def collect(k):
    gap_hat_rows = read_rows(OUTPUT_DIR / f"ancestors_new_{k}_gap_hat.csv")
    gbe_rows = read_rows(OUTPUT_DIR / f"results_GBe_{k}.csv")
    if len(gap_hat_rows) != len(gbe_rows):
        raise ValueError(f"k={k}: {len(gap_hat_rows)} Gap-hat rows but {len(gbe_rows)} GBe rows")

    smaller = extra_iter = four_thirds = 0
    for row, (gh, gbe_row) in enumerate(zip(gap_hat_rows, gbe_rows), start=1):
        if gh["n"] != gbe_row["n"]:
            raise ValueError(f"k={k}, row {row}: n differs ({gh['n']} vs {gbe_row['n']})")
        if gh["gap_hat"] == "":
            raise ValueError(f"k={k}, row {row}: no Gap-hat value ({gh.get('error', '')})")
        gap_hat = float(gh["gap_hat"])
        gbe = float(gbe_row["family_gapII"])
        if gap_hat > gbe + TOLERANCE:
            raise ValueError(f"k={k}, row {row}: gap_hat = {gap_hat} > GBe = {gbe}")
        smaller += gap_hat < gbe - TOLERANCE
        extra_iter += int(gbe_row["iterations"]) >= 1
        four_thirds += abs(gap_hat - FOUR_THIRDS) <= TOLERANCE

    n = len(gap_hat_rows)
    if "fractional_negligible" in gap_hat_rows[0]:
        fn_pct = 100 * sum(r["fractional_negligible"] == "1" for r in gap_hat_rows) / n
    else:
        fn_pct = None
    return {
        "k": k,
        "ancestors": n,
        "runtime_GBe_s": sum(gbe_runtime_in_seconds(r["runtime"]) for r in gbe_rows),
        "runtime_gap_hat_s": sum(float(r["runtime_s"]) for r in gap_hat_rows),
        "gap_hat_lt_GBe_pct": 100 * smaller / n,
        "GBe_extra_iter_pct": 100 * extra_iter / n,
        "gap_hat_4_3_pct": 100 * four_thirds / n,
        "FN_pct": fn_pct,
    }


def pct(value):
    return "--" if value is None else f"${value:.2f}\\%$"


def latex_table(stats):
    lines = [
        r"\begin{tabular}{crrrrrrr}",
        r"\hline",
        r"$k$ & $|\mathcal{A}_k|$"
        r" & \shortstack{Runtime\\ GBe $(s)$}"
        r" & \shortstack{Runtime\\$\gaph \; (s)$}"
        r" & $\% \; \gaph < $ GBe"
        r" & $\% \geq 1$ GBe iter"
        r" & $\% \; \gaph(\bm{x}) = \nicefrac{4}{3}$"
        r" & \% FN \\",
        r"\hline",
    ]
    for s in stats:
        lines.append(
            f"${s['k']}$ & ${s['ancestors']}$"
            f" & ${s['runtime_GBe_s']:.2f}$ & ${s['runtime_gap_hat_s']:.2f}$"
            f" & {pct(s['gap_hat_lt_GBe_pct'])} & {pct(s['GBe_extra_iter_pct'])}"
            f" & {pct(s['gap_hat_4_3_pct'])} & {pct(s['FN_pct'])} \\\\"
        )
    lines += [r"\hline", r"\end{tabular}"]
    return "\n".join(lines)


def main():
    stats = []
    k = 3
    while (OUTPUT_DIR / f"results_GBe_{k}.csv").exists():
        if (OUTPUT_DIR / f"ancestors_new_{k}_gap_hat.csv").exists():
            stats.append(collect(k))
        k += 1
    if not stats:
        raise SystemExit("No matching GBe / Gap-hat files found in output/")

    with open(CSV_PATH, "w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=stats[0].keys())
        writer.writeheader()
        for s in stats:
            writer.writerow({key: "" if v is None else (f"{v:.2f}" if isinstance(v, float) else v)
                             for key, v in s.items()})

    print(latex_table(stats))
    print(f"\nCSV written to {CSV_PATH}")


if __name__ == "__main__":
    main()
