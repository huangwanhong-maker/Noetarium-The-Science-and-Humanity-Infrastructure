#include <chemistry/solutions/impedance.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>

using namespace chemistry::solutions::transport;
namespace sf = chemistry::solutions::surface;
using calx::verification::Suite;

namespace {
constexpr double length = 12e-9, diffusion = 1e-9;
const sf::Electrolyte salt(7.,{{.01,1},{.01,-1}});

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

Channel uniform(std::size_t n) { return Channel::from_bulk(salt,{diffusion,diffusion},length,n); }

Channel operating(int mode, std::size_t n) {
  Vector fixed(n+1);
  if (mode==0) for (std::size_t j=0; j<=n; ++j)
    fixed[j] = -3*faraday*std::pow(std::sin(std::numbers::pi*j/n),2);
  Channel cell(length,{{1,1.2e-9},{-1,1.9e-9},{-2,.85e-9}},
               {Vector(n+1,12.),Vector(n+1,8.),Vector(n+1,2.)},0,0,fixed);
  if (mode==0) cell.steady({0,{12,8,2}},{.035,{8,4,2}});
  return cell;
}

void blocking(Suite& s) {
  const auto coarse = uniform(128), fine = uniform(256);
  double error = 0, extrapolated = 0, defect = 0, symmetry = 0, inventory = 0;
  bool passive = true, closed = true;
  for (double hz : {1e-3,1.,1e4,1e6,1e7,1e8,1e10,1e12}) {
    const auto exact = blocking_impedance(salt,length,diffusion,hz);
    const auto z0 = impedance(coarse,hz), z = impedance(fine,hz);
    error = std::max(error,std::abs(z.impedance/exact-1.));
    extrapolated = std::max(extrapolated,std::abs((4.*z.impedance-z0.impedance)/(3.*exact)-1.));
    defect = std::max(defect,z.current_defect/std::abs(z.admittance));
    passive &= z.impedance.real()>0 && z.impedance.imag()<0;
    closed &= z.ionic.front()==Complex{} && z.ionic.back()==Complex{};
    for (std::size_t i=0; i<=fine.intervals(); ++i)
      symmetry = std::max(symmetry,std::abs(z.potential[i]+z.potential[fine.intervals()-i]));
    for (const auto& c : z.concentrations) {
      Complex total = 0;
      for (std::size_t j=0; j<c.size(); ++j) total += c[j]*((j==0 || j+1==c.size()) ? .5 : 1.);
      inventory = std::max(inventory,std::abs(total)*fine.spacing());
    }
  }
  s.check("blocking continuum over fifteen frequency decades",error,4e-5);
  s.check("grid-extrapolated complex response",extrapolated,1e-6);
  s.check("total current relative spatial error",defect,1e-9);
  s.check("blocking inventory perturbation",inventory,1e-18);
  s.check("antisymmetric voltage perturbation",symmetry,1e-10);
  s.require("blocking current is displacement at ports",closed);
  s.require("positive resistance and capacitive phase",passive);
  const double lambda = salt.debye_length(), eps = salt.permittivity();
  const auto low = impedance(fine,1e-6);
  s.check("low frequency Debye overlap capacitance",low.apparent_capacitance.real()/
          (eps/(2*lambda*std::tanh(length/(2*lambda))))-1,4e-5);
  const auto high = impedance(fine,1e12);
  s.check("high frequency geometric capacitance",high.apparent_capacitance.real()/(eps/length)-1,1e-6);
  const auto terminal = terminal_impedance(low,.001,.2,.4);
  s.check("two compact layers and double-layer in series",
          -terminal.imag()*2*std::numbers::pi*low.frequency-(1/low.apparent_capacitance.real()+7.5),1e-10);
  s.check("area resistance adds directly",terminal.real()-low.impedance.real()-.001,1e-15);
}

void reservoirs(Suite& s) {
  const auto sample = uniform(100);
  const double conductivity = 2*salt.medium().solvent_density*.01*faraday*diffusion/salt.thermal_voltage();
  const auto open = Contact::reservoir;
  double error = 0, change = 0;
  for (double hz : {1.,1e5,1e8,1e11}) {
    const auto z = impedance(sample,hz,open,open);
    const Complex expected{conductivity/length,2*std::numbers::pi*hz*salt.permittivity()/length};
    error = std::max(error,std::abs(z.admittance/expected-1.));
    for (const auto& species : z.concentrations)
      for (auto c : species) change = std::max(change,std::abs(c));
  }
  s.check("open uniform conduction plus permittivity",error,1e-11);
  s.check("no concentration wave at uniform reservoirs",change,1e-9);
  const auto mixed = impedance(sample,1e-3,open,Contact::blocking);
  const double expected = salt.permittivity()/salt.debye_length()/std::tanh(length/salt.debye_length());
  s.check("single blocked plate capacitance",mixed.apparent_capacitance.real()/expected-1,3e-4);
  const auto mirror = impedance(sample,1e-3,Contact::blocking,open);
  s.check("reversing the blocking end",std::abs(mirror.admittance/mixed.admittance-1.),1e-11);
  auto operating_point = operating(0,64);
  const auto linear = impedance(operating_point,1e-3,open,open);
  auto current = [&](double drive) {
    auto copy = operating_point;
    return copy.steady({drive*.5,{12,8,2}},{.035-drive*.5,{8,4,2}}).current;
  };
  const double h = 1e-5;
  const double slope = (current(h)-current(-h))/(2*h);
  s.check("biased low-frequency conductance vs DC slope",linear.admittance.real()/slope-1,1e-7);
  const auto ions = sf::Electrolyte(7.,{{.012,1},{.008,-1},{.002,-2}});
  const auto ternary = Channel::from_bulk(ions,{diffusion,diffusion,diffusion},length,256);
  const auto equal = impedance(ternary,1e7);
  s.check("equal diffusion multivalent charge mode",
          std::abs(equal.impedance/blocking_impedance(ions,length,diffusion,1e7)-1.),5e-5);
}

void harmonic_drive(Suite& s) {
  constexpr double hz = 1e7, amplitude = 2e-5;
  const auto target = impedance(uniform(32),hz);
  auto sample = [&](int intervals) {
    auto cell = uniform(32);
    Complex first = 0;
    for (int j=1; j<=intervals*6; ++j) {
      const double phase = 2*std::numbers::pi*j/intervals;
      const double v = .5*amplitude*std::cos(phase);
      const auto r = cell.step(1./(hz*intervals),{v},{-v});
      if (j>5*intervals) first += r.current*std::exp(Complex{0,-phase});
    }
    return first*(2./(amplitude*intervals));
  };
  const auto a = sample(64), b = sample(128), c = sample(256);
  s.check("small drive time refinement",std::abs((a-b)/(b-c))-2,.08);
  s.check("complex linear response vs extrapolated transient",std::abs((2.*c-b)/target.admittance-1.),.0005);
}

void invalid(Suite& s) {
  auto cell = uniform(16);
  s.require("strictly positive frequency",rejects([&]{ impedance(cell,0); }));
  s.require("nonfinite frequency",rejects([&]{ impedance(cell,NAN); }));
  s.require("unknown contact",rejects([&]{ impedance(cell,1,static_cast<Contact>(-1)); }));
  s.require("physical diffusion required",rejects([&]{ blocking_impedance(salt,length,-1,1); }));
  s.require("series layer requires blocking contacts",rejects([&]{
    terminal_impedance(impedance(cell,1,Contact::reservoir),0,.2,.2);
  }));
  s.require("positive compact capacitance",rejects([&]{ terminal_impedance(impedance(cell,1),0,0,.2); }));
  cell.step(1e-10,{0},{.04});
  s.require("reject a still-charging operating point",rejects([&]{ impedance(cell,1e6); }));
  s.require("cannot reinterpret reservoir DC flow as blocking",rejects([&]{ impedance(operating(0,32),1e6); }));
}

void collocation(Suite& s) {
#ifdef CHEMISTRY_CACHE
  const auto fallback = std::filesystem::path(CHEMISTRY_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0; i<5; ++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"impedance/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional SciPy comparison, run solutions/tests/fixtures/impedance.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# SciPy ") || !line.ends_with(" harmonic PNP")) {
    s.require("readable harmonic reference",false);
    return;
  }
  double admittance = 0, charge = 0, potential = 0, concentration = 0, extrapolated = 0;
  for (int mode : {0,1,2}) {
    const auto left = mode==1 ? Contact::blocking : Contact::reservoir;
    const auto right = mode==0 ? Contact::reservoir : Contact::blocking;
    const auto coarse = operating(mode,256), fine = operating(mode,512);
    for (double hz : {1e5,1e7,3e8}) {
      if (!std::getline(in,line)) { s.require("complete harmonic PNP cache",false); return; }
      std::istringstream row(line);
      std::array<double,14> v{};
      for (double& a : v) if (!(row>>a) || !std::isfinite(a)) {
        s.require("finite harmonic PNP fields",false);
        return;
      }
      if (!(row >> std::ws).eof() || v[0]!=mode || v[1]!=hz) {
        s.require("valid harmonic PNP case",false);
        return;
      }
      const auto expected = [&](std::size_t i) { return Complex{v[i],v[i+1]}; };
      if (expected(2)==Complex{}) { s.require("nonzero AC reference",false); return; }
      const auto a = impedance(coarse,hz,left,right), b = impedance(fine,hz,left,right);
      admittance = std::max(admittance,std::abs(b.admittance/expected(2)-1.));
      extrapolated = std::max(extrapolated,std::abs((4.*b.admittance-a.admittance)/(3.*expected(2))-1.));
      charge = std::max(charge,std::abs(b.charge[0]-expected(4)));
      potential = std::max(potential,std::abs(b.potential[256]-expected(6)));
      for (std::size_t k=0; k<3; ++k)
        concentration = std::max(concentration,std::abs(b.concentrations[k][256]-expected(8+2*k)));
    }
  }
  s.require("all nine harmonic PNP cases",(in>>std::ws).eof() && !in.bad());
  s.check("SciPy complex admittance relative",admittance,1e-4);
  s.check("SciPy extrapolated admittance relative",extrapolated,1e-6);
  s.check("SciPy plate charge per volt",charge,1e-5);
  s.check("SciPy midpoint voltage per volt",potential,1e-5);
  s.check("SciPy midpoint concentrations per volt",concentration,.01);
}
} // namespace

int main() {
  Suite s;
  blocking(s);
  reservoirs(s);
  harmonic_drive(s);
  invalid(s);
  collocation(s);
  return s.done();
}
