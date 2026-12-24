# Tabula adds an AI agent that builds research boards and runs approved analysis tools

11 November 2026 · Research News

**Summary:** Noetarium’s Tabula now lets users ask an AI agent to create notes, calculations, maps and plans directly on its research board. The agent can use installed plug-ins selected by the user, with board edits recorded in its undo history. Demonstrations combine generated assumptions with retrieved data while keeping their different origins visible.

Tabula, Noetarium’s visual workspace for organising ideas and evidence, can now turn a natural-language request into editable work on the board. A new AI-agent plug-in creates notes, connects claims, builds formulas and plans, and runs installed analysis modules that the user has allowed it to use.

The update, committed on 11 November, connects a language model to the workspace’s existing objects and calculations. Its output remains on the canvas as notes, tables, maps and schedules that a person can inspect, change or remove. An accompanying panel records the actions as they happen. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/13c3e0335214ad64a8900050f9f8cb2f61c8f204/development/release-notes/2026-11-11.md)

In one gallery demonstration, the user asks for a market-size exercise for a specialty café in Melbourne, with assumptions on separate notes and existing cafés mapped beside them. Starting with an empty board, the agent creates six assumptions, builds calculations from their named quantities, runs the installed business-location module and displays its returned records on a map.

The two kinds of information have different origins. The module returns 1,677 cafés and restaurants from the City of Melbourne’s 2024 Census of Land Use and Employment. The agent supplies the population, purchasing and spending assumptions used in its sales exercise, explicitly identifying all six as invented placeholders. The resulting sales figures are consequences of those guesses, not a measured market or a validated business forecast. [Gallery demonstration](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/13c3e0335214ad64a8900050f9f8cb2f61c8f204/docs/gallery.md)

![An AI-created Tabula board with six assumption notes, linked calculations, a café-location module and a map, beside the agent’s action log.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/13c3e0335214ad64a8900050f9f8cb2f61c8f204/assets/gallery/board-09-an-agent-sizes-a-market.jpg)

*The agent builds a café-market exercise and maps records returned by an installed module. Its response labels the six numerical assumptions as placeholders. The map’s census records do not validate the adjacent sales calculation. Image: Noetarium; establishment data: City of Melbourne, CLUE.*

That separation is central to the feature’s research value. A reader can follow a displayed result back to the quantities that produced it, replace an unsupported assumption and examine the revised calculation. The agent helps assemble the analytical structure; whether its assumptions are defensible remains a question for evidence and human review.

The agent has fourteen tools for working with the board. They cover reading content, adding and editing items, connecting notes, drawing strokes, arranging objects, managing layers, reading and creating tables, applying templates, adding cards and running modules. Selected items provide context for requests referring to “this” or “these”. A user can therefore ask for changes to an existing part of a board as well as request a new layout. [Agent design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/13c3e0335214ad64a8900050f9f8cb2f61c8f204/development/decisions/0091-an-agent-on-the-board.md)

The connection uses tool calling: the model requests a defined operation, Tabula executes it and returns the result, and the model can continue from that response. This follows the client-tool pattern documented by Anthropic. In Tabula, the operations act on the same board structures used by the manual interface. [Tool-use documentation](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)

Board edits enter the existing undo history, allowing a person to reverse changes step by step. An entire conversation turn is not currently undone with one command. Checks also reject certain invalid operations before they are applied. For example, a proposed schedule must satisfy the board’s date and dependency syntax; an error identifies the offending line so that the model can revise it. These checks establish whether an operation can be represented, not whether the proposed plan is scientifically or practically sound.

A second demonstration shows the agent working beside an existing brainstorm. Asked for a six-week plan to test a neighbourhood café idea, it creates a Gantt chart with dependencies, adds a linked risk note and underlines the title using the board’s drawing tool. The example demonstrates coordination between planning, notes and drawing within one request. It does not establish that the generated timetable is feasible.

Users control access to subject-specific capabilities through the agent’s settings. The panel lists installed plug-ins and the templates, cards and modules they provide. Users choose which plug-ins the agent may use, with a separate switch for running computational modules. The executor checks those permissions when a call arrives, including after settings change during a conversation. The board’s basic editing tools remain available. [Application documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/13c3e0335214ad64a8900050f9f8cb2f61c8f204/applications/tabula/README.md)

![The agent settings panel showing provider configuration, plug-in selections and a separate control for running modules.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/13c3e0335214ad64a8900050f9f8cb2f61c8f204/assets/gallery/board-10-what-the-agent-may-use.jpg)

*The settings distinguish basic board operations, access to installed plug-ins and permission to run their modules. The implemented provider is Anthropic’s Claude. Image: Noetarium.*

The agent exposes no general-purpose tool for writing and executing its own code. Its computational route is through installed modules and their declared inputs. Because plug-ins already describe what they need, the agent can discover their available capabilities without a separate integration written for each subject. The commit also adds reusable support for plug-in panels and server-side handlers.

Claude is the provider implemented in this release; interfaces for other providers are present but have not yet been used. The server stores a user-supplied API key in a personal settings folder outside the repository and served data cache, and does not return the saved key to the page. Using the agent does send board content—notes, tables and quantities—to the model provider as part of the interaction. Plug-in permissions govern actions; they are not a setting for keeping selected board content away from the provider.

The present agent reads structured board content rather than inspecting its pictures. Images, charts and pen strokes are described to it, not supplied as visual input. Its conversation also lasts only for the current visit, although the board itself uses Tabula’s existing saving mechanism. Generated text is instructed to distinguish facts from assumptions and provide sources, but the implementation does not verify that those sources are correct or that the instruction was followed.

The development record reports 65 new automated checks, bringing Tabula’s suite to 108, plus two live browser demonstrations containing 32 assertions. The automated checks use scripted model responses and test providers; they examine tool behaviour, permissions and conversation handling. These are software checks, not evidence that the agent’s analyses are accurate or that it improves research outcomes.

For future scientific work, the opportunity is to make the first draft of an analysis easier to construct and examine. A researcher could ask for competing hypotheses, a plan for collecting evidence or a calculation built from explicit assumptions, then revise the resulting objects directly. The useful test will be whether this saves effort while preserving careful judgement. The new release provides an inspectable working surface for that question, with the model’s proposals left open to correction.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
