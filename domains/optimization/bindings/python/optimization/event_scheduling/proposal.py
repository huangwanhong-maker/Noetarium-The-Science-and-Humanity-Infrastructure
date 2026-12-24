"""Dual Centering + Event-Distributed Proposal Control for discrete-event scheduling."""

from __future__ import annotations

import abc
from typing import TYPE_CHECKING, Callable, Literal, Sequence, Union

if TYPE_CHECKING:
    from .context import ExecutionContext
    from .event import Event, TransitionBundle

ProposalMergeMode = Literal["replace", "augment"]
ProposalCallable = Callable[["Event", "ExecutionContext"], Sequence["TransitionBundle"]]
OpenProposalInjector = Callable[["ExecutionContext"], Sequence["TransitionBundle"]]


class ProposalStrategy(abc.ABC):
    def __init__(self, description: str = "", mode: ProposalMergeMode = "augment") -> None:
        self.description = description
        self.mode: ProposalMergeMode = mode

    @abc.abstractmethod
    def __call__(self, anchor_event: "Event", ctx: "ExecutionContext") -> Sequence["TransitionBundle"]:
        raise NotImplementedError


class FunctionalProposalStrategy(ProposalStrategy):
    def __init__(
        self,
        fn: ProposalCallable,
        description: str = "custom_proposal",
        mode: ProposalMergeMode = "augment",
    ) -> None:
        super().__init__(description=description, mode=mode)
        self._fn = fn

    def __call__(self, anchor_event: "Event", ctx: "ExecutionContext") -> Sequence["TransitionBundle"]:
        return list(self._fn(anchor_event, ctx))


def ensure_proposal_strategy(
    strategy: Union[ProposalStrategy, ProposalCallable],
    description: str = "event_proposal_override",
    mode: ProposalMergeMode = "augment",
) -> ProposalStrategy:
    if isinstance(strategy, ProposalStrategy):
        return strategy
    return FunctionalProposalStrategy(strategy, description=description, mode=mode)
