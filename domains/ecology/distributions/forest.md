# How far does a forest intensity model transfer?

The same fitted family can do well on individual withheld cells and poorly a short distance away. In this plot, adding eight smooth spatial predictors reduces held-out deviance for interleaved cells. With a 50 m gap around withheld strips, the same procedure predicts 7,235 stems across a plot with 3,604 observations. The model with the lowest deviance under that design uses only area.

## Data and credit

The [spatstat.data documentation](https://rdrr.io/cran/spatstat.data/man/bei.html) describes *Beilschmiedia pendula* positions and elevation and gradient surfaces from the Barro Colorado Island forest dynamics plot in Panama. It lists 3,605 trees. In the [pinned revision](https://github.com/cran/spatstat.data/tree/8f362e9b017b27fe708c70cedf5732a06a3dc0e6) the stored count, both coordinate arrays and the number of unique positions all give **3,604**. The analysis uses those coordinates without adding a record.

Credit goes to the plot investigators including Hubbell, Foster and Condit, and to Rasmus Waagepetersen for supplying the files. The [source notes and original references](https://github.com/cran/spatstat.data/blob/8f362e9b017b27fe708c70cedf5732a06a3dc0e6/man/bei.Rd) acknowledge the U.S. National Science Foundation, John D. and Catherine T. MacArthur Foundation and Smithsonian Tropical Research Institute. The example downloads the source separately. Review the provider's conditions for further use.

## Reproduce the calculation

Run from the repository root with CMake, C++20, curl and Python. Tested with NumPy 2.1.3, SciPy 1.15.3 and rdata 1.1.0.

```sh
cmake -S domains/ecology -B build/forest -DCMAKE_BUILD_TYPE=Release
cmake --build build/forest --target check_ecology_distributions check_ecology_distribution_spatial example_ecology_forest_points
ctest --test-dir build/forest -R '^check_ecology_distribution' --output-on-failure
OPENBLAS_NUM_THREADS=1 python domains/ecology/distributions/examples/forest.py \
    build/forest/example_ecology_forest_points build/forest/bei.rda --fetch
```

Omit `--fetch` for a local copy. The [Python adapter](examples/forest.py) checks the SHA-256, coordinates and terrain grid. It passes terrain, positions and one synthetic sampling indicator to the [C++ analysis](examples/forest.cpp). A separate SciPy calculation solves Poisson score equations with a free intercept, even for conditional comparisons. It inverts the full information, aggregates residual scores by block, enumerates neighbors with a k-d tree and checks 965 returned values across seven full fits, 60 held-out fits and 20 radius summaries. Absolute and relative tolerances are $3\times 10^{-9}$ and $3\times 10^{-8}$.

## Design and results

A 1,000 m by 500 m window gives 20,000 cells of 25 m². Average the four surrounding grid values per cell and count points in half-open cells. Model counts with an area offset of 0.0025 ha. Fit an intercept, then add scaled elevation $h=(z-140)/10$ and gradient magnitude $g=20(s-0.05)$, then $h^2,hg,g^2$, then Gaussian basis functions with scale 120 m centered at $(125+250i,125+250j)$ for $i=0,\ldots,3$ and $j=0,1$. Only the eight basis coefficients have a ridge penalty, with precision three fixed before fitting. These are [point-process models on a fixed grid](README.md). The scale and grid are analysis choices.

Each five-fold design holds out every cell once. The first assigns column $i$ and row $j$ to $(2i+j)\bmod 5$. The second holds out entire 200 m strips across the shorter dimension. The third also drops training centers within 50 m of the withheld strip. All models are refitted for every fold. Entries are sums of held-out Poisson deviances (smaller is better) and allocation log gains against constant density (larger is better). Gains condition on each fold's observed total.

| Predictors | Interleaved deviance / gain | Strips deviance / gain | Buffered strips deviance / gain | Buffered predicted stems |
|---|---:|---:|---:|---:|
| Area only | 16,026 / 0 | 16,205 / 0 | 16,212 / 0 | 3,680 |
| Linear terrain | 15,556 / 235 | 16,785 / 97 | 17,496 / 13 | 4,616 |
| Quadratic terrain | 14,822 / 602 | 16,512 / 90 | 17,942 / −317 | 4,654 |
| Quadratic and spatial bases | 13,612 / 1,207 | 15,062 / 485 | 20,080 / −69 | 7,235 |

Strips change both the environment and proximity of training cells. Buffering also reduces the training sample. These results compare three tasks on one plot. For a planned deployment, match the separation and covariate overlap, reserve external sites, and choose any tuning parameters on inner folds only.

### Dependence after fitting

In the full linear terrain fit the elevation log ratio per 10 m is 0.214. Its curvature standard error is 0.023. A sandwich calculation on 200 squares of side 50 m gives 0.080. Nearby squares may still be dependent. Neither estimate accounts for selecting a model.

At 20 m, translation-corrected $L(r)-r$ is 14.93 m under constant intensity, 16.16 m under linear terrain and 8.81 m with the spatial bases. Each calculation uses the original point coordinates, the cell model converted to stems per m² and a fixed-total correction. Clustering remains visible under all three fits. Its interpretation depends on the estimated intensity and could reflect omitted habitat, observation or dispersal processes.

### A known reporting bias

For a separate experiment, retain each stem independently with probability $0.7\exp[-0.35(z-120)/10]$ using its cell elevation and NumPy's default generator with seed 20261219. The synthetic sample retains 1,075 stems. Condition on the total and refit linear terrain effects. The full elevation coefficient is 0.214. The thinned coefficient is −0.046 with equal effort and 0.304 using known relative effort.

The change of exactly 0.35 between the two thinned fits follows algebraically from moving a linear term in log effort between predictor and offset. Fitted sighting probabilities and conditional likelihood agree under both descriptions. Only independent effort information distinguishes the ecological slopes. Sampling variability and spatial dependence remain even with the correct offset.
