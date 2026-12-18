"""Independent enumeration of all inclusive rectangles for two small designs."""
from itertools import product, combinations_with_replacement
import numpy as np


def evaluate(rows, mask, beta=1):
    x, y, fail, weight = np.asarray(rows, float).T
    flag = mask(x, y)
    true_positive = (flag * fail) @ weight
    selected = flag @ weight
    total_failure = fail @ weight
    return (selected / sum(weight), true_positive / total_failure,
            true_positive / selected if selected else None,
            (1 + beta**2) * true_positive / (beta**2 * total_failure + selected))


def exhaustive(rows, beta=1):
    axes = [sorted(set(row[k] for row in rows)) for k in (0, 1)]
    best = None
    for (a, b), (c, d) in product(*(combinations_with_replacement(x, 2) for x in axes)):
        result = evaluate(rows, lambda x, y: (x >= a) & (x <= b) & (y >= c) & (y <= d), beta)
        if best is None or result[-1] > best[-1]:
            best = (a, b, c, d, *result)
    return best


if __name__ == "__main__":
    grid = [(x, y, x >= 6 and y <= 3, 1) for x, y in product(range(10), repeat=2)]
    print("Known box", exhaustive(grid))
    held = [(5, 2, 1, 2), (6, 3, 1, 2), (7, 1, 0, 1), (7, 3, 1, 2), (9, 5, 0, 3)]
    for beta in (.5, 1, 2):
        print("Held out", beta, evaluate(held, lambda x, y: (x >= 6) & (y <= 3), beta))
    # A fuller one-dimensional sample for the paste check.
    rows = [(x, 0, x in (1, 2, 3, 4, 5), 1) for x in range(12)]
    print("Contiguous run", exhaustive(rows))
