// Run the field surveys' C++ checks and optional Lean audit.
// From the root, node development/tools/check-field-methods.mjs [--suite=environment] [--offline] [--lean] [--verbose]
import { spawnSync } from 'node:child_process';
import { mkdirSync, mkdtempSync, rmSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = resolve(dirname(fileURLToPath(import.meta.url)), '../..');
const build = join(root, 'build', 'field-methods');
const options = new Set(process.argv.slice(2));
const suites = new Map();
suites.set('fields', [
  ['foundations/klimax', 'klimax', ['criticality', 'relaxation', 'percolation', 'absorbing', 'bursts', 'reversal', 'fluctuations', 'exposure', 'indicators', 'inference',
    'passages', 'excursions', 'conditioned', 'triggering', 'triggering_calibration', 'warnings', 'evidence', 'episodes', 'zeros', 'zeros_contour', 'zeros_cumulants', 'zeros_lee_yang', 'zeros_sampling']],
  ['foundations/morphe', 'morphe', ['ideals', 'graded', 'lie', 'stabilizer_chain', 'complex_geometry',
    'arithmetic_tensor', 'filtered_morse', 'steenrod', 'finite_schemes', 'exterior', 'integer_modules', 'chain_maps', 'cosets', 'rewriting',
    'sheaf_cochains', 'sheaf_laplacian', 'sheaf_intervals', 'sheaf_spectrum', 'sheaf_updates',
    'matroid', 'bergman', 'tropical_cycles', 'matroid_chow', 'matroid_duality', 'matroid_hodge', 'matroid_simplicial',
    'arrangement', 'orlik_solomon', 'polynomial_matrix', 'canonical_forms', 'polynomial_modules', 'resolutions', 'monomial_betti',
    'graded_modules', 'derived', 'derived_reference', 'derived_intersection', 'extensions',
    'grid_morphisms', 'grid_intervals', 'grid_decomposition', 'grid_obstructions',
    'zigzag', 'zigzag_homology', 'bifiltration', 'cohomology_operations', 'cubical', 'bottleneck',
    'integral_persistence', 'integral_intervals', 'spectral_sequence', 'filtered_maps',
    'persistent_one', 'integral_one', 'circle_coordinates', 'torus_coordinates']],
  ['foundations/physis', 'physis', ['covariant', 'kahler', 'open_algebra', 'counting', 'scalar_hmc',
    'causal_dynamics', 'wilson_flow', 'registers', 'matrix_product', 'heom', 'records', 'currents', 'rare',
    'divisibility', 'divisibility_data', 'divisibility_prediction', 'divisibility_probes', 'noise', 'noise_fit', 'tomography', 'tomography_fit', 'process_tensor', 'maxwell',
    'relaxation', 'transient', 'spectral_clusters', 'susceptibility', 'metastability',
    'thermal', 'thermal_generator', 'thermal_transport', 'thermal_populations', 'thermometry',
    'surface_geometry', 'bending', 'circle_bending', 'shape_relaxation', 'bending_modes', 'shape_uncertainty',
    'cartan', 'cartan_forms', 'spin_connection', 'development', 'observer_tides', 'circular_holonomy',
    'whitney', 'vector_heat', 'hyperbolic', 'parameterization', 'jacobi', 'geodesic_shooting',
    'wilson_fermion', 'pseudofermion', 'uniformization', 'sheet_flow', 'sheet_solutions', 'vlasov_poisson', 'polarized_transfer', 'geodesic_transfer',
    'gaussian', 'gaussian_monitoring', 'periods', 'jacobian', 'flat_torus', 'causal_triangulation', 'fixed_area']],
  ['domains/astronomy', 'astronomy', ['pulsar_timing', 'stochastic_gw_response', 'stochastic_gw_spectra', 'stochastic_gw_limits',
    'cosmology_spin_spectra', 'distribution',
    'rv_orbit', 'rv_profile', 'rv_search', 'rv_diagnostics', 'rv_mixture',
    'reverberation_response', 'reverberation_condition', 'reverberation_delays',
    'high_energy_counts', 'high_energy_response', 'high_energy_inference',
    'localization_coverage', 'localization_posterior', 'localization_followup',
    'moving_groups_kinematics', 'moving_groups_inference', 'orbit_determination', 'asteroseismology', 'photometry', 'emission_lines', 'variability', 'transit_inference', 'reconstruction', 'cosmology_dispersion', 'cosmology_burst_search', 'cosmology_expansion']],
  ['domains/genomics', 'genomics', ['comparative_reference_archive']],
  ['domains/evolution', 'evolution', ['phylogeny_quartet_algebra', 'phylogeny_comparative']],
  ['domains/chemistry', 'chemistry', ['activity', 'miscibility', 'titration', 'speciation', 'interface', 'confinement', 'transport', 'impedance',
    'aerosol', 'activation', 'partition', 'uptake', 'sections', 'transients', 'thermonet', 'thermonet_inference', 'alloys', 'alloys_equilibrium', 'alloys_transitions', 'alloys_balance', 'alloys_sensitivity',
    'isotopes', 'isotopes_inference', 'powder', 'powder_inference']],
  ['domains/molecular-science', 'molecular_science', ['polarization', 'factorization', 'response',
    'multireference', 'casscf', 'sensitivity', 'coupled_cluster', 'respa', 'nuclear', 'exchange', 'switching', 'hamiltonian', 'vibronic',
    'kinetics', 'driven', 'reactive', 'wavepackets', 'reweighting', 'reweighting_profiles', 'reweighting_uncertainty']],
  ['domains/developmental-biology', 'developmental_biology', ['tissues', 'growth', 'bilateral', 'trajectory', 'deformation', 'outlines', 'botany']],
]);
suites.set('environment', [
  ['foundations/tyche', 'tyche', ['assimilation', 'ensemble', 'local']],
  ['domains/geography', 'geography', ['overlay', 'disaggregation', 'map_audit', 'remap', 'reconstruction', 'remap_uncertainty', 'arcs', 'mosaic',
    'remote_sensing', 'sar', 'altimetry', 'burn_scar', 'interferometry', 'motion', 'scan', 'landscape', 'trajectories',
    'image_persistence', 'region_witnesses', 'connection', 'bottlenecks', 'routing', 'transport']],
  ['domains/climate', 'climate', ['extremes', 'drought', 'adjustment', 'event_risk', 'footprints', 'reconstruction', 'network', 'moisture', 'humid_heat']],
  ['domains/oceanography', 'oceanography', ['reef_stress', 'reef_reconcile', 'reef_transfer']],
  ['domains/tides', 'tides', ['harmonics', 'uncertainty', 'surges']],
  ['domains/civil-engineering', 'civil_engineering', ['overflow_balance', 'overflow_scheduling', 'overflow_control', 'overflow_uncertainty']],
  ['domains/hydrology', 'hydrology', ['stormwater', 'inlets', 'inundation', 'response', 'response_fit', 'delivery', 'inflow', 'water_security', 'river_oxygen', 'river_treatment', 'stream_metabolism', 'metabolism_fit', 'oxygen_monitor']],
  ['domains/ecology', 'ecology', ['occupancy', 'conservation', 'accounts', 'flux', 'tree_rings', 'distributions',
    'distribution_spatial', 'survey_accumulation', 'survey_risk', 'survey_design', 'forest_remeasurement',
    'forest_lidar', 'forest_allometry', 'forest_estimation', 'forest_calibration', 'forest_census', 'forest_deadwood',
    'connectivity', 'passage', 'corridors', 'traces',
    'forest_stand', 'forest_resilience', 'foodweb_trophic', 'foodweb_flows',
    'foodweb_uncertainty', 'foodweb_interactions', 'foodweb_stability', 'foodweb_seasonal']],
  ['domains/climate-risk', 'climate_risk', ['hazards', 'compound', 'exposure', 'pathways', 'index_support', 'support_design']],
  ['domains/air-quality', 'air_quality', ['monitoring', 'retrieval_columns', 'retrieval_optimal', 'retrieval_footprints',
    'receptor_mixing', 'receptor_factorization', 'receptor_composition']],
  ['domains/urban-science', 'urban', ['thermal', 'journeys', 'reliability', 'bikeshare', 'services', 'heat_routes', 'heat_routes_shade', 'heat_routes_access',
    'segregation', 'segregation_assignment', 'segregation_bounds', 'segregation_change']],
  ['domains/urban-risk-management', 'urban_risk_management', ['water']],
]);

suites.set('decisions', [
  ['domains/social-provision', 'social_provision', ['overlap', 'overlap_deprivation', 'overlap_information', 'overlap_regret', 'overlap_mobility']],
  ['domains/policy', 'policy', ['discovery', 'robustness', 'pathways_risk', 'pathways_planner', 'pathways_audit', 'pathways_capacity',
    'commitment_solver', 'commitment_information', 'commitment_enumeration', 'liquidity']],
  ['domains/economics', 'economics', ['distribution_welfare', 'distribution_change',
    'distribution_opportunity', 'distribution_vulnerability', 'equilibrium_benchmark', 'equilibrium_markets',
    'equilibrium_response', 'equilibrium_pressure', 'equilibrium_exposure',
    'synthetic_sdid', 'synthetic_augmented', 'synthetic_inference', 'synthetic_sensitivity',
    'railchoice_panel', 'railchoice_mixture', 'railchoice_service',
    'commuting_choice', 'commuting_markets', 'commuting_incidence', 'commuting_attribution',
    'principal_selection', 'principal_effects', 'principal_bands', 'principal_joint',
    'targeting_scores', 'targeting_learning', 'targeting_evaluation', 'targeting_allocation', 'targeting_randomization',
    'cutoffs', 'adoption_group_time', 'adoption_events', 'adoption_inference', 'adoption_trends']],
]);

const selected = [];
for (const flag of options) {
  if (flag.startsWith('--suite=') && suites.has(flag.slice(8))) selected.push(flag.slice(8));
  else if (!['--lean', '--offline', '--verbose'].includes(flag))
    throw new Error('Unknown option ' + flag + '. Available suites are ' + [...suites.keys()].join(', '));
}
const projects = (selected.length ? selected : [...suites.keys()]).flatMap(key => suites.get(key));

const tmp = join(build, 'tmp');
mkdirSync(tmp, { recursive: true });
const env = { ...process.env, TMPDIR: tmp, TEMP: tmp, TMP: tmp };
const empty = options.has('--offline') ? mkdtempSync(join(build, 'empty-')) : null;
if (empty) {
  env.SCIENCE_CACHE = empty;
  delete env.ASTRONOMY_STRIPE82;
  delete env.URBAN_JOURNEYS_GTFS;
} else {
  // CTest switches to the test directory. Interpret relative inputs at the caller.
  for (const key of ['SCIENCE_CACHE', 'ASTRONOMY_STRIPE82', 'URBAN_JOURNEYS_GTFS']) {
    if (env[key]) env[key] = resolve(env[key]);
    else delete env[key];
  }
}

function run(command, args, cwd = root) {
  const p = spawnSync(command, args, { cwd, env, stdio: 'inherit' });
  if (p.error) throw p.error;
  if (p.status !== 0) throw new Error(command + ' failed with ' + (p.signal || p.status));
}

try {
  let total = 0;
  for (const [project, prefix, names] of projects) {
    const dir = join(build, prefix);
    const tests = names.map(name => 'check_' + prefix + '_' + name);
    run('cmake', ['-S', project, '-B', dir, '-DCMAKE_BUILD_TYPE=Release']);
    run('cmake', ['--build', dir, '--config', 'Release', '--parallel', env.CMAKE_BUILD_PARALLEL_LEVEL || '2',
      '--target', ...tests]);
    const selection = ['--test-dir', dir, '-C', 'Release', '-R', '^(' + tests.join('|') + ')$'];
    // --no-tests=error alone misses a partially registered suite.
    const listing = spawnSync('ctest', [...selection, '--show-only=json-v1'], { env, encoding: 'utf8' });
    if (listing.error) throw listing.error;
    if (listing.status !== 0) throw new Error(listing.stderr || 'CTest listing failed for ' + project);
    const registered = JSON.parse(listing.stdout).tests;
    const active = registered.filter(t => !t.properties.some(p => p.name === 'DISABLED' && p.value));
    const missing = tests.filter(name => !active.some(t => t.name === name));
    if (missing.length || registered.length !== tests.length)
      throw new Error('Missing, disabled or duplicate tests in ' + project + ' ' + missing.join(', '));
    // A program skipped by a CTest property also gives a successful exit status.
    // Require each selected program to run, even when optional observations are absent.
    for (const test of active) {
      if (test.properties.some(p => ['SKIP_RETURN_CODE', 'SKIP_REGULAR_EXPRESSION'].includes(p.name)))
        throw new Error('Focused checks cannot use CTest skip properties. See ' + test.name);
    }
    run('ctest', [...selection, '--no-tests=error', '--output-on-failure',
      ...(options.has('--verbose') ? ['-V'] : [])]);
    total += active.length;
  }
  if (!options.has('--verbose'))
    console.log('Use --verbose to see which optional reference comparisons ran or were skipped.');
  console.log(total + ' C++ test programs passed.');
  if (options.has('--lean')) {
    const lean = join(root, 'formal', 'lean');
    const dest = join(build, 'lean');
    mkdirSync(join(dest, 'Noetarium', 'Mathematics'), { recursive: true });
    env.LEAN_PATH = dest;
    for (const name of ['Finite', 'Word', 'Exchange', 'Readout', 'Reversal', 'Area', 'Risk', 'Thermal', 'Overlap']) {
      const stem = 'Noetarium/Mathematics/' + name + 'Certificates';
      run('lean', ['-DautoImplicit=false', '-DrelaxedAutoImplicit=false', '-DwarningAsError=true',
        '-o', join(dest, stem + '.olean'), stem + '.lean'], lean);
    }
    run('lean', ['-DwarningAsError=true', 'Tests/FiniteCertificates.lean'], lean);
  }
} finally {
  if (empty) rmSync(empty, { recursive: true, force: true });
}
