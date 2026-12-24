# Category Studio tests mathematical structures and shows why claims hold or fail

12 November 2026 · Research News

**Summary:** Noetarium’s new Category Studio combines editable scripts with diagrams, derivations and counterexamples. Built on the independent kategoria foundation, it lets users investigate finite categories, relationships between structures and small data schemas. Results distinguish verified claims, failures and questions left undecided by computational limits.

Noetarium has added a workspace where users can write mathematical structures, test claims about them and inspect the reasons behind the answers. Category Studio, committed on 12 November, pairs a script editor with diagrams, derivations and named counterexamples. Its underlying library, kategoria, is an independent foundation intended for reuse across the project. [Development record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/45ca08d1fde953a59c4be85103ea4da4384f7dd2/development/decisions/0100-kategoria-and-the-category-studio.md).

The subject is category theory: mathematics concerned with objects, the arrows between them and how those arrows compose. Its language can describe structures as different as ordered numbers, algebraic systems and database schemas. Category Studio provides small, executable settings in which to explore those connections.

The interface answers each statement alongside the script that produced it. A claim may hold, fail or remain undecided, with an explanation of the result. When an equality follows from declared equations, the system can display a derivation step by step. When a claim fails in a finite structure, it can identify the instance that breaks it.

![Category Studio shows a script defining a commutative square alongside its diagram and a one-step derivation.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/45ca08d1fde953a59c4be85103ea4da4384f7dd2/assets/gallery/category-studio-01-a-commutative-square.jpg)

*A category defined by four generating arrows and an equation appears beside the script. The result includes both a diagram and the derivation of a claimed equality. Image: Noetarium.*

One introductory example uses the divisors of 12: 1, 2, 3, 4, 6 and 12. An arrow connects one number to another when the first divides the second. In this setting, asking for the categorical product of 4 and 6 returns 2—their greatest common divisor. Asking for their coproduct returns 12—their least common multiple. The example makes an abstract definition concrete: the answer depends on the relationships that define the structure.

The studio also examines groups, maps between categories, limits, adjunctions and diagrams of composed processes. Eleven supplied scripts offer starting points. Users can modify a declaration or equation and see which conclusions change.

The checking machinery separates finding an answer from checking the evidence for it. For selected constructions, a search proposes a candidate and a separate function tests it against the defining conditions. Derivations of path equalities are replayed by a checker using the declared equations. This gives users an inspectable basis for individual results within the implementation’s scope. [Studio documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/45ca08d1fde953a59c4be85103ea4da4384f7dd2/applications/category-studio/README.md).

A database example shows why this mathematics can reach beyond classroom exercises. It defines employees, departments and two relationships: where each employee works and who manages each department. An equation requires a department’s manager to work in that department. The supplied valid data satisfy the rule; a second declaration assigning the music department a manager who works in mathematics is rejected.

![Category Studio displays four employees, two departments and the relationships connecting them.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/45ca08d1fde953a59c4be85103ea4da4384f7dd2/assets/gallery/category-studio-06-data-on-a-schema.jpg)

*The example treats a schema as a category and its data as a structure-preserving assignment of sets and functions. A separate declaration in the script deliberately violates the schema’s equation. Image: Noetarium.*

The same script explores ways of moving data between schemas, including a simpler schema that omits managers. These operations draw on an established mathematical approach: David Spivak’s research on functorial data migration describes schemas as categories and data transfers through relationships between them. Category Studio makes small instances available for experimentation; it does not originate that theory. [Functorial Data Migration](https://arxiv.org/abs/1009.1166).

The distinction between a failed claim and an unfinished computation is central to the design. Searches and constructions have explicit bounds. If a bound prevents a decision, the answer is “undecided.” Finite examples can be checked exhaustively, but a finite list of generators and equations does not guarantee that the resulting category is finite.

There are other limits. A law that holds in one chosen matrix model is evidence about that model. It does not establish the law in every possible interpretation. Higher and enriched categories, and general rewriting of string diagrams using additional theory-specific laws, remain outside the implemented scope.

For education, the potential benefit is the ability to change an assumption and inspect its consequences. For research, it is a place to test small constructions, locate counterexamples and make structural requirements explicit. Those uses still need assessment in practice; the committed examples and project checks do not establish improvements in learning or research productivity.

The reusable foundation also creates a possible route towards categorical descriptions elsewhere in Noetarium. The development record specifically identifies the Market Foam’s categorical layer as future work. The new studio supplies mathematical machinery for such connections, while leaving their integration as a separate task.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

