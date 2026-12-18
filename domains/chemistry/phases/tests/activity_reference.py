"""Compare excess properties and derivatives with thermo 0.6.1. No data files."""
import io
import subprocess
import sys

import numpy as np
from thermo import NRTL, UNIQUAC, Wilson


def reference(t, xs):
    matrices = np.zeros((3, 3, 4))
    matrices[0, 1] = [-.3, 110, .03, .001]
    matrices[0, 2] = [.2, -130, -.01, .002]
    matrices[1, 0] = [.8, 230, -.05, -.001]
    matrices[1, 2] = [.1, 160, .04, -.002]
    matrices[2, 0] = [-.7, -210, .08, .003]
    matrices[2, 1] = [.3, -140, .01, -.001]
    a, b, c, d = [m.tolist() for m in np.moveaxis(matrices, -1, 0)]
    cross = 1. - np.eye(3)
    models = [
        NRTL(T=t, xs=xs, tau_as=a, tau_bs=b, tau_es=c, tau_fs=d,
             alpha_cs=(.2 * cross).tolist(), alpha_ds=(.0002 * cross).tolist()),
        Wilson(T=t, xs=xs, lambda_as=a, lambda_bs=b, lambda_cs=c, lambda_ds=d),
        UNIQUAC(T=t, xs=xs, rs=[2., .9, 1.3], qs=[1.8, 1.2, 1.5], tau_as=a, tau_bs=b, tau_cs=c, tau_ds=d)
    ]
    for model in models:
        gamma = np.array(model.gammas())
        derivatives = np.array(model.dgammas_dns()) / gamma[:, None]
        yield np.r_[model.GE(), model.HE(), model.SE(), model.CpE(), np.log(gamma),
                    model.dnHE_dns(), derivatives.ravel()]


def main(program):
    rng = np.random.default_rng(19881)
    cases = [(t, x.tolist()) for t in (286., 325., 371.) for x in rng.dirichlet(np.ones(3), 24)]
    inputs = "".join(" ".join(map(str, (t, *x))) + "\n" for t, x in cases)
    raw = subprocess.check_output([program, "--reference"], input=inputs, text=True)
    measured = np.loadtxt(io.StringIO(raw))
    expected = np.array([row for t, x in cases for row in reference(t, x)])
    np.testing.assert_allclose(measured, expected, atol=2e-10, rtol=1e-11)
    print(len(expected), "thermodynamic states, max abs. errors by column")
    print(np.max(abs(measured - expected), axis=0))


if __name__ == "__main__":
    main(sys.argv[1])
