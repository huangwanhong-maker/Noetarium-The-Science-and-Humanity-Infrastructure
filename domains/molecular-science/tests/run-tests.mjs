// Checks of the molecular-science domain: its C++ (molecules as graphs, held to RDKit on 1,305 molecules, and as words of simplices),
// built with CMake and run on calx's verification.
// Run from the repository root:  node domains/molecular-science/tests/run-tests.mjs

import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { suite, cppChecks } from '../../../development/tools/checks.mjs';

const { assert, skip, done, lines } = suite();
const domain = resolve(dirname(fileURLToPath(import.meta.url)), '..');

cppChecks({ assert, skip, lines }, { project: domain, name: 'molecular-science' });

done();
