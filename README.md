# Code for reproducing the results of "An Asymptotic Framework for the Integrality Gap of the Traveling Salesman Problem"

This code has been designed to reproduce the results of the paper *An Asymptotic Framework for the Integrality Gap of the Traveling Salesman Problem*, authored by Tullio Villa, Eleonora Vercesi, Janos Barta and Monaldo Mastrolilli.

The only computational results in that paper are the ones of Table 3. Hence, we briefly describe how to reproduce those results.

### ⚠️ Note for the reviewer
The notebook `example_of_reviwer.ipynb` answers Major Comment 1 of the anonymous reviewer. We will remove it from the final version of this repository, since it does not add much to the main message of the manuscript.


## Structure of this folder
```
.
├── CMakeLists.txt        # build file for the C++ code
├── main.cpp              # main function: reads the vertices and writes the results
├── graph.h / graph.cpp   # graphs, reading of the vertices and construction of x̂ (Definition 3.1)
├── tsp_p.h / tsp_p.cpp   # solver for TSP_P (minimum cost walk using every 1-edge), with Gurobi
├── gap_hat.h / gap_hat.cpp  # computation of \hat{Gap} and \hat{Gap}_0 by row generation
├── table_statistics.py   # builds the statistics of Table 3 from the files in output/
├── ancestors/            # the ancestors (to download, see below)
└──  output/              # results of our code and of the Gap Bounding algorithm
```

## Get the ancestors
You need the list of the ancestors. The ancestors have been computed in [2] and you can download them from [here](https://github.com/eleonoravercesi/gap_bounding_algorithm/tree/main/ancestors).
Put them in a folder named `ancestors`, so that you have the files `ancestors/ancestors_new_3.csv`, ..., `ancestors/ancestors_new_8.csv`.

Each file has two columns: `n`, the number of nodes, and `xi`, the vertex written as the upper triangle of $x$ row by row (e.g. `0/2 1/2 2/2 ...`).

## Get the results of the Gap Bounding Algorithm
$\widehat{Gap}$ computes upper bounds on the integrality gap of a family that are better than the ones of the Gap Bounding algorithm (GBe) introduced in [1,2]. Download their results from [here](https://github.com/eleonoravercesi/gap_bounding_algorithm/tree/main/output) and put them in the folder `output`, with the names `output/results_GBe_<k>.csv` (for example `output/results_GBe_3.csv`).

If you wish to do a direct comparison of the two algorithms on your machine, you have to run the GB algorithm first. Follow the README of [their repository](https://github.com/eleonoravercesi/gap_bounding_algorithm/tree/main).

## Get our code working
To get our code working you need a Gurobi licence. To get it:
1. Create an account on [gurobi.com](https://www.gurobi.com). If you are in academia, you can request a free academic licence.
2. Download and install the Gurobi Optimizer. Note that the `gurobipy` package from pip or conda is not enough, because it does not contain the C++ headers.
3. Activate the licence with the command `grbgetkey <your-key>` that you find on the Gurobi website.
4. If Gurobi is not installed in the default location (`/Library/gurobi*/macos_universal2` on macOS, `/opt/gurobi*/linux64` on Linux), set the variable `GUROBI_HOME`, for instance
```
export GUROBI_HOME=/Library/gurobi1302/macos_universal2
```

You also need CMake (version 3.16 or higher), a C++20 compiler and Python 3.

## Compile and run our main function
To compile our main function do
```
cmake -S . -B build
cmake --build build
```
This will create the executable `build/asymptotic_framework`. To run it for instance on the ancestors $\mathcal{A}_3$, do

```
./build/asymptotic_framework ancestors/ancestors_new_3.csv
```

This will create the file `output/ancestors_new_3_gap_hat.csv`, with one row for each ancestor and the following columns:

| Column | Meaning |
|---|---|
| `n` | number of nodes of the vertex $x$ |
| `xi` | the vertex $x$, as in the input file |
| `n_hat`* | number of nodes of $\hat{x}$ (the graph obtained from $x$ by collapsing every 1-path into a single 1-edge) |
| `m_hat`* | number of edges of $\hat{x}$ |
| `gap_hat` | the value $\widehat{Gap}(\hat{x})$ |
| `iterations` | number of iterations of the row generation used to compute `gap_hat` |
| `runtime_s` | time to compute `gap_hat`, in seconds |
| `gap_hat_0` | the value $\widehat{Gap}_0(\hat{x})$, i.e. $\widehat{Gap}$ with the costs of the fractional edges fixed to 0 |
| `iterations_0` | number of iterations of the row generation used to compute `gap_hat_0` |
| `runtime_0_s` | time to compute `gap_hat_0`, in seconds |
| `fractional_negligible` | 1 if $x$ is fractional negligible, 0 otherwise. By Lemma 4.3 this happens if and only if `gap_hat_0` = `gap_hat` |
| `error` | empty if everything went well; otherwise the reason why a value could not be computed (e.g. $\hat{x}$ has no 1-edges, so `gap_hat_0` is not defined) |

$^\ast$ for the ancestors, $\hat{{x}} = {x}$, so `n_hat = n` and `m_hat = n + k`; the two columns are useful only when the code is run on other vertices.

You can also run the executable on a single vertex, written in a `.txt` file (see `graph.h` for the format). In that case, the results are printed on the screen, together with an optimal cost and an optimal walk.

Once you have the files for all the values of $k$, you can run the Python file `table_statistics.py`:
```
python3 table_statistics.py
```
This will print the table in LaTeX and generate a file called `output/table_statistics.csv` that contains one row for each $k$ and the following columns:

| Column | Meaning |
|---|---|
| `k` | the ancestors have $n + k$ non-zero components |
| `ancestors` | number of ancestors, $\vert\mathcal{A}_k\vert$ |
| `runtime_GBe_s` | total runtime of the GBe algorithm, in seconds |
| `runtime_gap_hat_s` | total runtime of our code to compute $\widehat{Gap}$, in seconds |
| `gap_hat_lt_GBe_pct` | % of ancestors for which $\widehat{Gap}$ is strictly smaller than the GBe bound |
| `GBe_extra_iter_pct` | % of ancestors for which the GBe needs at least one extra iteration |
| `gap_hat_4_3_pct` | % of ancestors with $\widehat{Gap} = 4/3$ |
| `FN_pct` | % of ancestors that are fractional negligible |

Some columns of this last file have been used to create Table 3 of the paper.

## References
[1] Villa, T., Vercesi, E., Barta, J., & Mastrolilli, M. (2026, June). The Integrality Gap of the Traveling Salesman Problem is 4 3 if the LP Solution Has at Most n+ 6 Non-Zero Components. In International Conference on Integer Programming and Combinatorial Optimization (pp. 128-143). Cham: Springer Nature Switzerland.

[2] Villa, T., Vercesi, E., Barta, J., & Mastrolilli, M.: The Integrality Gap of the Traveling Salesman Problem is 4/3 if the LP Solution Has at Most n+8 Non-Zero Components. Optimization Online preprint (2026). https://optimization-online.org/?p=36
