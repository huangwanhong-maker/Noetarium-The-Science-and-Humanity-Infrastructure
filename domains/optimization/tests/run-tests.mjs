// Checks of the optimization domain: core multi-objective problem primitives (`problem`),
// the `event-scheduling` subdomain, and its `travel-route` sub-subdomain, built with CMake
// and run on calx's verification.
// Run from the repository root:  node domains/optimization/tests/run-tests.mjs

import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { suite, cppChecks } from '../../../development/tools/checks.mjs';

const { assert, skip, done, lines } = suite();
const domain = resolve(dirname(fileURLToPath(import.meta.url)), '..');

cppChecks({ assert, skip, lines }, { project: domain, name: 'optimization' });

done();
