---
title: "kybernesis: A Revisable Meta-Foundation for Evolutionary Evidence-Based Policy Making"
author: "Wanhong HUANG"
email: "huangwanhong@serendip.ngo"
date: ""
subject: "Technical report"
keywords:
  - evidence-based policy making
  - evolutionary governance
  - categorical verification
  - provenance
  - policy transfer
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
    \captionsetup{font=small,labelfont=bf}
    \floatplacement{figure}{!t}
    \pagestyle{plain}
    \raggedbottom
    \renewcommand{\topfraction}{0.9}
    \renewcommand{\textfraction}{0.07}
    \setlength{\emergencystretch}{3em}
abstract: |
  Evidence-based policy making composes observation, interpretation, estimation, evaluation and authorised action. The composition requires explicit interfaces through which evidence, methods, evaluative standards and authority can be examined and revised. This technical report develops kybernesis, a software meta-foundation for steering systems known through evidence. An architecture declaration specifies typed blocks, ports, laws, boundaries and delayed connections. Structural constraints and categorical checks govern admission of architectures, while finite relational models support admission of methods to their blocks. Evaluation operators act on estimated states under declared readings and standards. Operational learning, collective choice and constitutional revision organise the evolution of policies and their evaluative terms. The implementation provides execution, recorded human interventions, branching, replay, ontology migration and conditional transfer between relational systems. Formal arguments and executable examples establish properties of the finite representations used for admission and recording. A riverside example develops Bayesian updating and sensitivity to semantic readings; an urban engagement illustrates composition of geographic evidence, standards and transfer assumptions. General policy evolution and constitutional governance define extensions of the implemented foundation. The resulting framework supports an inspectable account of knowledge production and policy practice, with the assumptions, evidential standing and authority of its constituent acts recorded explicitly.
---

**Keywords:** evidence-based policy making; evolutionary governance; categorical verification; provenance; policy transfer.

\clearpage

