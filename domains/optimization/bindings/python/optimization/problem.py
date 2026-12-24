"""Core multi-objective optimization abstractions: objectives, Pareto order, and utopia-knee analysis."""

from __future__ import annotations

import math
from dataclasses import dataclass, field
from typing import Callable, Dict, Generic, List, Literal, Sequence, Tuple, TypeVar

ObjectiveSense = Literal["min", "max"]
CostVector = Tuple[float, ...]
T = TypeVar("T")


@dataclass(frozen=True)
class ObjectiveSpec:
    key: str
    name: str
    unit: str = ""
    sense: ObjectiveSense = "min"

    def to_internal(self, public_value: float) -> float:
        return float(public_value) if self.sense == "min" else -float(public_value)

    def to_public(self, internal_value: float) -> float:
        return float(internal_value) if self.sense == "min" else -float(internal_value)

    @property
    def label(self) -> str:
        base = self.name or self.key
        return f"{base} ({self.unit})" if self.unit else base


class ObjectiveRegistry:
    def __init__(self) -> None:
        self._specs: List[ObjectiveSpec] = []
        self._index_by_key: Dict[str, int] = {}

    def add(self, spec: ObjectiveSpec) -> "ObjectiveRegistry":
        if not spec.key:
            raise ValueError("ObjectiveSpec key must not be empty")
        if spec.key in self._index_by_key:
            raise ValueError(f"Duplicate objective key '{spec.key}'")
        self._index_by_key[spec.key] = len(self._specs)
        self._specs.append(spec)
        return self

    def __len__(self) -> int:
        return len(self._specs)

    def __getitem__(self, idx: int) -> ObjectiveSpec:
        return self._specs[idx]

    @property
    def specs(self) -> Tuple[ObjectiveSpec, ...]:
        return tuple(self._specs)

    def contains(self, key: str) -> bool:
        return key in self._index_by_key

    def index_of(self, key: str) -> int:
        return self._index_by_key[key]

    def to_internal(self, public_values: Sequence[float]) -> CostVector:
        if len(public_values) != len(self._specs):
            raise ValueError("Objective vector size mismatch")
        return tuple(s.to_internal(v) for s, v in zip(self._specs, public_values))

    def to_public(self, internal_values: Sequence[float]) -> CostVector:
        if len(internal_values) != len(self._specs):
            raise ValueError("Objective vector size mismatch")
        return tuple(s.to_public(v) for s, v in zip(self._specs, internal_values))


def weakly_dominates(vec_a: Sequence[float], vec_b: Sequence[float], eps: float = 1e-9) -> bool:
    if len(vec_a) != len(vec_b):
        raise ValueError("Objective dimension mismatch")
    return all(a <= b + eps for a, b in zip(vec_a, vec_b))


def pareto_dominates(vec_a: Sequence[float], vec_b: Sequence[float], eps: float = 1e-9) -> bool:
    if len(vec_a) != len(vec_b):
        raise ValueError("Objective dimension mismatch")
    strict = False
    for a, b in zip(vec_a, vec_b):
        if a > b + eps:
            return False
        if a < b - eps:
            strict = True
    return strict


def non_dominated_indices(points: Sequence[Sequence[float]], eps: float = 1e-9) -> List[int]:
    kept: List[int] = []
    for i, p_i in enumerate(points):
        if any(pareto_dominates(points[j], p_i, eps=eps) for j in range(len(points)) if j != i):
            continue
        kept.append(i)
    return kept


def filter_pareto(items: Sequence[T], cost_fn: Callable[[T], Sequence[float]], eps: float = 1e-9) -> List[T]:
    vecs = [tuple(cost_fn(item)) for item in items]
    return [items[i] for i in non_dominated_indices(vecs, eps=eps)]


def is_pareto_antichain(points: Sequence[Sequence[float]], eps: float = 1e-9) -> bool:
    for i, p_i in enumerate(points):
        for j, p_j in enumerate(points):
            if i != j and pareto_dominates(p_i, p_j, eps=eps):
                return False
    return True


def utopia_distances(points: Sequence[Sequence[float]]) -> List[float]:
    if not points:
        return []
    m = len(points[0])
    mins = [min(p[d] for p in points) for d in range(m)]
    maxs = [max(p[d] for p in points) for d in range(m)]
    spans = [(mx - mn) if (mx - mn) > 1e-9 else 1.0 for mn, mx in zip(mins, maxs)]
    return [
        math.sqrt(sum(((p[d] - mins[d]) / spans[d]) ** 2 for d in range(m)))
        for p in points
    ]


def select_knee_index(points: Sequence[Sequence[float]]) -> int:
    if not points:
        raise ValueError("Empty Pareto front")
    dists = utopia_distances(points)
    return min(range(len(dists)), key=lambda i: dists[i])


def select_extreme_indices(points: Sequence[Sequence[float]]) -> List[int]:
    if not points:
        raise ValueError("Empty Pareto front")
    m = len(points[0])
    return [min(range(len(points)), key=lambda i: points[i][d]) for d in range(m)]


@dataclass(frozen=True)
class OptimizationSolution(Generic[T]):
    decision: T
    internal_costs: CostVector
    public_costs: CostVector


@dataclass
class ParetoFront(Generic[T]):
    objectives: Tuple[ObjectiveSpec, ...] = ()
    solutions: List[OptimizationSolution[T]] = field(default_factory=list)

    def __len__(self) -> int:
        return len(self.solutions)

    def internal_matrix(self) -> List[CostVector]:
        return [s.internal_costs for s in self.solutions]

    def utopia_distances(self) -> List[float]:
        return utopia_distances(self.internal_matrix())

    def knee_index(self) -> int:
        return select_knee_index(self.internal_matrix())

    def extreme_indices(self) -> List[int]:
        return select_extreme_indices(self.internal_matrix())

    def is_valid_antichain(self, eps: float = 1e-9) -> bool:
        return is_pareto_antichain(self.internal_matrix(), eps=eps)


class MultiObjectiveProblem:
    def __init__(self, name: str) -> None:
        self.name = name
        self.objectives = ObjectiveRegistry()

    def format_public_costs(self, internal_costs: Sequence[float]) -> Dict[str, float]:
        pub = self.objectives.to_public(internal_costs)
        return {spec.label: round(val, 3) for spec, val in zip(self.objectives.specs, pub)}
