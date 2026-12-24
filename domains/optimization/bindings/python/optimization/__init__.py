"""Optimization problem domain (Noetarium): core multi-objective formulations and subdomains.

Hierarchy:
- ``optimization.problem``: objective specs, Pareto dominance, utopia-knee frontier analysis.
- ``optimization.event_scheduling``: domain-agnostic discrete-event scheduling subdomain.
- ``optimization.event_scheduling.travel_route``: spatial-temporal multi-modal travel route sub-subdomain.
"""

from .problem import (
    MultiObjectiveProblem,
    ObjectiveRegistry,
    ObjectiveSense,
    ObjectiveSpec,
    OptimizationSolution,
    ParetoFront,
    filter_pareto,
    is_pareto_antichain,
    non_dominated_indices,
    pareto_dominates,
    select_extreme_indices,
    select_knee_index,
    utopia_distances,
    weakly_dominates,
)

__all__ = [
    "MultiObjectiveProblem",
    "ObjectiveRegistry",
    "ObjectiveSense",
    "ObjectiveSpec",
    "OptimizationSolution",
    "ParetoFront",
    "filter_pareto",
    "is_pareto_antichain",
    "non_dominated_indices",
    "pareto_dominates",
    "select_extreme_indices",
    "select_knee_index",
    "utopia_distances",
    "weakly_dominates",
]
