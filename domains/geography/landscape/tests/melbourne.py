"""Check the Melbourne Sentinel-2 connectivity example with independent SciPy labels."""

import argparse
import io
from pathlib import Path
import subprocess

import numpy as np
from scipy import ndimage


def components(mask, degree):
    stencil = ndimage.generate_binary_structure(2, 1 if degree == 4 else 2)
    labels, _ = ndimage.label(mask, stencil)
    mass = np.bincount(labels.ravel()).astype(np.int64)
    mass[0] = 0
    return labels, mass


def totals(mask, degree):
    labels, sizes = components(mask, degree)
    left = set(labels[:, 0]) - {0}
    top = set(labels[0, :]) - {0}
    return [sizes.max(), sizes @ sizes,
            int(bool(left.intersection(labels[:, -1]))), int(bool(top.intersection(labels[-1, :])))]


def counts(active, missing, degree):
    contact = np.array([[0, 1, 0], [1, 0, 1], [0, 1, 0]])
    around = ndimage.convolve(active.astype(int), contact, mode="constant")
    exterior = active[[0, -1], :].sum() + active[:, [0, -1]].sum()
    background = around[~active & ~missing].sum()
    unclear = around[missing].sum()
    state = totals(active, degree)
    return [active.sum(), len(components(active, degree)[1]) - 1, 400 * state[1] / active.size,
            20 * background, 20 * unclear, 20 * exterior, *state, *totals(active | missing, degree)]


def trial_changes(active, missing, degree, effects):
    labels, sizes = components(active, degree)
    before = sizes @ sizes
    ids = np.flatnonzero(~missing)
    if set(ids) != effects.keys():
        raise ValueError("incomplete effects")
    through = np.array([effects[i][0] for i in ids])
    changes = np.array([effects[i][1] for i in ids])
    rng = np.random.default_rng(20260316)
    selected = set(rng.choice(ids, size=96, replace=False))
    for flag in (True, False):
        group = np.flatnonzero(active.ravel()[ids] == flag)
        selected.update(ids[group[np.argsort(changes[group])[-16:]]])
        selected.update(ids[group[np.argsort(through[group])[-16:]]])
        best = ids[group[np.argmax(through[group])]]
        print(f"{degree} neighbors, {'delete' if flag else 'insert'} cell {best}, "
              f"separated or joined {effects[best][0]//2:,} pre-existing unordered pairs")
    for i in selected:
        trial = active.copy()
        trial.flat[i] = not active.flat[i]
        lab, mass = components(trial, degree)
        delta = abs(before - mass @ mass)
        size = sizes[labels.flat[i]] if active.flat[i] else mass[lab.flat[i]]
        np.testing.assert_equal(effects[i], (delta - (2 * size - 1), delta))
    print(f"{len(selected)} independent site changes agree")


def measure(executable, path):
    table = np.genfromtxt(path, names=True, delimiter=",")
    row, col = np.divmod(np.arange(128**2), 128)
    np.testing.assert_array_equal(table["easting"], 320610 + 20 * col)
    np.testing.assert_array_equal(table["northing"], 5812750 - 20 * row)
    values = table["ndvi"].reshape(128, 128)
    missing = ~np.isfinite(values)
    stream = io.StringIO()
    np.savetxt(stream, np.column_stack([~missing.ravel(), np.nan_to_num(values).ravel()]), fmt=["%d", "%.17g"])
    output = subprocess.run([executable, "--scene"], input=stream.getvalue(), text=True, check=True,
                            stdout=subprocess.PIPE).stdout
    effects = {4: {}, 8: {}}
    curves = {}
    randomization = {}
    blocks = {}
    for line in output.splitlines():
        kind, degree, *entry = line.split()
        degree = int(degree)
        if kind == "level":
            threshold, *observed = map(float, entry)
            active = values >= threshold
            np.testing.assert_array_equal(observed, counts(active, missing, degree))
            curves[degree, threshold] = observed
            if threshold == .5:
                print(f"{degree} neighbors, {int(observed[0]):,} sites, {int(observed[1]):,} patches, "
                      f"{observed[2]/10000:.3f} ha effective mesh, largest {int(observed[6]):,} to "
                      f"{int(observed[10]):,} sites")
        elif kind == "site":
            i, joint, delta = map(int, entry)
            effects[degree][i] = (joint, delta)
        elif kind == "blocks":
            side, movable, sites, p = entry
            blocks[degree, int(side)] = (int(movable), int(sites), float(p))
            print(f"{degree} neighbors, {side} x {side}: {movable} mobile blocks, {sites} mobile cells, p={p}")
        elif kind == "test":
            side, threshold, *result = map(float, entry)
            randomization[degree, int(side), threshold] = result
        else:
            raise ValueError("unrecognized output")
    levels = np.arange(3, 17)/20
    for degree in (4, 8):
        trial_changes(values >= .5, missing, degree, effects[degree])
        for side in (1, 4, 8, 16):
            masks = missing.reshape(128//side, side, 128//side, side).transpose(0, 2, 1, 3)
            patterns, n = np.unique(masks.reshape(-1, side*side), axis=0, return_counts=True)
            movable = (n > 1) & (~patterns).any(axis=1)
            mobile, sites, global_p = blocks[degree, side]
            np.testing.assert_equal(mobile, n[movable].sum())
            np.testing.assert_equal(sites, n[movable] @ (~patterns[movable]).sum(axis=1))
            for t in levels:
                observed, mean, sd, z, point, adjusted = randomization[degree, side, t]
                np.testing.assert_equal(observed, curves[degree, t][7] / values.size**2)
                np.testing.assert_allclose(z, (observed-mean)/sd if sd else 0., atol=5e-10)
                if not .005 <= point <= adjusted <= 1:
                    raise ValueError("tail probabilities out of order")
            np.testing.assert_equal(global_p, min(randomization[degree, side, t][-1] for t in levels))
    return values, curves, effects, randomization, blocks


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("scene", type=Path, help="CSV from remote_sensing/tests/validate_scene.py")
    args = parser.parse_args()
    measure(args.executable.resolve(), args.scene)
