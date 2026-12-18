"""Optional freshwater cross-check against PyCO2SYS at matching constants."""
import os
from pathlib import Path
import numpy as np
import PyCO2SYS as pyco2


def derivative(function, x, step):
    return (function(x-2*step) - 8*function(x-step)
            + 8*function(x+step) - function(x+2*step)) / (12*step)


def references():
    temperature, x = np.meshgrid([10., 25., 35.], [0., .025, .04, .12, .20, .239, .241, .32])
    temperature, x = temperature.ravel(), x.ravel()
    for kind in (2, 8):  # fixed total dissolved carbon or fixed neutral CO2*
        def solve(a, par1_type=1, ph=None, buffers=0):
            return pyco2.sys(par1=(2400-10000*a)/(1+a) if ph is None else ph,
                             par1_type=par1_type,
                             par2=2000/(1+a) if kind == 2 else 12.,
                             par2_type=kind, opt_k_carbonic=8, opt_pH_scale=3,
                             salinity=0, temperature=temperature, opt_buffers_mode=buffers)

        result = solve(x, buffers=1)
        if kind == 2:
            # beta_alk is d(alkalinity in mol/kg)/d(ln[H+]) at fixed DIC.
            capacity = -np.log(10.)*result['beta_alk']
        else:
            # Keep CO2* fixed when varying pH. This changes total DIC.
            capacity = derivative(lambda ph: solve(x, 3, ph)['alkalinity']*1e-6,
                                  result['pH'], 1e-4)
        slope = derivative(lambda a: solve(a)['pH'], x, 2e-7)
        constants = ['k_carbonic_1', 'k_carbonic_2', 'k_water']
        species = ['aqueous_CO2', 'bicarbonate', 'carbonate', 'hydroxide']
        for i in range(len(x)):
            yield [kind, x[i], temperature[i],
                   *(-np.log10(result[key][i]) for key in constants),
                   result['pH'][i], *(result[key][i]*1e-6 for key in species),
                   capacity[i], slope[i]]


if __name__ == '__main__':
    root = Path(os.environ.get('SCIENCE_CACHE', Path(__file__).resolve().parents[5] / 'data/cache'))
    path = root / 'titration/reference.txt'
    rows = np.array(list(references()))
    if not np.all(np.isfinite(rows)):
        raise ValueError('nonfinite carbonate reference')
    path.parent.mkdir(parents=True, exist_ok=True)
    np.savetxt(path, rows, fmt='%.17g', header=f'PyCO2SYS {pyco2.__version__} freshwater')
    print(path)