::: {#front:report-note .front-matter}
# Technical Report Note {.unnumbered}

This technical report presents the architecture, mathematical interfaces, implementation and finite verification of kybernesis within the Noetarium research infrastructure. It is issued for research discussion, technical examination and critical evaluation. The account connects a conceptual framework of evidence-based policy making with executable declarations, method admission and recorded human participation.

The formal arguments apply under their stated mathematical assumptions. Executable checks assess the finite representations and cases recorded in the verification transcript. General policy evolution, constitutional governance and empirical evaluation of policy practice form the research extensions identified in the report. The source and verification record specifies the implementation snapshots, figure provenance and scope of the checks.

# Usage and Scope {.unnumbered}

**Research use.** The report supports analysis, reproduction and development of evidence-to-action processes. Applications declare their observation designs, interpretations, evaluative standards and authority arrangements. Assessment of a target system supplies the evidence for its mechanisms, implementation and outcomes. Corrections and competing interpretations are welcome through the author contact on the title page.

**Licence.** Copyright © 2026 Wanhong HUANG. The author's original report text and diagrams are offered under the [Creative Commons Attribution 4.0 International licence (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/). Reuse and adaptation follow that licence's attribution conditions. Retain the author credit, source and licence links, supplied notices, and an indication of modifications. Attribution describes the source and contribution accurately.

**Associated materials.** The software and repository figure assets retain their existing MIT permissions and notices. Third-party texts, data, software and figures retain their respective rights and licence terms. The figure manifest and source record identify the provenance of the materials used here. The full CC BY 4.0 terms are available in the [legal code](https://creativecommons.org/licenses/by/4.0/legalcode.en).

# Notice {.unnumbered}

**Definitions and scope.** Terms such as register, fact, evidence, interpretation, evaluation and policy have the roles specified in this framework. Use in another domain calls for an explicit interpretation of these roles, a mapping of relevant relations and justification of the resulting application. Architecture, ontology and record declarations supply distinct analytical interfaces.

**Scholarly context.** References locate the framework within evidence-based policy, institutional analysis, stochastic decision processes and compositional methods. Comparisons between theories or methods should specify the objects, mappings and properties under examination. The stated assumptions and the cited sources determine the scope of the corresponding claims.

**Evidential status.** Formal representation, executable verification and empirical assessment address their respective evidential objects. Mathematical claims depend on their definitions and assumptions; implementation checks concern the recorded finite cases; policy conclusions require evidence appropriate to the target setting. The report's account of provenance supports examination of these relationships.
:::

\clearpage

::: {#front:ai-assistance .front-matter}
# Disclosure of AI Assistance {.unnumbered}

OpenAI Codex assisted with source inspection, manuscript drafting and editorial revision, bibliography management, LaTeX preparation, publication-figure label revisions and document verification. Assistance also included execution of the existing foundation test harness and preparation of the source and verification records. The project's development history separately records Claude assistance in the software and conceptual materials.

**Scope of assistance.** AI-assisted preparation produced wording, document structures and computational artefacts for examination. The verification transcript records the executed checks and their outputs. Mathematical arguments are assessed through the report's definitions, assumptions and proofs, while executable checks assess finite instances and implementation behaviour. The disclosure identifies the tools used in preparing this report and the work to which they contributed.

**Authorial responsibility.** Wanhong HUANG directs the research scope, interpretation and dissemination of the report. The author retains responsibility for the substantive arguments, empirical and theoretical claims, references, attribution, permissions and approval of the released wording. The framework and software are attributed through their development records, and the cited literature supplies the intellectual context of the methods discussed.
:::

\clearpage

# Introduction

Evidence-based policy making composes observation, interpretation, estimation, evaluation and authorised action. Observations arise under a collection design; interpretations specify the meanings of their terms; estimators infer conditions; evaluative operators apply standards; and authorised holders commit to actions. The relations among these activities determine the evidential grounds of a decision and the responsibilities attached to it.

An architecture for policy practice specifies these relations together with the procedures through which they can be revised. Evidence, methods, public priorities and institutional arrangements supply inputs to that revision. A recorded architecture allows an engagement to retain the grounds of its estimates and decisions while accommodating alternative methods, readings and standards.

This technical report develops **kybernesis**, a meta-foundation within Noetarium, the Science and Humanity Infrastructure. The meta-foundation supplies domain-independent interfaces for evidence-to-action processes. Domains provide substantive knowledge, and applications compose that knowledge for particular engagements. Cities, river basins and courts illustrate systems that can instantiate the framework.

The architecture is declared as data: types, kinds of fact, stages, blocks, ports, laws and wires. Methods enter through adapters whose admission is assessed against the obligations of their blocks. A trajectory records computational results, observations, human entries, amendments, reviews and method choices. An ontology declaration specifies the kinds, axes and relations used to describe facts.

The report develops the conceptual organisation of the loop, formal admission of architectures and methods, conditional transfer, and the recording of human and computational acts. Formal arguments and finite examples provide the mode of evaluation. A research programme connects the implemented foundation to evolutionary selection of policies, constitutional governance and empirical studies of policy practice.

## Policy learning and compositional methods

Evidence-based policy requires an argument connecting a mechanism to the supporting conditions of its target system [@cartwright2012]. Problem-driven iterative adaptation emphasises locally nominated problems, experimentation and feedback [@andrews2013]. Dynamic adaptive policy pathways organise contingent actions under deep uncertainty [@haasnoot2013]. These approaches motivate an architecture that carries learning through appraisal, implementation and policy revision.

Institutional analysis relates operational, collective-choice and constitutional decisions [@kiser1987]. kybernesis uses these levels to organise the objects subject to revision: actions under a policy, policies under evaluative terms, and the terms and rules of the framework. Authority and legitimacy enter through the institutional arrangements declared for an engagement.

Partially observable decision processes formalise action on beliefs and information gathering [@kaelbling1998]. Markov categories provide a compositional language for stochastic processes [@fritz2020], and categorical cybernetics studies processes interacting with environments and controllers [@capucci2022]. Functorial data migration provides a schema-and-instance account of records and their transformations [@spivak2012]. kybernesis draws on these structures to specify method admission, recorded human participation and a revisable ontology.

# Architecture of the evidence-to-action loop

## Registers and declared boundaries

The framework organises its objects into registers that specify their roles in the relation between a system and its record. The **ontological** register refers to the system's condition and realised action. The **manifestational** register holds evidence as traces of observation. The **relational** register holds interpretations, estimates, evaluations, rules and decisions. An estimated condition thus enters the record with its procedure of estimation and its evidential basis.

Figure~\ref{fig:loop} presents the architecture. Collection produces traces under an observation mechanism. Interpretation reads their terms; estimation forms a belief under those readings; evaluation applies declared operators to the belief. Policy making takes up evaluations, considers proposals and transferred practices, and establishes a policy. A decision enters implementation, with subsequent observations supplying the next turn. Constitutional declarations provide terms, operators, standards and rules at the boundary of the operational loop.

![Evidence-to-action architecture across ontological, manifestational and relational registers. Evaluation operators act on estimated states, while constitutional declarations, proposals and transferred practice enter through declared boundaries.](figures/fig-1-loop.svg){#fig:loop width=100%}

Collection belongs within the loop because inquiry is an action. An action space can include interventions and inquiries, with implementation represented by a channel between a decision and its realisation. Observations of implementation then support assessment of what was realised. The collection design, provenance and selection mechanism accompany the resulting traces.

## Geometry and computational representation

The framework treats geometry, duration, networks and language as structures declared by an instance. A turn specifies an order of operations. Policy versions and framework versions index their respective objects of revision. These declarations allow an engagement to use the spatial, temporal and disciplinary structures appropriate to its system.

The implemented admission machinery uses finite labels and beliefs over finite states. An extension to another mathematical space requires a computational representation, the structure needed by its methods, and an account of approximation. These requirements connect a conceptual signature to the executable methods available for an engagement.

# Evolutionary knowledge production and governance

## Operational learning, collective choice and constitutional revision

The nested loops in Figure~\ref{fig:governance-loops} organise the objects of learning and revision. The **operational loop** applies a policy to the current belief and incorporates observations. The **collective-choice loop** varies, judges and retains policies. The **constitutional loop** establishes the spaces, readings, operators, standards, kinds of fact and rules through which policies are generated and judged.

![Operational learning, collective choice and constitutional revision. The enclosing loops supply the evaluative terms and rules of the enclosed processes; schema migration and transfer connect framework versions and relational systems.](figures/fig-2-three-loops.svg){#fig:governance-loops width=100%}

An engagement can contain operational decisions under a standing policy and policy versions under standing evaluative terms. The record identifies the policy, readings, operators and standards used for an act. This indexing supports reconsideration of earlier evidence under an explicitly declared configuration.

Evolutionary knowledge production comprises variation, selection and retention under declared rules. Algorithms, practitioners, communities and language models can propose alternatives. Selection requires an evaluative procedure and authority to retain an alternative. Retention associates the adopted policy with the grounds of its admission. An evolutionary optimiser can participate through these interfaces.

## Policy representation and selection

A policy family relates a space of parameters $P$, a belief object $B$ and an action object $A$. Its deterministic signature is given in Equation~\ref{eq:policy-family}.

\begin{equation}
\pi:P\times B\longrightarrow A.
\label{eq:policy-family}
\end{equation}

A randomised policy uses a space of action laws as its codomain. The proposed evolutionary module operates on populations of policy parameters and an available record $\mathcal R$. Equation~\ref{eq:policy-selection} specifies its interface, where $\mathsf T$ represents uncertainty in variation or selection.

\begin{equation}
\Pi:\operatorname{Pop}(P)\times\mathcal R
\longrightarrow\mathsf T\operatorname{Pop}(P).
\label{eq:policy-selection}
\end{equation}

The implemented foundation provides block methods and recorded choices among them. The policy-selection interface defines an extension whose admission obligations include policy representation, evaluative procedures and the evidential basis of retention. The needs domain supplies an implemented precedent in evolutionary discovery of statements of need, with a protocol appropriate to that inferential task.

## Selection and confirmation evidence

Adaptive search requires an account of how candidate generation uses evaluation data. The reusable-holdout literature provides procedures for repeated adaptive consultation of validation data under specified conditions [@dwork2015]. Online testing with e-values provides error control for streams of hypotheses under dependence, conditional on valid test quantities [@xu2024]. These conditions form part of the admission requirements of a selection procedure.

The needs protocol assigns whole clusters to discovery, validation and confirmation. Search uses discovery data and consults validation through a budgeted Thresholdout mechanism. Confirmation tests admitted statements in order, using an online procedure and a sealed journal. The search reads discovery and validation results; confirmation results remain in a separate assessment channel. A permutation check compares populations and archives under alternative confirmation outcomes. The theory note states the bounded-query approximation and the role of stability screens.

For policy evolution, a selection protocol must declare the hypothesis, estimand, exploratory credit, confirmation evidence and test order. Assessment of deployed policies additionally requires a counterfactual design, implementation measures, delayed outcomes and distributional effects. The record provides the history through which those inferential choices can be examined.

# Evaluation of state, meaning and value

## Operators and uptake

An evaluation applies a declared operator to a belief under readings and, where applicable, a standard. Equation~\ref{eq:evaluation} defines the operator's output in its value space $V_k$.

\begin{equation}
v_k=J_k(b;\iota,\sigma_k)\in V_k.
\label{eq:evaluation}
\end{equation}

The belief $b$ carries state uncertainty; $\iota$ specifies readings of open terms; and $\sigma_k$ supplies the standard with its holder. These arguments locate epistemic, semantic and normative commitments within the evaluation. Figure~\ref{fig:evaluation} presents the operators in parallel. Features, needs, problems, risks and assets are examples declared with their operators. A composite operator can express a need calculated from a feature.

![Evaluation operators with declared beliefs, readings, standards, value spaces and scales. Uptake records a holder's commitment to respond to an evaluation within policy making.](figures/fig-3-evaluation.svg){#fig:evaluation width=100%}

An **uptake** associates an evaluation with a holder's commitment to act. The relation between evaluation and uptake makes priorities, authority and affected parties available for examination. A recorded evaluation can persist as a finding while holders deliberate over its uptake.

## Standing and measure

A conclusion carries a standing and an applicable measure. Standing records how a claim fares under admissible readings: clear, arguable, untenable or undecided. Measures include probabilities, intervals and estimates with error. A declared standard combines the components through a minimum standing, a probability threshold, or their conjunction.

Semantic sensitivity can be represented by an interval across readings. For a belief assigning 0.6 to shallow flooding and 0.4 to deep flooding, a strict reading that counts deep flooding gives concern probability 0.4; a reading that includes shallow and deep flooding gives 1.0. The range $[0.4,1]$ therefore records dependence on the meaning of concern. A sampling interval would require its own statistical construction. The method checks evaluate the semantic example directly.

Proposals enter a declared review or method-admission process. This procedure supplies the authority of a recorded conclusion and allows model-generated interpretations and policies to participate in variation under the engagement's rules.

## Measurement scales and comparison

Measurement theory characterises admissible transformations of nominal, ordinal, interval and ratio scales [@stevens1946]. A meaningful predicate preserves its truth when its values and numerical standard are represented consistently. Equation~\ref{eq:scale-invariance} states this requirement for a predicate $Q$ and an admissible transformation $g$.

\begin{equation}
Q(g\cdot v,g\cdot\sigma)=Q(v,\sigma).
\label{eq:scale-invariance}
\end{equation}

A representation-independent standard has a trivial transformation. A numerical threshold follows the units of its value space. Declaring the scale and aggregation rule makes these requirements available when evaluations are compared or combined.

The kernel searches declared families of transformations for counterexamples. The checks include an ordinal transformation that reverses a comparison of means. A counterexample refutes the predicate's invariance; a proof of invariance requires an argument covering the specified transformation group. Finite searches provide evidence over the transformations examined.

# Architecture, ontology and record schemas

## Declarations and analytical roles

An architecture specifies computation within a turn. An ontology classifies facts and their relations. A record schema specifies references and path equations. Figure~\ref{fig:kinds} presents the kinds and registers of the conceptual schema. The declarations share vocabulary while serving these respective analytical roles.

![Kinds of fact and their registers. Subkind arrows relate framework kinds and operator-declared evaluation kinds; colour and outline indicate their register and role.](figures/fig-4-kinds.svg){#fig:kinds width=100%}

Architecture scripts declare stages, types, blocks, ports, boundaries and wires. Admission requires unique names, matching port types, a source for each input, use of outputs, and acyclicity within a turn. Boundaries explicitly supply external inputs. Computational blocks declare their inputs, outputs and yielded kind. Evaluation examples are declared through operators within the Evaluation block.

The categorical model treats register, kind and stage orders as thin categories, with Fact terminal in the kind order. The kind-to-register assignment is functorial. The block-to-stage assignment extends to a functor from the category generated by within-turn wires. These claims and the graph constraints constitute complementary admission obligations.

## Categorical admission and graph constraints

The stage-order proposition characterises the categorical admission condition for the declared stage chain.

::: {#prop:stage-order}
**Proposition (stage order).** Suppose the category of stages is a finite chain and the category of steps is freely generated by the within-turn wires. An assignment of blocks to stages extends to a functor exactly when each generator goes to the same or a later stage.

*Proof.* A functor from a free category is determined by its assignments to objects and generating arrows. A wire can be assigned an arrow of the stage chain exactly when its source stage precedes or equals its target stage. The chain supplies the required composites. $\square$
:::

The [stage-order proposition](#prop:stage-order) permits a direct wire to map to a composite stage arrow. Mediation through observation therefore requires a condition on the wire graph. The implementation checks that a forward wire reaches the next stage or skips ahead within its register. A test wire from the system to evaluation satisfies the stage-functor condition and is refused by this graph constraint. The example locates the mediation requirement in the part of the specification that expresses it.

## Architecture admission and ontology migration

An architecture revision supplies a versioned declaration subject to admission. Methods are re-admitted to their blocks. Behavioural preservation can be added as an obligation for a particular revision, according to the outcomes or interfaces the engagement requires.

The ontology module declares registers, kinds, nominal or ordered axes, and relations typed by their endpoints. A revision maps kinds, axis values and relations into a target declaration. Admission requires register preservation, applicable order preservation, compatible relation endpoints and a functorial map of kind orders. Forward migration relabels records and reports information losses and newly required fields. This operation supplies the implemented migration interface; adjoint migrations and constitutional governance belong to the broader programme in Figure~\ref{fig:governance-loops}.

# Method admission and execution

## Process composition and Bayesian estimation

Let $S$ denote system states, $A$ actions, $O$ observations and $B$ beliefs. In a Markov-category representation, the transition, observation, estimator and policy compose into the steering step of Equation~\ref{eq:steering-step}.

\begin{equation}
\operatorname{step}:S\otimes B\longrightarrow S\otimes B.
\label{eq:steering-step}
\end{equation}

Figure~\ref{fig:steering-step} presents the composition. The policy reads a belief, the transition acts on the system, and an observation informs the next belief. In a finite probabilistic instance, stochastic kernels represent transition and observation, with uncertainty carried by their morphisms.

![Steering-step composition in a Markov category. Belief informs the policy, action enters the system transition, and observation supplies the estimator's update.](figures/fig-5-one-step.svg){#fig:steering-step width=90%}

For a finite transition kernel $K_a(s,s')$ and observation likelihood $L_a(s',o)$, Equation~\ref{eq:bayes-update} gives the prediction and posterior. The update applies when its denominator is positive.

\begin{equation}
\begin{aligned}
\bar b(s')&=\sum_s b(s)K_a(s,s'),\\
b'(s')&=\frac{L_a(s',o)\bar b(s')}{\sum_u L_a(u,o)\bar b(u)}.
\end{aligned}
\label{eq:bayes-update}
\end{equation}

An observation assigned zero probability by the model produces a contradiction report. The checked implementation retains the predicted belief with an untenable standing, preserving the information needed to reconsider the prior or mechanism.

## Admission of finite method tabulations

A method adapter reads a block's inputs and returns values of its declared output types. The implementation tabulates output shadows over representative inputs. Finite values use labels and belief shadows use supports. Belief representatives include uniform laws and skewed laws on supports containing multiple states. kategoria evaluates the block's laws in the resulting relational model.

For a tabulated relation $f:X\to Y$, let $d$ denote deletion and $c$ copying. Equation~\ref{eq:method-laws} states totality and determinism, with the semicolon denoting composition in execution order.

\begin{equation}
f;d_Y=d_X,\qquad f;c_Y=c_X;(f\otimes f).
\label{eq:method-laws}
\end{equation}

Estimator soundness is expressed using partial identities $m$ and $m'$ on consistent state-belief pairs before and after the step. Equation~\ref{eq:support-soundness} requires support preservation relative to the declared transition and observation relations.

\begin{equation}
m;\operatorname{step}=m;\operatorname{step};m'.
\label{eq:support-soundness}
\end{equation}

The finite Bayesian support proposition establishes this preservation for transitions and observations of positive probability.

::: {#prop:bayesian-support}
**Proposition (Bayesian support).** In a finite Bayesian model, suppose $b(s)>0$, $K_a(s,s')>0$ and $L_a(s',o)>0$. The posterior after action $a$ and observation $o$ assigns positive weight to $s'$.

*Proof.* The prediction satisfies $\bar b(s')\ge b(s)K_a(s,s')>0$. The positive likelihood gives a positive numerator. The denominator is a finite sum of non-negative terms including that numerator, so the posterior weight is positive. $\square$
:::

The [Bayesian support proposition](#prop:bayesian-support) concerns the finite model and its support assumptions. Executable admission applies the corresponding laws to representative tabulations. Probability calibration concerns the empirical adequacy of the laws, and verification over a broader belief space requires representatives or proofs covering that space.

## Execution and observation

An admitted architecture with methods assigned to its blocks executes in a topological order of the within-turn wires. Delayed wires read values from the previous turn. A seeded stream supports sampling of finite probabilistic outputs. The engagement records observations where the world supplies the loop; the referred condition belongs to the process model.

Predefined adapters support declared, construal-based and precedent-based interpretation; possibilistic and Bayesian estimation; exceedance evaluation; and threshold or heuristic-search policy methods. The face-value estimator provides a counterexample to support soundness: a dry condition can produce an alarm, while literal acceptance of the alarm excludes that condition. Its refusal exercises the method-admission obligation.

# Transfer between relational systems

## Lenses and mechanism compatibility

Transfer declares an interpretation of the target in the source system's terms and a realisation of source actions in the target. Figure~\ref{fig:transfer} presents these maps as a lens. In a deterministic representation, $f:S_X\to S_J$ interprets target states and $g:A_J\to A_X$ realises source actions. Their composition with a source policy induces a target policy, using the corresponding map on beliefs where required.

![Transfer lens between relational systems. Interpretation and action realisation connect the transition routes whose compatibility is assessed under a declared metric, tolerance and supporting conditions.](figures/fig-6-transfer.svg){#fig:transfer width=90%}

Equation~\ref{eq:transfer-compatibility} states the compatibility obligation for the declared dynamics.

\begin{equation}
f\circ\tau_X\circ(1\times g)
\;\approx\;\tau_J\circ(f\times 1).
\label{eq:transfer-compatibility}
\end{equation}

The implementation supports probabilistic interpretations and compares pushed-forward laws. Relational checking compares reachability supports exactly. Law-level checking measures total variation at target states and source actions and applies a declared tolerance. The report of a transfer identifies the level, metric and assumptions used in its assessment.

## Supporting conditions and outcome evaluation

A support factor is sufficient when its presence restricts the target to states where the transfer condition holds. It is necessary when compatibility implies the factor. These properties are evaluated within the declared models; observations supply evidence about the factor in the target.

Readings of the target's terms can yield different beliefs or lenses. Under a reading, the belief may lie within, outside or across the compatible states. Across readings, the implementation reports standing and a range of probabilities assigned to those states. This measure concerns compatibility under the declared belief.

Supporting conditions connect the transfer model to evidence-based policy practice [@cartwright2012]. Causal transportability addresses identification of a target effect from source experiments and target observations under a selection diagram [@pearl2014]. Applying a transfer model therefore involves both a compatibility assessment and an account of how its laws are supported by available evidence.

Outcome evaluation supplies a further obligation: an operator, a standard and an appropriate comparison under the target's dynamics. Mechanism compatibility and policy benefit answer these respective questions. Their separate entries allow an engagement to trace the evidential basis of a transfer and the value of its outcome.

# Records and authorised participation

## Trajectories of computational and human acts

A trajectory records values by branch, turn and block with the acts that produced them. A method applies an admitted adapter; an observation supplies an external value; a person fills or amends an entry; and a review accepts or refuses it. Amendments retain the computed value alongside the person's entry. Role-based rules determine authority, while proposals enter the applicable review procedure.

Checks of a human entry concern its type, the person's authority and applicable block bounds. An estimate excluding the states allowed by the evidence is refused, while an estimate retaining a subset can be entered with a remark. The entry and the remark provide the grounds for later review. General soundness of an estimator is assessed through method admission.

Recomputation applies to downstream values produced by methods. Human entries are preserved with a stale status when their dependencies require reconsideration. A method choice is sealed with its branch and starting turn. Branches inherit the parent's record at the point of branching, providing a defined basis for alternative readings, standards or methods.

Files are identified by SHA-256 digests and acts enter a hash-chained journal. Verification checks digests, the chain and correspondence between acts and entries. Replay recomputes method results. A trusted seal retained independently provides a reference for challenging an altered history. Use within an institution also requires an identity arrangement and authority rules appropriate to its participants.

## Schema equations and provenance

A structured record can be represented as a set-valued functor $D:\mathcal S\to\mathbf{Set}$: objects are tables, arrows are references and equations require paths to agree [@spivak2012]. Figure~\ref{fig:record-rules} presents the path constraints. Conforming references and commuting composites define an admissible instance of this schema.

![Commutativity constraints of the record schema. Paths relate evidence, readings, evaluations, standards, decisions and uptake.](figures/fig-7-rules.svg){#fig:record-rules width=100%}

The trajectory records operational acts, choices and replay alongside this schema-level account of consistency. Its W3C PROV export represents entities, activities and agents [@prov2013]. Derivation links identify the inputs to a conclusion, the act that generated it and the entries that depend on an amended estimate or file. Source assessment and authorisation accompany this provenance account in the engagement.

# Finite examples and application composition

## Bayesian estimation in the riverside model

The riverside example is an invented finite system for method evaluation. Its states are dry, shallow and deep; its actions are wait and protect; and its observations are calm and alarm. Transition probabilities, rewards and likelihoods are declared model parameters. Equation~\ref{eq:riverside-transition} gives the transition matrix for waiting.

\begin{equation}
K_{\mathrm{wait}}=
\begin{pmatrix}
0.8&0.2&0\\
0.2&0.5&0.3\\
0&0.3&0.7
\end{pmatrix}.
\label{eq:riverside-transition}
\end{equation}

The alarm likelihoods are $(0.1,0.6,1.0)$. A uniform prior remains uniform after prediction with this transition matrix. Equation~\ref{eq:riverside-posterior} gives the posterior following an alarm.

\begin{equation}
b'=\frac{(0.1,0.6,1.0)}{1.7}
=\left(\frac1{17},\frac6{17},\frac{10}{17}\right)
\approx(0.0588,0.3529,0.5882).
\label{eq:riverside-posterior}
\end{equation}

The marginal alarm probability is $1.7/3$. The method suite checks this calculation against the adapter's output. The posterior retains positive weight on a dry condition because that condition can produce an alarm. The example therefore links the Bayesian calculation to the support obligation of Equation~\ref{eq:support-soundness}.

The belief $(0,0.6,0.4)$ used in the evaluation example serves a complementary purpose: it isolates semantic sensitivity under the strict and inclusive readings of concern. The examples distinguish uncertainty within an estimated state from dependence on the terms used to evaluate it.

## Urban engagement and declared transfer

The Urban Studio integration composes an engagement entitled *Freetown learning from Miyako*. Evidence computed from public geographic and hazard data enters a trajectory with declared readings, standards and transition laws. Human amendments, reviews, branches, method choices and transfer assessments support its examination as an evidence-to-action process.

The engagement declares its 0.95 evacuation target and transition probabilities as assumptions of the demonstration. These declarations provide a basis for examining the relation among geographic evidence, an evaluative target and a transfer mechanism. The case illustrates composition and recording; an assessment of policy effectiveness would require a study of the target population, implementation and outcomes.

The foundation's transfer checks use an invented source and target whose states combine reachability, response to warnings and an outcome. The compatibility region is evaluated under a declared tolerance and compared with the support factors. This example exercises the relational and law-level transfer procedures within a finite model.

## Implementation scope

Table~\ref{tab:implementation-scope} locates the architecture, method, recording and transfer facilities within the foundation and identifies the application and evolutionary interfaces. The table relates implemented facilities to the assessment each supplies.

::: {#tab:implementation-scope}
| Component | Implementation | Assessment |
|:--|:--|:--|
| Architecture scripts and revisions | Foundation | Structural constraints and categorical claims |
| Method admission and execution | Foundation | Finite tabulations and execution cases |
| Standing, measure and scales | Foundation | Verdict rules and transformation counterexamples |
| Trajectories, choices and replay | Foundation | Recording, authority and integrity properties |
| Ontology and forward migration | Foundation | Kind mappings, information loss and required fields |
| Transfer lenses | Foundation | Relational and law-level compatibility |
| Urban engagement | Application integration | Composition of evidence, assumptions and human acts |
| Evolutionary discovery of needs | Domain implementation | Adaptive discovery and confirmation protocol |
| General policy evolution | Proposed module | Policy representation and controlled selection |
| Constitutional governance | Proposed module | Authority, change rules and migration obligations |

: Implementation scope of the foundation and its application interfaces.
:::

# Verification and evidential scope

## Finite declarations and executable checks

Verification examines the declared architecture, finite method models and recorded acts at the reviewed source snapshot. The existing CMake/CTest harness passed **162 of 162 checks** across its check programs. The schema session's assertions are included within this result. The accompanying source record identifies the revisions, dependencies and execution transcript.

The suite exercises admitted examples and deliberately invalid instances: a shortcut around observation, a backwards wire, an evaluation example substituted for a structural block, the face-value estimator, altered entries and journals, unauthorised choices, invalid ontology revisions and incompatible transfers. These cases test the checkers' decisions against the encoded obligations.

Structural checks assess the graph and types. Categorical checks decide specified claims in the generated finite presentations and models. Software checks compare implementation outputs with arithmetic and expected decisions. Together these procedures provide evidence about the finite representations and cases examined. Empirical evaluation addresses the adequacy of observations, inferred mechanisms and interventions for a target system.

## Representation and assessment scope

Method admission concerns representative tabulations; support soundness concerns the declared transition and observation relations; and transfer checking concerns the supplied lenses and dynamics. Probability calibration, causal identification and outcome benefit each require an assessment suited to their evidential object. Integrity checks similarly depend on the supplied record, seals and identity arrangement.

Tabulation grows with products of representative inputs and combinations of supports. Application to larger systems requires a representation whose computational cost and approximation error are assessed for the intended task. A scalability study can examine state-space size, trajectory length and the number of participating institutions under a declared workload.

# Policy practice and research programme

## Inspectable composition and substantive judgement

The meta-foundation supports inspection of the relations that give an analysis its grounds. An estimate refers to observations and readings. An evaluation identifies its operator, scale, standard and holder. A policy records the commitments through which it was adopted. Architecture and ontology admission provide obligations for constructing a revised configuration.

Formal methods can identify missing references, invalid compositions, unsound estimator behaviour within a model and incompatible transfer assumptions. Specific refusal reports provide a basis for repair. Substantive judgement supplies objectives, mechanisms and authority through the participants and institutions of an engagement. Recording those inputs makes their role in the analysis available for deliberation and challenge.

Architecture, ontology and record declarations support distinct forms of revision: recomputation under a method, interpretation under a reading, adoption of a standard and migration of a recorded fact. Their explicit interfaces preserve the grounds on which an engagement revisits evidence and establishes a decision.

## Evaluation of engagement practice

A prospective study can compare engagements using a common set of evidence and substantive methods under different recording arrangements. The comparison would examine the contribution of declared architectures and trajectories to dependency recovery, detection of unsupported assumptions, reproducibility across analysts and construction of admissible revisions.

Practitioners and affected participants should take part in assessing the intelligibility of the record and the opportunities for review. A policy-effect study additionally requires a defined intervention, an outcome measure, an appropriate counterfactual and a prospectively declared analysis. Transfer studies can assess supporting conditions, the predictive adequacy of declared mechanisms and outcomes under the target's dynamics.

## Evolutionary and constitutional extensions

The proposed evolutionary module requires policy representations, admissible variation, selection procedures and isolation of confirmation evidence. The constitutional module requires recorded authority and rules of change, assessed under the rules in force, together with migration and information-loss obligations. Forward ontology migration supplies an implemented interface for part of this programme.

Further mathematical work concerns uncertainty doctrines beyond the finite implementation, conditional support arguments in broader spaces, composition of approximate transfers with explicit error bounds, and policy-dependent observation channels. These are research questions whose assumptions and evidential requirements can be specified through the foundation's interfaces.

# Conclusion

kybernesis supplies a revisable architecture connecting evidence, interpretation, estimation, evaluation, policy and action. Architecture, method, ontology and record declarations make their respective obligations explicit. Operational learning, collective choice and constitutional revision organise the settings in which knowledge production and governance can evolve.

The implemented foundation supports admission, execution, recording and transfer in finite representations. Formal arguments and executable examples establish properties within that scope. Policy evolution, constitutional governance and empirical evaluation extend the programme towards the selection of policies and the assessment of their use in practice.

# Software availability {.unnumbered}

The [kybernesis source snapshot](https://github.com/huangwanhong-maker/kybernesis/tree/f0393add1d848b2383e30c7efb7717f20c2cef42) and the [Noetarium integration snapshot](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/259bf8af9c58e35f9a30e3d6a7cce982dc43062d) accompany the source and verification record. The report package includes editable sources, a verified bibliography and publication figures. The front matter describes report licensing, associated-material notices and AI assistance.

# References {.unnumbered}

::: {#refs}
:::
