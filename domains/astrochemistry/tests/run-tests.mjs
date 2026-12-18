// The astrochemistry domain's checks run from ordinary CMake and Calx.
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { suite, cppChecks } from '../../../development/tools/checks.mjs';

const { assert, skip, done, lines } = suite();
const project = resolve(dirname(fileURLToPath(import.meta.url)), '..');
cppChecks({ assert, skip, lines }, { project, name: 'astrochemistry' });
done();
