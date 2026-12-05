// Checks of the neuromorphic-computing bridge: its C++ (spiking networks as data with their reference in snn, and their
// deployment on machines of the computer-engineering domain), built with CMake and run on calx's verification.
// Run from the repository root:  node domains/neuromorphic-computing/tests/run-tests.mjs

import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

import { suite, cppChecks } from '../../../development/tools/checks.mjs';

const { assert, skip, done, lines } = suite();
const domain = resolve(dirname(fileURLToPath(import.meta.url)), '..');

cppChecks({ assert, skip, lines }, { project: domain, name: 'neuromorphic-computing' });

done();
