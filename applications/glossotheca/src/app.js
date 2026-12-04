// Glossotheca (ADR 0215): a corpus of language in place and relation, as a project of the studios. Its views are the corpus (its
// items, their words, glosses and materials), the atlas (the corpus where it stands, with a clock), the relations (at an instant and
// along their lives), the languages (declared ones, invented ones among them: their sounds, words and grammar, parsed, drawn from,
// changed) and the analyses (the languages of the place, vitality, shift, relational dynamics). The map, table, chart and board of
// the studio page stand beside them for what a project keeps of its own.

import { startStudio } from '/visualization/js/workspace/studio.js';
import { corpusView } from './corpus.js';
import { atlasView } from './atlas.js';
import { relationsView } from './relations.js';
import { languagesView } from './languages.js';
import { analysesView } from './analyses.js';

startStudio({
  name: 'glossotheca', title: 'Glossotheca', engineWord: 'the linguistics engine',
  scriptHelp: 'A script of one\'s own may use science.linguistics: the corpus is the project\'s corpus.json, its holdings under holdings/ by their SHA-256.',
  workbench: null,
  views: [corpusView(), atlasView(), relationsView(), languagesView(), analysesView()],
  first: 'corpus',
});
