---
title: "Towards a Non-Equilibrium Evolutionary Agent Ecology for Science Infrastructure under Evidentially and Humanistically Reconstructed World Dynamics"
author: "Wanhong HUANG"
email: "huangwanhong@serendip.ngo"
date: ""
subject: "Proposal paper"
keywords:
  - recursive self-improvement
  - evolutionary computation
  - language-model agents
  - open-ended evolution
  - non-equilibrium dynamics
  - evidence and its interpretation
  - human participation
  - scientific infrastructure
lang: en-GB
documentclass: article
fontsize: 11pt
papersize: a4
geometry:
  - margin=24mm
mainfont: TeX Gyre Pagella
sansfont: TeX Gyre Heros
monofont: Latin Modern Mono
colorlinks: true
linkcolor: black
urlcolor: blue
bibliography: refs/references.bib
link-citations: true
header-includes:
  - |
    \usepackage{microtype}
    \usepackage{float}
    \usepackage{flafter}
    \usepackage{placeins}
    \usepackage{caption}
    \usepackage{tabularx}
    \usepackage{booktabs}
    \usepackage{longtable}
    \setlength{\LTcapwidth}{\linewidth}
    \setlength{\LTpre}{8pt}
    \setlength{\LTpost}{8pt}
    \captionsetup{font=small,labelfont=bf}
    \captionsetup[longtable]{width=\linewidth,margin=0pt}
    \floatplacement{figure}{!t}
    \pagestyle{plain}
    \raggedbottom
    \renewcommand{\topfraction}{0.9}
    \renewcommand{\bottomfraction}{0.6}
    \renewcommand{\textfraction}{0.07}
    \renewcommand{\floatpagefraction}{0.75}
    \setcounter{topnumber}{3}
    \setcounter{totalnumber}{4}
    \setlength{\emergencystretch}{3em}
abstract: |
  Recursive self-improvement with language-model agents has been studied almost exclusively as a closed loop, in which an agent modifies itself or its products and an evaluator fixed in advance returns a score. This proposal paper addresses the continuing improvement of an integrated science infrastructure whose worth is determined by an external world comprising global problems, social and economic conditions, policy and the state of knowledge. That world is large, changing and altered by what the infrastructure produces, and its dynamics are given to no participant: they are reconstructed from evidence that passes through a chain of collection, estimation, representation, interpretation and presentation, each stage the work of situated parties. We call the resulting loop *recursion through an environment*. In this setting objectives are plural and shift with the environment, an appointed evaluator is exposed to capture and obsolescence, and convergence to a permanent equilibrium signifies a loss of contact with the environment. We propose an ecology in which every evolutionary operation resides in the agents. A minimal *ground* conserves a resource, records reproducible facts, enforces promises held in escrow and confines every act, while the machinery of reproduction and variation is an inherited organ of the agents themselves. Evaluation takes the form of interaction: agents choose what to carry, stake resources on claims about their own work and about the world, and collect the stakes of claims they refute. The environment enters as demand and as records that carry the chain of their witnesses; people take part in every stage of that chain, and the evaluation of agents remains among the agents. We prove that a fitness function exists if and only if pairwise advantages form an exact flow, the condition of detailed balance under which the dynamics carries no currents; that selection attains the growth of the best type in hindsight without knowledge of the environment; that tracking a changing environment requires variation at a rate set by the environment's own rate of change, a rate that selection among varying lineages can find; that a signal is worth at most the information it carries, an amount bounded by what collection captured and equal to zero for records derived from the system's own products, so that an open recursion is paced by what the world discloses; and that witnesses of different positions identify together what a single representation merges. We identify the sources of disturbance that sustain a non-equilibrium steady state, delimit the analogy with turbulence, report two minimal numerical illustrations, compare the framework with thirty-six existing systems, and set out a staged programme of evaluation, provisions for oversight and the questions that remain open. The framework is at the design stage, and the paper is circulated for discussion.
---

**Keywords:** recursive self-improvement; evolutionary computation; language-model agents; open-ended evolution; non-equilibrium dynamics; evidence and its interpretation; human participation; scientific infrastructure.

\clearpage

