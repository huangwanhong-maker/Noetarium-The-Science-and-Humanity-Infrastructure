// Checks of the legislation domain: international law treaty interpretation (UNCLOS Art. 121(3) & VCLT Arts. 31-33)
// and legislative/protocol drafting impact analysis, built with CMake and run on calx's verification.
// Run from the repository root:  node domains/legislation/tests/run-tests.mjs

import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { suite, cppChecks } from '../../../development/tools/checks.mjs';

const { assert, skip, done, lines } = suite();
const domain = resolve(dirname(fileURLToPath(import.meta.url)), '..');

cppChecks({ assert, skip, lines }, { project: domain, name: 'legislation' });

done();
