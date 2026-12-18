"""pythonradex 3.0.2, using the registered LAMDA data. Run from the repo root."""
from pathlib import Path
import csv

from pythonradex import helpers, radiative_transfer

output = Path(__file__).with_name("populations.csv")
with output.open("w", newline="") as f:
    writer = csv.writer(f, lineterminator="\n")
    writer.writerow("slab,T,n_para,n_ortho,N,dv,Tbg,J,p,tau,Tex".split(","))
    for slab in (0, 1):
        for temp, para, ortho, column, width, bg in [
            (12, 210, 35, 1e14, 1.5, 2.7255),
            (30, 3000, 1000, 2e16, 2, 2.7255),
            (85, 1e5, 3e5, 7e17, 3, 10.902),
        ]:
            cloud = radiative_transfer.Source(
                "data/cache/lamda-co/co.dat",
                "LVG slab" if slab else "static sphere",
                "rectangular" if slab else "Gaussian",
                width * 1e3, use_Ng_acceleration=False)
            cloud.relative_convergence = 1e-11
            cloud.update_parameters(
                N=column * 1e4, Tkin=temp,
                collider_densities={"para-H2": para * 1e6, "ortho-H2": ortho * 1e6},
                ext_background=lambda nu: helpers.B_nu(nu=nu, T=bg),
                T_dust=0, tau_dust=0)
            cloud.solve_radiative_transfer()
            for j in range(1, 7):
                writer.writerow([slab, temp, para, ortho, column, width, bg, j,
                                 cloud.level_pop[j], cloud.tau_nu0_individual_transitions[j-1],
                                 cloud.Tex[j-1]])
