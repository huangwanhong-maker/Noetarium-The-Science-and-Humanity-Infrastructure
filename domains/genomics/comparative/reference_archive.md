# Public reference layouts

Use the registry from the repository root.

```sh
python data/acquisition/fetch.py ucsc-reference-sizes
cmake -S domains/genomics -B build/genome-layout
cmake --build build/genome-layout --target check_genomics_comparative_reference_archive
ctest --test-dir build/genome-layout -R reference_archive -V
```

The [manifest](../../../data/registry/ucsc-reference-sizes.json) lists UCSC chromosome-size tables for human hg19, hg38 and hs1, mouse mm39, fruit fly dm6 and yeast sacCer3. It records upstream locations, byte sizes and SHA-256 checksums. The files stay in `data/cache/ucsc-reference-sizes/`. These tables describe coordinate lengths only. The [assembly catalog](https://genome.ucsc.edu/FAQ/FAQreleases.html) provides build names and sources. The [UCSC format example](https://www.genome.ucsc.edu/goldenPath/help/bigChain.html) identifies the build-specific sizes file. Fix the exact build and checksum when reporting a result. A changed hash requires a new comparison before updating a snapshot.

```cpp
#include <genomics/comparative/reference_archive.hpp>
#include <fstream>
using genomics::comparative::ReferenceLayout;
std::ifstream input("data/cache/ucsc-reference-sizes/hg38.chrom.sizes");
auto ref = ReferenceLayout::read("hg38", input);
auto n50 = ref.continuity().value();
auto n90 = ref.continuity(90);
auto subset = ref.select({"chr1", "chr2"});
auto ng50 = subset.continuity(50, ref.span()); // missing, threshold unreachable
```

For decreasing lengths ℓᵢ, Lx is the first index at which cumulative length reaches x percent of total span. Nx is the length at that index. NGx uses a supplied reference size instead. Thresholds round up in integer arithmetic. auN is Σℓᵢ² / Σℓᵢ, the expected length containing a uniformly chosen position. Total span divided by auN gives the inverse concentration, an effective number of equal lengths. A missing threshold has no numerical value. An invalid denominator, duplicate name, missing selection, malformed length or overflow fails explicitly.

These are **coordinate** statistics. Alternate, unplaced and mitochondrial entries can contribute. A span is neither a count of unique bases nor a measure of correctness. Across the pinned hg38 and hs1 tables, hg38 has the larger sum using every row. Restrict both tables to shared coordinate names and hs1 has the larger sum. The cache check reproduces both directions. `compare` reports identifiers added, removed, resized and unchanged in length. Equal names and lengths do not imply identical bases or a coordinate mapping. For reference-independent representations see the [Human Pangenome Reference Consortium releases](https://humanpangenome.org/data/). The archive stores no participant records.