::: {#front:proposal-note .front-matter}
# Proposal Paper Note {.unnumbered}

This proposal paper presents the formulation of a problem, a set of insights and an initial design for the evolutionary improvement of an integrated science infrastructure by populations of language-model agents, in a world whose dynamics are reconstructed from evidence with the participation of people. It is circulated to present these insights and the design, and to invite discussion, criticism and competing proposals ahead of implementation.

The framework is at the design stage, and its implementation with language-model agents is the subject of the programme set out in Section~\ref{sec:programme}. The formal statements hold under their stated definitions and assumptions. The numerical illustrations concern two minimal models of synthetic populations and can be reproduced from the accompanying source. The comparison with existing systems rests on searches of the literature conducted in November 2026 and described in the source record. The programme of evaluation, its hypotheses and the provisions for safety are stated as intentions open to examination. The source record documents the origin of the design, the provenance of the figures and the verification of each reference.

# Usage and Scope {.unnumbered}

**Research use.** The paper supports discussion, analysis and independent development of evolutionary and ecological approaches to the improvement of software infrastructures by artificial agents. Work that builds on it should state which parts of the design it adopts, which it alters, and under what conditions of oversight any system is run. Corrections, objections and competing interpretations are welcome through the author contact on the title page.

**Licence.** Copyright © 2026 Wanhong HUANG. The author's original text and diagrams are offered under the [Creative Commons Attribution 4.0 International licence (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/). Reuse and adaptation follow that licence's attribution conditions. Retain the author credit, source and licence links, supplied notices, and an indication of modifications. Attribution describes the source and contribution accurately.

**Associated materials.** The software and repository figure assets retain their existing MIT permissions and notices. Third-party texts, data, software and figures retain their respective rights and licence terms. The figure manifest and source record identify the provenance of the materials used here. The full CC BY 4.0 terms are available in the [legal code](https://creativecommons.org/licenses/by/4.0/legalcode.en).

# Notice {.unnumbered}

**Definitions and scope.** Terms such as garden, ground, lineage, genome, organ, energy, reliance, steward, witness, evidential chain, reconstruction and environment have the roles specified in this paper, and Appendix C lists them. Terms taken from biology, ecology, thermodynamics and fluid dynamics serve as analogies, and the extent of each analogy is stated where it is used; Section~\ref{sec:turbulence} separates the established correspondences of the analogy with turbulence from conjecture. Application of the framework in another setting calls for an explicit interpretation of these roles.

**Scholarly context.** References locate the proposal within work on recursive self-improvement, evolutionary computation, artificial life, online learning, non-equilibrium statistical mechanics, ecology, the study of evidence and institutional analysis. Many of the works cited from 2025 and 2026 are preprints awaiting peer review; they are cited for what they report, and the verification ledger records how each reference was checked. Statements of absence from the literature report the results of broad, non-systematic searches.

**Evidential status.** The paper contains four kinds of statement, to be read separately. Propositions are mathematical claims proved from their assumptions. Numerical illustrations report the behaviour of minimal models. Statements of design describe the intended behaviour of a system yet to be built. Hypotheses are stated together with the observations that would refute them. Statements about safety are statements of design.
:::

::: {#front:ai-assistance .front-matter}
# Disclosure of AI Assistance {.unnumbered}

Claude (Anthropic) assisted substantially in the preparation of this paper. The proposal, the problem it addresses and the intuitions that guided the design are the author's. These intuitions are that the reference should be ecological, with evaluators that arise and dissolve; that power is a temporary and relational asymmetry; that evaluation, value and selection should form from below, without a central evaluator; that the machinery of reproduction belongs to the individual and should itself evolve; that the coupling of the system to its external environment is essential and knowledge of that environment partial; that disturbance of the kind seen in turbulence may be needed to prevent a permanent equilibrium; and that the dynamics of the external world are given to no one and are reconstructed from observable phenomena as others present them, so that the archiving, interpretation and presentation of evidence are central and people should take part in them. The title, and the evidential and humanist account of that reconstruction developed in the author's companion monograph, are likewise the author's. Working from these in dialogue with the author, Claude proposed the formalisation, the propositions and their proofs, and the minimal models, searched and summarised the literature through search agents, and drafted the manuscript, the figures and the supporting records.

**Scope of assistance.** AI-assisted preparation produced the wording, the structure of the document, the propositions and proofs, the code of the numerical illustrations and the figures. Mathematical arguments are to be assessed through the definitions, assumptions and proofs given. The numerical results can be reproduced from the accompanying source. The verification ledger records which references were checked against bibliographic records by AI agents and which remain unverified. The design record in the project repository preserves the course of the dialogue, including the points at which the assistant amended the author's intuitions.

**Authorial responsibility.** Wanhong HUANG directs the research scope, interpretation and dissemination of the paper. The author retains responsibility for the substantive arguments, the theoretical and numerical claims, references, attribution, permissions and approval of the released wording.
:::

\clearpage

```{=latex}
\setcounter{tocdepth}{2}
\tableofcontents
\clearpage
```
