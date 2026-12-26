"""Local HTTP server for the Noetarium Meta-Foundations Workbench (port 9310).

Serves the zero-CDN scholarly instrument UI and exposes JSON POST endpoints backed
directly by the compiled native C++20 engine (`build/meta-foundations-lab/meta_engine`).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

APP_DIR = Path(__file__).resolve().parent
REPO_ROOT = APP_DIR.parents[1]
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science import foundational_econ_urban as feu  # noqa: E402

STATIC_FILES = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/index.html": ("index.html", "text/html; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/app.js": ("app.js", "application/javascript; charset=utf-8"),
}

API_OPS = {
    "/api/rosetta-generativity": "rosetta-generativity",
    "/api/nonabelian-econ": "nonabelian-econ",
    "/api/market-sheaf": "market-sheaf",
    "/api/street-spinfoam": "street-spinfoam",
    "/api/urban-rg-fluid": "urban-rg-fluid",
    "/api/quantum-city": "quantum-city",
    "/api/dowker-multiplex": "dowker-multiplex",
    "/api/power-metabolism": "power-metabolism",
    "/api/ricci-curvature-defects": "ricci-curvature-defects",
    "/api/optimal-transport-games": "optimal-transport-games",
    "/api/urban-spatial-mfg": "urban-spatial-mfg",
    "/api/keldysh-bitemporal-civic": "keldysh-bitemporal-civic",
    "/api/tropical-auctions-ewl": "tropical-auctions-ewl",
    "/api/metriplectic-macro-phs": "metriplectic-macro-phs",
    "/api/tropical-metro-energy": "tropical-metro-energy",
    "/api/persistent-urban-causal": "persistent-urban-causal",
    "/api/active-inference-markets": "active-inference-markets",
    "/api/tensor-contagion-lqr": "tensor-contagion-lqr",
    "/api/operadic-urban-governance": "operadic-urban-governance",
    "/api/active-inference-city": "active-inference-city",
    "/api/symplectic-goodwin-rg": "symplectic-goodwin-rg",
    "/api/topos-institutions": "topos-institutions",
    "/api/urban-scaling-catastrophe": "urban-scaling-catastrophe",
    "/api/urban-topos-coalgebra": "urban-topos-coalgebra",
    "/api/cybernetic-pricing-fitness": "cybernetic-pricing-fitness",
    "/api/housekeeping-markets": "housekeeping-markets",
    "/api/dirac-urban-sync": "dirac-urban-sync",
    "/api/urban-fitness-optics": "urban-fitness-optics",
    "/api/aumann-sheaf-markets": "aumann-sheaf-markets",
    "/api/ramanujan-expanders-mdl": "ramanujan-expanders-mdl",
    "/api/urban-koopman-quantum": "urban-koopman-quantum",
    "/api/epistemic-civic-mdl": "epistemic-civic-mdl",
    "/api/signature-rmt-markets": "signature-rmt-markets",
    "/api/lorentzian-auctions": "lorentzian-auctions",
    "/api/kpz-urban-fronts": "kpz-urban-fronts",
    "/api/signature-mobility-matroids": "signature-mobility-matroids",
    "/api/non-hermitian-supply-chains": "non-hermitian-supply-chains",
    "/api/simplicial-systemic-contagion": "simplicial-systemic-contagion",
    "/api/schrodinger-urban-flows": "schrodinger-urban-flows",
    "/api/gromov-transit-geometry": "gromov-transit-geometry",
    "/api/gift-generative-diplomacy": "gift-generative-diplomacy",
    "/api/generative-wealth-design": "generative-wealth-design",
    "/api/four-formalism-market-tomography": "four-formalism-market-tomography",
    "/api/epistemic-standing-commons": "epistemic-standing-commons",
    "/api/crn-production-cycles": "crn-production-cycles",
    "/api/hodge-optimistic-markets": "hodge-optimistic-markets",
    "/api/metabolic-crn-catalysis": "metabolic-crn-catalysis",
    "/api/yamabe-accessibility-routing": "yamabe-accessibility-routing",
    "/api/neutrality-clearing-deterrence": "neutrality-clearing-deterrence",
    "/api/behavioral-credit-injustice": "behavioral-credit-injustice",
    "/api/manifesture-norm-commons": "manifesture-norm-commons",
    "/api/neutral-civic-corridors": "neutral-civic-corridors",
    "/api/hjbi-ambiguity-stabilization": "hjbi-ambiguity-stabilization",
    "/api/sheaf-multicultural-commons": "sheaf-multicultural-commons",
    "/api/submodular-facility-siting": "submodular-facility-siting",
    "/api/bethe-trade-blocs": "bethe-trade-blocs",
    "/api/kikuchi-credit-loops": "kikuchi-credit-loops",
    "/api/active-crowd-fluctuation": "active-crowd-fluctuation",
    "/api/hodge-traffic-scattering": "hodge-traffic-scattering",
    "/api/myerson-land-auctions": "myerson-land-auctions",
    "/api/redevelopment-real-options": "redevelopment-real-options",
    "/api/braess-resistance-tolling": "braess-resistance-tolling",
    "/api/cvar-tail-coherence": "cvar-tail-coherence",
    "/api/matching-lattice-markets": "matching-lattice-markets",
    "/api/financial-second-law-impact": "financial-second-law-impact",
    "/api/hyperbolic-intercity-hierarchy": "hyperbolic-intercity-hierarchy",
    "/api/bop-hypergraph-systemic-risk": "bop-hypergraph-systemic-risk",
    "/api/multidimensional-zoning-mechanisms": "multidimensional-zoning-mechanisms",
    "/api/tokyo-hodge-mobility-landscapes": "tokyo-hodge-mobility-landscapes",
    "/api/onsager-macro-reciprocity": "onsager-macro-reciprocity",
    "/api/martingale-pricing-ftap": "martingale-pricing-ftap",
    "/api/cooperative-infrastructure-cost-sharing": "cooperative-infrastructure-cost-sharing",
    "/api/pulsed-adaptive-infrastructure": "pulsed-adaptive-infrastructure",
    "/api/embodied-market-participation": "embodied-market-participation",
    "/api/cotranscriptional-code-zoning": "cotranscriptional-code-zoning",
    "/api/metapopulation-innovation-arenas": "metapopulation-innovation-arenas",
    "/api/ai-alignment-incentive-markets": "ai-alignment-incentive-markets",
    "/api/information-leakage-auctions": "information-leakage-auctions",
    "/api/yard-sale-wealth-condensation": "yard-sale-wealth-condensation",
    "/api/lagrangian-population-redistribution": "lagrangian-population-redistribution",
    "/api/unbalanced-migration-transport": "unbalanced-migration-transport",
    "/api/temporal-vs-cross-sectional-scaling": "temporal-vs-cross-sectional-scaling",
    "/api/fenchel-rockafellar-market-clearing": "fenchel-rockafellar-market-clearing",
    "/api/proximal-distal-segregation-tours": "proximal-distal-segregation-tours",
    "/api/directed-traffic-sheaf-forecast": "directed-traffic-sheaf-forecast",
    "/api/jump-process-crowd-evacuation": "jump-process-crowd-evacuation",
    "/api/robust-option-mot-bounds": "robust-option-mot-bounds",
    "/api/information-design-stress-tests": "information-design-stress-tests",
    "/api/tropical-bimatrix-nash-equilibria": "tropical-bimatrix-nash-equilibria",
    "/api/hamiltonian-ramsey-turnpike": "hamiltonian-ramsey-turnpike",
    "/api/persistent-network-resilience-bounds": "persistent-network-resilience-bounds",
    "/api/spectrum-land-core-auctions": "spectrum-land-core-auctions",
    "/api/rare-crisis-escape-rates": "rare-crisis-escape-rates",
    "/api/heterogeneous-graphon-commuting": "heterogeneous-graphon-commuting",
    "/api/cramer-sanov-tail-risk": "cramer-sanov-tail-risk",
    "/api/participatory-budgeting-impossibility": "participatory-budgeting-impossibility",
    "/api/dec-urban-heat-island-flux": "dec-urban-heat-island-flux",
    "/api/fokker-planck-heterogeneous-agents": "fokker-planck-heterogeneous-agents",
    "/api/cascading-grid-percolation": "cascading-grid-percolation",
    "/api/weighted-voting-governance-power": "weighted-voting-governance-power",
    "/api/ergodicity-kelly-growth": "ergodicity-kelly-growth",
    "/api/linear-vs-optimal-contracts": "linear-vs-optimal-contracts",
    "/api/interbank-clearing-lattice": "interbank-clearing-lattice",
    "/api/malaney-weinstein-price-gauge": "malaney-weinstein-price-gauge",
    "/api/tasep-corridor-phase-diagram": "tasep-corridor-phase-diagram",
    "/api/hawkes-orderbook-branching": "hawkes-orderbook-branching",
    "/api/contact-legendrian-metabolism": "contact-legendrian-metabolism",
    "/api/strategyproof-two-facility-siting": "strategyproof-two-facility-siting",
    "/api/total-positivity-supply-flows": "total-positivity-supply-flows",
    "/api/spectral-transit-sparsification": "spectral-transit-sparsification",
    "/api/dynamic-zigzag-corridor-topology": "dynamic-zigzag-corridor-topology",
    "/api/algebraic-walrasian-multiplicity": "algebraic-walrasian-multiplicity",
    "/api/topological-edge-transit-modes": "topological-edge-transit-modes",
    "/api/rough-heston-microstructure": "rough-heston-microstructure",
    "/api/cover-universal-rebalancing": "cover-universal-rebalancing",
    "/api/barter-housing-top-trading-cycles": "barter-housing-top-trading-cycles",
    "/api/urban-sprawl-kpp-front": "urban-sprawl-kpp-front",
    "/api/noncommutative-quantum-risk-ot": "noncommutative-quantum-risk-ot",
    "/api/ausubel-clinching-budget-auctions": "ausubel-clinching-budget-auctions",
    "/api/urban-wind-corridor-helmholtz": "urban-wind-corridor-helmholtz",
    "/api/rational-inattention-capacity": "rational-inattention-capacity",
    "/api/herding-curie-weiss-magnetization": "herding-curie-weiss-magnetization",
    "/api/differentiated-oligopoly-duality": "differentiated-oligopoly-duality",
    "/api/urban-transit-sis-threshold": "urban-transit-sis-threshold",
    "/api/minplus-transit-network-calculus": "minplus-transit-network-calculus",
    "/api/sato-noether-growth-invariants": "sato-noether-growth-invariants",
    "/api/spectral-district-partitioning": "spectral-district-partitioning",
    "/api/bilateral-trade-impossibility": "bilateral-trade-impossibility",
    "/api/first-passage-default-barrier": "first-passage-default-barrier",
    "/api/morse-terrain-watershed-flow": "morse-terrain-watershed-flow",
    "/api/renyi-tail-risk-aggregation": "renyi-tail-risk-aggregation",
    "/api/school-choice-boston-vs-da": "school-choice-boston-vs-da",
    "/api/maxplus-rail-buffer-propagation": "maxplus-rail-buffer-propagation",
    "/api/kinetic-wealth-boltzmann-h": "kinetic-wealth-boltzmann-h",
    "/api/wasserstein-multimodal-barycenter": "wasserstein-multimodal-barycenter",
    "/api/rubinstein-subgame-bargaining": "rubinstein-subgame-bargaining",
    "/api/urban-evacuation-maxflow-mincut": "urban-evacuation-maxflow-mincut",
    "/api/stochastic-resonance-policy-signal": "stochastic-resonance-policy-signal",
    "/api/hedge-regret-zero-sum-nash": "hedge-regret-zero-sum-nash",
    "/api/spence-labor-credential-signaling": "spence-labor-credential-signaling",
    "/api/nagel-schreckenberg-fundamental-diagram": "nagel-schreckenberg-fundamental-diagram",
    "/api/irreversible-transition-cost-bounds": "irreversible-transition-cost-bounds",
    "/api/sparse-urban-sensor-l1-recovery": "sparse-urban-sensor-l1-recovery",
    "/api/hotelling-linear-city-pricing": "hotelling-linear-city-pricing",
    "/api/vasicek-yield-curve-spectral": "vasicek-yield-curve-spectral",
    "/api/spanning-tree-grid-redundancy": "spanning-tree-grid-redundancy",
    "/api/kalman-macro-nowcasting-riccati": "kalman-macro-nowcasting-riccati",
    "/api/adverse-selection-lemons-collapse": "adverse-selection-lemons-collapse",
    "/api/pagerank-transit-hub-centrality": "pagerank-transit-hub-centrality",
    "/api/goodwin-growth-cycle-invariant": "goodwin-growth-cycle-invariant",
    "/api/blackwell-information-dominance": "blackwell-information-dominance",
    "/api/tiebout-jurisdiction-sorting": "tiebout-jurisdiction-sorting",
    "/api/laguerre-service-catchment": "laguerre-service-catchment",
    "/api/kaldor-hopf-business-cycle": "kaldor-hopf-business-cycle",
    "/api/value-of-side-information-kelly": "value-of-side-information-kelly",
    "/api/airport-runway-cost-sharing": "airport-runway-cost-sharing",
    "/api/k-disjoint-corridor-redundancy": "k-disjoint-corridor-redundancy",
    "/api/urban-polycentric-pattern-scale": "urban-polycentric-pattern-scale",
    "/api/markowitz-two-fund-separation": "markowitz-two-fund-separation",
    "/api/coase-externality-property-rights": "coase-externality-property-rights",
    "/api/black-scholes-greeks-pde": "black-scholes-greeks-pde",
    "/api/smart-grid-kuramoto-sync": "smart-grid-kuramoto-sync",
    "/api/distributional-js-regime-distance": "distributional-js-regime-distance",
    "/api/pivotal-public-park-mechanism": "pivotal-public-park-mechanism",
    "/api/alluvial-morphodynamic-reentry": "alluvial-morphodynamic-reentry",
    "/api/cyclic-landscape-holonomy": "cyclic-landscape-holonomy",
    "/api/landscape-pareto-frontier": "landscape-pareto-frontier",
    "/api/abiotic-escape-counterflow": "abiotic-escape-counterflow",
    "/api/sheaf-nash-obstruction": "sheaf-nash-obstruction",
    "/api/hedonic-labor-housing-ot": "hedonic-labor-housing-ot",
    "/api/finite-time-policy-jump-ot": "finite-time-policy-jump-ot",
    "/api/street-branching-fusion-opt": "street-branching-fusion-opt",
    "/api/turing-urban-zoning-spots": "turing-urban-zoning-spots",
    "/api/evolutionary-ess-market-shares": "evolutionary-ess-market-shares",
    "/api/f-divergence-ambiguity-pricing": "f-divergence-ambiguity-pricing",
    "/api/krugman-new-econ-geography": "krugman-new-econ-geography",
    "/api/heat-kernel-district-signature": "heat-kernel-district-signature",
    "/api/tullock-rent-seeking-dissipation": "tullock-rent-seeking-dissipation",
    "/api/james-stein-portfolio-shrinkage": "james-stein-portfolio-shrinkage",
    "/api/civic-jury-aggregation-bounds": "civic-jury-aggregation-bounds",
    "/api/landscape-similitude-wall": "landscape-similitude-wall",
    "/api/expander-transit-mixing": "expander-transit-mixing",
    "/api/auction-revenue-equivalence": "auction-revenue-equivalence",
    "/api/ramsey-saddle-path-capital": "ramsey-saddle-path-capital",
    "/api/fisher-efficiency-macro-est": "fisher-efficiency-macro-est",
    "/api/metropolitan-council-power": "metropolitan-council-power",
    "/api/landau-urban-segregation-phase": "landau-urban-segregation-phase",
    "/api/gaussian-rate-distortion-pricing": "gaussian-rate-distortion-pricing",
    "/api/merton-consumption-portfolio": "merton-consumption-portfolio",
    "/api/causal-macro-impulse-response": "causal-macro-impulse-response",
    "/api/nonconvex-market-convexification": "nonconvex-market-convexification",
    "/api/urban-heat-green-diffusion": "urban-heat-green-diffusion",
    "/api/certainty-equivalent-crra": "certainty-equivalent-crra",
    "/api/city-size-zipf-law": "city-size-zipf-law",
    "/api/civic-telemetry-kraft-coding": "civic-telemetry-kraft-coding",
    "/api/ranked-choice-transit-vote": "ranked-choice-transit-vote",
    "/api/logit-gibbs-discrete-choice": "logit-gibbs-discrete-choice",
    "/api/leontief-input-output-multiplier": "leontief-input-output-multiplier",
    "/api/infrastructure-bellman-renewal": "infrastructure-bellman-renewal",
    "/api/noether-corridor-conservation": "noether-corridor-conservation",
}


class MetaWorkbenchHandler(BaseHTTPRequestHandler):
    def log_message(self, fmt: str, *args: object) -> None:
        return

    def _send_json(self, payload: dict, status: int = HTTPStatus.OK) -> None:
        body = json.dumps(payload, separators=(",", ":")).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self) -> None:
        path = self.path.split("?", 1)[0]
        if path == "/api/health":
            self._send_json({"ok": True, "service": "meta-foundations-lab", "engine": str(feu.ENGINE_BIN)})
            return
        if path in STATIC_FILES:
            fname, ctype = STATIC_FILES[path]
            fpath = APP_DIR / fname
            if not fpath.exists():
                self.send_error(HTTPStatus.NOT_FOUND, "File not found")
                return
            data = fpath.read_bytes()
            self.send_response(HTTPStatus.OK)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(data)
            return
        self.send_error(HTTPStatus.NOT_FOUND, "Not found")

    def do_POST(self) -> None:
        path = self.path.split("?", 1)[0]
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length) if length > 0 else b"{}"
        try:
            req = json.loads(raw.decode("utf-8") or "{}")
            if path == "/api/seal":
                canon = json.dumps(req, sort_keys=True, separators=(",", ":")).encode("utf-8")
                digest = hashlib.sha256(canon).hexdigest()
                self._send_json({"ok": True, "sha256": digest, "bytes": len(canon)})
                return
            if path in API_OPS:
                payload = {"op": API_OPS[path], **(req if isinstance(req, dict) else {})}
                res = feu.invoke(payload)
                self._send_json({"ok": True, "result": res})
                return
            self._send_json({"ok": False, "error": f"Unknown endpoint: {path}"}, HTTPStatus.NOT_FOUND)
        except Exception as exc:  # noqa: BLE001
            self._send_json({"ok": False, "error": str(exc)}, HTTPStatus.BAD_REQUEST)


def main() -> int:
    parser = argparse.ArgumentParser(description="Noetarium Meta-Foundations Workbench server")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=9310)
    args = parser.parse_args()
    srv = ThreadingHTTPServer((args.host, args.port), MetaWorkbenchHandler)
    print(f"Noetarium Meta-Foundations Workbench listening on http://{args.host}:{args.port}", flush=True)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        srv.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
