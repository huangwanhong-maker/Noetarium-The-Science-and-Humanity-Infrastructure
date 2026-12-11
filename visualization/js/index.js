// The public interface of the shared visualization layer's provisional JavaScript.
// Code outside it imports from this file only.

export * from './contour.js'; // isolines and extrema of gridded fields
export * from './flow.js';    // particles that make a flow on the sphere visible
export * from './tiles.js';   // tiles of an equirectangular map service
export * from './units.js';   // the units in which quantities are shown, and numbers for reading
export * from './isosurface.js'; // a surface at a level of a volume, by surface nets
export * from './complex.js';    // cell complexes: realised in space, unfolded into nets, as Hasse diagrams; words and facets read
export * from './stars.js';   // the colour of a star from its colour index
export * as globe from './globe/index.js'; // virtual globes: tiles, figures, terrain, level of detail, imagery, controls, a three.js renderer
export * as gis from './gis/index.js';     // a city-scale GIS in three dimensions: the local frame, rings and ribbons, colours, a three.js scene
export * as map from './map/index.js';     // the 2D GIS: maps of the sphere in a projection, their view, names after a naming policy, figures (ADR 0069)
export * as board from './board/index.js'; // the board: notes, regions, links, plans and figures set out by hand, as operations on a model; arrangements, templates
export * as workspace from './workspace/index.js'; // a project's workspace: data bound to roles, slices of space and time, steps, views; what a chart gathers (ADR 0093)
export * as categories from './categories/index.js'; // categories drawn: diagrams by generators, cones, set-valued functors, derivations, string diagrams (ADR 0100)
export * as steering from './steering/index.js'; // the architecture of kybernesis drawn: an architecture script read, its computational graph with stages as columns, a report's methods and checks (ADR 0130)
export * as dynamics from './dynamics/index.js'; // dynamical systems drawn: charts, maps of basins and landscapes, eigenvalues, braids, the forms of rules; paths, strands and surfaces in the round (ADR 0103)
export * as plan from './plan/index.js'; // a building drawn by hand: the document noetarium.building/1, its operations, the plan as a drawing, the building in the round (ADR 0095)
export * as linked from './linked/index.js'; // linked data drawn: graphs of RDF laid out, Turtle and SPARQL coloured, W3C Web Annotations written and read (ADR 0119); forms from SHACL shapes (ADR 0120)
export * as iiif from './iiif/index.js'; // IIIF in the page: the arithmetic of tiles, and a deep-zoom viewer (ADR 0120)
export * as evidence from './evidence/index.js'; // evidence and the law drawn: a matter as its argument, the plan of proof, readings, passages in a text (ADR 0121)
export * as policy from './policy/index.js'; // evidence-based policy drawn: a theory of change with each claim's standing, a forest of studies, the worth of a study and of a unit (ADR 0122)
export * as multilateral from './multilateral/index.js'; // multilateral practice drawn: an undertaking as a round with no head, its trajectory as strands, a partnership's ledger, a rule's power, ideal points (ADR 0132)
export * as allocation from './allocation/index.js'; // allocation under scarcity drawn: a round as a channel and its plots in the order reached, options ordered by dominance, what is at stake, the sealed record and its rules, a budget by group (ADR 0136)
export * as energy from './energy/index.js'; // the energy of physical computers drawn: the account of a verified result from the wall plug to the primitive, its floors, shares, sensitivities and verdicts; a run's series and fields (ADR 0223)
// The scene model, the styles and the renderers (ADR 0005, 0053), each under its name.
export * as scene from '../scene/index.js';         // samplings, a field's answers, scales, visual expressions and their rules, legends, volumes
export * as styles from '../styles/index.js';       // colour in OKLab, the colour maps, colour-vision deficiencies
export * as renderers from '../renderers/index.js'; // a renderer's arithmetic: colouring, drapes, coloured curves
export { fieldMarks, canvasOf } from '../renderers/three/index.js'; // the marks in three.js, which is passed in
