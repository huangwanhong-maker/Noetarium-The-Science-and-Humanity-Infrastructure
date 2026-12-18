// Run from the repository root with node domains/developmental-biology/tests/run-tests.mjs
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { suite, cppChecks } from '../../../development/tools/checks.mjs';

const { assert, skip, done, lines } = suite();
const project = resolve(dirname(fileURLToPath(import.meta.url)), '..');
cppChecks({ assert, skip, lines }, { project, name: 'developmental-biology' });
done();
