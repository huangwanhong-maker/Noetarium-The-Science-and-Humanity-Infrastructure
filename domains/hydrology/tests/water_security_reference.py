"""Independent cyclic storage and delivery checks. Requires NumPy and SciPy."""
import numpy as np
from scipy.optimize import linprog

# Synthetic monthly volumes in cubic metres.
INFLOW = np.array([24, 34, 68, 95, 60, 28, 11, 6, 8, 14, 14, 26]) * 1000.


def solve(inflow, capacity=None, delivery=None):
    # Variables S_t (start of month), spill_t, capacity, delivered volume.
    # Enforce S_{n+1}=S_1 by indexing storage cyclically.
    n = len(inflow)
    routing = np.zeros((n, 2 * n + 2))
    limits = np.zeros_like(routing)
    for t in range(n):
        routing[t, t] -= 1
        routing[t, (t + 1) % n] += 1
        routing[t, n + t] = 1
        routing[t, -1] = 1 / .85
        limits[t, t] = 1
        limits[t, -2] = -1

    cost = np.zeros(2 * n + 2)
    if capacity is None:
        cost[-2] = 1
    else:
        cost[-1] = -1

    bounds = [(0, None)] * (2 * n)
    for fixed in (capacity, delivery):
        bounds.append((fixed, fixed) if fixed is not None else (0, None))

    result = linprog(cost, A_eq=routing, b_eq=inflow - 6000., A_ub=limits,
                     b_ub=np.zeros(n), bounds=bounds, method="highs")
    if not result.success:
        raise ValueError(result.message)
    return result.x[-2:]


if __name__ == "__main__":
    print("Required m³ for 20,000 m³/month", solve(INFLOW, delivery=20000.)[0])
    for cap in (50000., 80000., 100000., 150000., 200000.):
        print("Capacity", cap, "firm m³/month", solve(INFLOW, capacity=cap)[1])
