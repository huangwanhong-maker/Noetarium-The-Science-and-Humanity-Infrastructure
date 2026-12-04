// Checks of the linguistics domain: its C++ (declared languages, the corpus and its readings, protocols, the landscape, vitality,
// shift, relational dynamics and linked data), built with CMake and run on calx's verification.
// Run from the repository root:  node domains/linguistics/tests/run-tests.mjs

import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { suite, cppChecks } from '../../../development/tools/checks.mjs';

const { assert, skip, done, lines } = suite();
const domain = resolve(dirname(fileURLToPath(import.meta.url)), '..');

cppChecks({ assert, skip, lines }, { project: domain, name: 'linguistics' });

done();
