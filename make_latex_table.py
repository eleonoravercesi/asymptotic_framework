"""Build a LaTeX table from output/comparison_GBe_gap_hat.csv.

Writes output/comparison_GBe_gap_hat.tex. The table uses booktabs, \\bm (package bm)
and a macro \\gaph for \\widehat{Gap}, to be defined in the paper, e.g.
    \\newcommand{\\gaph}{\\widehat{\\mathrm{Gap}}}
"""

import csv
from pathlib import Path

OUTPUT_DIR = Path(__file__).parent / "output"


def thousands(number):
    """12345 -> 12{,}345 (the braces avoid extra space after the comma in math mode)."""
    return f"{number:,}".replace(",", "{,}")


def seconds(value):
    return thousands(round(float(value), 2)) if float(value) >= 1000 else f"{float(value):.2f}"


def main():
    with open(OUTPUT_DIR / "comparison_GBe_gap_hat.csv", newline="") as file:
        rows = list(csv.DictReader(file))

    lines = [
        r"\begin{table}[ht]",
        r"    \centering",
        r"    \begin{tabular}{rrrrr}",
        r"        \toprule",
        r"        $k$",
        r"            & $|\mathcal{A}_k|$",
        r"            & GBe Runtime (s) & $\gaph$ Runtime (s)"
        r" & $\# \{ \bm{x} \in \mathcal{A}_k \; \vert \; \gaph(\bm{x}) < \text{GBe}(\bm{x})\}$ \\",
        r"        \midrule",
    ]
    for row in rows:
        lines.append(f"        ${row['k']}$ & ${thousands(int(row['ancestors']))}$"
                     f" & ${seconds(row['runtime_GBe_s'])}$ & ${seconds(row['runtime_gap_hat_s'])}$"
                     f" & ${thousands(int(row['gap_hat_smaller_than_GBe']))}$ \\\\")
    lines += [
        r"        \bottomrule",
        r"    \end{tabular}",
        r"    \caption{Comparison between GBe and $\gaph$ on the ancestors $\mathcal{A}_k$.}",
        r"    \label{tab:comparison_GBe_gap_hat}",
        r"\end{table}",
    ]

    tex_path = OUTPUT_DIR / "comparison_GBe_gap_hat.tex"
    tex_path.write_text("\n".join(lines) + "\n")
    print(tex_path.read_text())
    print(f"Written to {tex_path}")


if __name__ == "__main__":
    main()
