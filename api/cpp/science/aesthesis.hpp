// Aesthesis: unified C++20 JSON composition bridging musicology (pitch, tuning, rhythm, harmony, counterpoint),
// philosophy (arguments, values, aesthetics), and kategoria::rosetta (ADR 0282 Four Universal Common Languages).
// Pure header-only, zero file/network I/O; nothing is kept between requests. (ADR 0283)

#pragma once

#include "json.hpp"
#include "sounding.hpp"

#include <kategoria/rosetta_compilers/four_language_compilers.hpp>
#include <musicology/counterpoint/counterpoint.hpp>
#include <musicology/harmony/harmony.hpp>
#include <musicology/pitch/pitch.hpp>
#include <musicology/rhythm/rhythm.hpp>
#include <musicology/tuning/tuning.hpp>
#include <philosophy/aesthetics/judgment.hpp>
#include <philosophy/values/vaf.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace science::aesthesis {

namespace mp = musicology::pitch;
namespace mt = musicology::tuning;
namespace mr = musicology::rhythm;
namespace mh = musicology::harmony;
namespace mc = musicology::counterpoint;
namespace pv = philosophy::values;
namespace pa = philosophy::aesthetics;
namespace kr = kategoria::rosetta;

inline Json vec_double(const std::vector<double>& xs) {
  Json a = Json::array();
  for (double x : xs) a.push(x);
  return a;
}

inline Json vec_int(const std::vector<int>& xs) {
  Json a = Json::array();
  for (int x : xs) a.push(static_cast<double>(x));
  return a;
}

inline Json vec_size(const std::vector<std::size_t>& xs) {
  Json a = Json::array();
  for (std::size_t x : xs) a.push(static_cast<double>(x));
  return a;
}

inline Json vec_str(const std::vector<std::string>& xs) {
  Json a = Json::array();
  for (const auto& x : xs) a.push(x);
  return a;
}

inline Json fiber_json(const kr::FiberVec& f) {
  Json a = Json::array();
  for (double x : f) a.push(x);
  return a;
}

// Curated Humanities & Musical Systems expressed directly in the Canonical 10-Fiber Rosetta Basis (ADR 0282 / ADR 0283):
//   [0] f_grad : conservative potential / tonal gravity
//   [1] f_hol  : Tonnetz 5-limit comma holonomy (L1 native)
//   [2] f_ord  : contrapuntal voice-crossing braid / non-commutative order (L2 native)
//   [3] f_syn  : multivariate rhythmic / polyphonic synergy (L3 native)
//   [4] f_pad  : prime-ratio arithmetic / p-adic tuning valuation (L4 native)
//   [5] f_deg  : local Tonnetz / voice incidence degree (L1, L2)
//   [6] f_fish : Plomp-Levelt psychoacoustic curvature / spectral precision (L1, L3, L4)
//   [7] f_dev  : harmonic shear / asymmetric interval anisotropy (L1, L4)
//   [8] f_mem  : cyclic rhythmic & cadential memory (L2, L3)
//   [9] f_mod  : modular pitch-class / pulse lattice Z_n (L2, L4)
inline std::vector<kr::BenchmarkSystem> humanities_rosetta_systems() {
  return {
      {"H01", "Coltrane Hexatonic Cycle (PL)^3",       "Musicology",  "L1/L4",    {0.42, 0.96, 0.35, 0.25, 0.72, 0.78, 0.84, 0.65, 0.55, 0.90}, 128},
      {"H02", "Syntonic Comma Pump (LR)^4 PL",         "Musicology",  "L1/L4",    {0.78, 0.88, 0.25, 0.20, 0.95, 0.72, 0.91, 0.58, 0.68, 0.85},  81},
      {"H03", "Palestrina Counterpoint + Braid D3",    "Counterpoint","L2/L1",    {0.85, 0.22, 0.97, 0.45, 0.30, 0.82, 0.76, 0.40, 0.88, 0.75},   3},
      {"H04", "Quarter-Comma Meantone Wolf (G#-Eb)",   "Tuning",      "L4/L3",    {0.62, 0.74, 0.10, 0.18, 0.98, 0.50, 0.95, 0.92, 0.35, 0.82},  80},
      {"H05", "West African Bembe E(7,12) x E(4,9)",   "Rhythm",      "L2/L3/L4", {0.38, 0.45, 0.76, 0.92, 0.48, 0.60, 0.54, 0.36, 0.96, 0.94},  36},
      {"H06", "Three-Step Aesthetic Quotient Tower",   "Aesthetics",  "L3/L1/L2", {0.52, 0.81, 0.68, 0.89, 0.40, 0.58, 0.70, 0.78, 0.82, 0.66},  12},
      {"H07", "Sanfen Sunyi 12-Lu (Pythagorean)",      "Tuning",      "L4/L1",    {0.70, 0.85, 0.15, 0.14, 0.99, 0.62, 0.88, 0.72, 0.42, 0.92}, 531},
      {"H08", "al-Umawi 17-Step Maqam Lattice",        "Tuning",      "L4/L2",    {0.64, 0.76, 0.40, 0.38, 0.94, 0.70, 0.86, 0.75, 0.64, 0.96},  17},
  };
}

inline Json handle_tonnetz(const Json& req) {
  const int root_pc = req.has("root_pc") ? static_cast<int>(req["root_pc"].as_number()) : 0;
  const std::string mode_s = req.has("mode") ? req["mode"].as_string() : "major";
  const mh::TriadMode mode = (mode_s == "minor" || mode_s == "min") ? mh::TriadMode::Minor : mh::TriadMode::Major;
  const std::string word = req.has("word") ? req["word"].as_string() : "PLPLPL";
  const std::string sys = req.has("system") ? req["system"].as_string() : "equal-12";
  const double ref_hz = req.has("ref_hz") ? req["ref_hz"].as_number() : 261.6255653;

  const mh::Triad start{root_pc, mode};
  const auto rep = mh::tonnetz_holonomy(start, word);
  const auto top = mh::tonnetz_topology();
  const auto tun = science::sounding::system(sys);

  auto pc_to_tuning_hz = [&](int pc) -> double {
    if (tun.size() == 12) {
      return ref_hz * mp::ratio_from_cents(tun.degrees[static_cast<std::size_t>((pc % 12 + 12) % 12)].cents);
    }
    // Nearest degree by 12-TET target cents for non-12-tone systems (e.g., 19-EDO, 31-EDO, al-Urmawi 17)
    const double target = 100.0 * static_cast<double>((pc % 12 + 12) % 12);
    double best_c = tun.degrees[0].cents;
    double best_d = 1e9;
    for (const auto& deg : tun.degrees) {
      double d = std::fabs(deg.cents - target);
      if (d > 600.0) d = 1200.0 - d;
      if (d < best_d) { best_d = d; best_c = deg.cents; }
    }
    return ref_hz * mp::ratio_from_cents(best_c);
  };

  Json path_arr = Json::array();
  for (std::size_t idx = 0; idx < rep.path.size(); ++idx) {
    const auto& lt = rep.path[idx];
    const auto pcs = lt.triad.pitch_classes();
    const auto coords = lt.tone_coords();

    // Compute exact lifted 5-limit frequencies anchored in a comfortable listening octave [ref_hz, 2*ref_hz)
    // while preserving the cumulative comma drift of the root!
    std::vector<double> ji_hz;
    std::vector<double> tun_hz;
    std::vector<mh::SpectralTone> ji_tones, tun_tones;
    const double drift_factor = mp::ratio_from_cents(lt.root.signed_comma_cents());
    for (std::size_t j = 0; j < 3; ++j) {
      // Exact frequency from universal cover coordinate, folded near ref_hz preserving cumulative comma drift:
      const double f_ji = ref_hz * mp::ratio_from_cents(
          std::fmod(std::fmod(coords[j].cents(), 1200.0) + 1200.0, 1200.0));
      const double f_t = pc_to_tuning_hz(pcs[j]);
      ji_hz.push_back(f_ji);
      tun_hz.push_back(f_t);
      ji_tones.push_back(mh::harmonic_tone(f_ji, 6, 0.88));
      tun_tones.push_back(mh::harmonic_tone(f_t, 6, 0.88));
    }

    Json step_obj = Json::object({
        {"step", static_cast<double>(idx)},
        {"name", lt.triad.name()},
        {"root_pc", static_cast<double>(lt.triad.root_pc)},
        {"mode", lt.triad.mode == mh::TriadMode::Major ? "major" : "minor"},
        {"pitch_classes", vec_int({pcs[0], pcs[1], pcs[2]})},
        {"root_e2", static_cast<double>(lt.root.e2)},
        {"root_e3", static_cast<double>(lt.root.e3)},
        {"root_e5", static_cast<double>(lt.root.e5)},
        {"signed_drift_cents", lt.root.signed_comma_cents()},
        {"drift_factor", drift_factor},
        {"ji_hz", vec_double(ji_hz)},
        {"tuning_hz", vec_double(tun_hz)},
        {"ji_roughness", mh::chord_roughness(ji_tones, false)},
        {"tuning_roughness", mh::chord_roughness(tun_tones, false)},
    });

    if (idx > 0) {
      const auto vl = mh::optimal_voice_leading(
          mh::triad_cents_12tet(rep.path[idx - 1].triad),
          mh::triad_cents_12tet(lt.triad));
      step_obj.set("vl_l1_cents", vl.l1_cents);
      step_obj.set("vl_l2_cents", vl.l2_cents);
      step_obj.set("vl_shifts_cents", vec_double(vl.shifts_cents));
      step_obj.set("vl_contrary_fraction", vl.contrary_fraction);
    }
    path_arr.push(std::move(step_obj));
  }

  return Json::object({
      {"topology", Json::object({
          {"vertices", static_cast<double>(top.vertices)},
          {"edges", static_cast<double>(top.edges)},
          {"faces", static_cast<double>(top.faces)},
          {"euler_characteristic", static_cast<double>(top.euler_characteristic)},
          {"betti", vec_int({top.betti[0], top.betti[1], top.betti[2]})},
      })},
      {"word", word},
      {"system", sys},
      {"tuning_name", tun.name},
      {"closed_in_12tet", rep.closed_in_12tet},
      {"net_shift", vec_int({static_cast<int>(rep.net_shift.e2), static_cast<int>(rep.net_shift.e3), static_cast<int>(rep.net_shift.e5)})},
      {"comma_ratio", rep.comma_ratio.str()},
      {"comma_name", rep.comma_name},
      {"signed_drift_cents", rep.signed_drift_cents},
      {"holonomy_phase_rad", rep.holonomy_phase_rad},
      {"path", std::move(path_arr)},
  });
}

inline Json handle_roughness(const Json& req) {
  const std::string sys = req.has("system") ? req["system"].as_string() : "meantone-1/4";
  const double ref_hz = req.has("ref_hz") ? req["ref_hz"].as_number() : 261.6255653;
  const std::size_t samples = req.has("samples") ? static_cast<std::size_t>(req["samples"].as_number()) : 241;
  const std::size_t n_partials = req.has("n_partials") ? static_cast<std::size_t>(req["n_partials"].as_number()) : 6;
  const double rolloff = req.has("rolloff") ? req["rolloff"].as_number() : 0.88;

  const auto tun = science::sounding::system(sys);
  const auto prof = mh::tuning_roughness_profile(tun, ref_hz, samples, n_partials, rolloff);

  Json degs = Json::array();
  for (std::size_t i = 0; i < tun.degrees.size(); ++i) {
    const auto& d = tun.degrees[i];
    degs.push(Json::object({
        {"index", static_cast<double>(i)},
        {"name", d.name},
        {"cents", d.cents},
        {"form", d.form},
        {"hz", ref_hz * mp::ratio_from_cents(d.cents)},
        {"roughness", prof.degree_roughness[i]},
    }));
  }

  return Json::object({
      {"system", sys},
      {"tuning_name", prof.tuning_name},
      {"ref_hz", ref_hz},
      {"curve_cents", vec_double(prof.curve_cents)},
      {"curve_roughness", vec_double(prof.curve_roughness)},
      {"degrees", std::move(degs)},
      {"mean_fifth_roughness", prof.mean_fifth_roughness},
      {"mean_major_third_roughness", prof.mean_major_third_roughness},
      {"wolf_roughness", prof.wolf_roughness},
  });
}

inline Json handle_rhythm(const Json& req) {
  std::vector<mr::Cycle> cycles;
  std::vector<mr::Duration> durs;
  if (req.has("cycles") && req["cycles"].is_array() && !req["cycles"].as_array().empty()) {
    for (const auto& item : req["cycles"].as_array()) {
      const std::string name = item.has("name") ? item["name"].as_string() : "";
      if (item.has("pattern") && !item["pattern"].as_string().empty()) {
        cycles.push_back(mr::from_pattern(name.empty() ? "custom" : name, item["pattern"].as_string()));
      } else {
        const std::size_t k = static_cast<std::size_t>(item["k"].as_number());
        const std::size_t n = static_cast<std::size_t>(item["n"].as_number());
        const long long rot = item.has("rotation") ? static_cast<long long>(item["rotation"].as_number()) : 0;
        cycles.push_back(mr::euclidean(k, n, rot, name));
      }
      const long long dn = item.has("duration_num") ? static_cast<long long>(item["duration_num"].as_number()) : 1;
      const long long dd = item.has("duration_den") ? static_cast<long long>(item["duration_den"].as_number()) : 1;
      durs.push_back(mr::Duration(morphe::arithmetic::Integer(dn), morphe::arithmetic::Integer(dd)));
    }
  } else {
    cycles = {mr::bembe_12(), mr::aksak_9()};
    durs = {mr::Duration(1), mr::Duration(1)};
  }

  Json cyc_arr = Json::array();
  for (std::size_t i = 0; i < cycles.size(); ++i) {
    const auto& c = cycles[i];
    const auto iois = mr::inter_onset_intervals(c);
    const auto comp = mr::complement(c);
    const bool comp_euc = mr::same_necklace(comp, mr::euclidean(c.steps() - c.pulse_count(), c.steps()));
    Json bits = Json::array();
    for (bool b : c.onsets) bits.push(b);
    cyc_arr.push(Json::object({
        {"name", c.name},
        {"steps", static_cast<double>(c.steps())},
        {"onsets", static_cast<double>(c.pulse_count())},
        {"pattern", c.pattern_string()},
        {"bits", std::move(bits)},
        {"iois", vec_size(iois)},
        {"chord_distance_sum", mr::chord_distance_sum(c)},
        {"evenness_ratio", mr::evenness_ratio(c)},
        {"ioi_entropy_bits", mr::ioi_entropy(c)},
        {"syncopation_lhl", static_cast<double>(mr::syncopation_lhl(c))},
        {"complement_is_euclidean_necklace", comp_euc},
        {"duration", durs[i].str()},
    }));
  }

  const auto poly = mr::analyze_polyrhythm(cycles, durs);
  Json events_arr = Json::array();
  for (const auto& ev : poly.events) {
    events_arr.push(Json::object({
        {"time_exact", ev.time.str()},
        {"time_float", ev.time.to_double()},
        {"voices", vec_size(ev.voices)},
    }));
  }

  return Json::object({
      {"cycles", std::move(cyc_arr)},
      {"polyrhythm", Json::object({
          {"cycle_duration_exact", poly.cycle_duration.str()},
          {"cycle_duration_float", poly.cycle_duration.to_double()},
          {"total_events", static_cast<double>(poly.total_events)},
          {"coincidence_count", static_cast<double>(poly.coincidence_count)},
          {"coincidence_density", poly.coincidence_density},
          {"events", std::move(events_arr)},
      })},
  });
}

inline Json handle_counterpoint(const Json& req) {
  auto read_int_vec = [](const Json& arr) {
    std::vector<int> out;
    for (const auto& x : arr.as_array()) out.push_back(static_cast<int>(x.as_number()));
    return out;
  };

  std::vector<int> cf = req.has("cantus_firmus") ? read_int_vec(req["cantus_firmus"])
                                                 : std::vector<int>{62, 65, 64, 62, 67, 65, 69, 67, 65, 64, 62};
  std::vector<int> cp = req.has("counterpoint") ? read_int_vec(req["counterpoint"])
                                                : std::vector<int>{69, 69, 67, 69, 71, 72, 72, 71, 74, 73, 74};
  const bool forbid_cross = req.has("forbid_crossing") ? req["forbid_crossing"].as_bool() : true;

  const auto verdict = mc::verify_first_species(cf, cp, forbid_cross);
  Json viols = Json::array();
  for (const auto& v : verdict.violations) {
    viols.push(Json::object({
        {"step", static_cast<double>(v.step)},
        {"message", v.message},
    }));
  }
  Json motions = Json::array();
  for (const auto m : verdict.motions) motions.push(mc::motion_name(m));

  std::vector<std::vector<int>> voices;
  if (req.has("voices") && req["voices"].is_array() && req["voices"].as_array().size() >= 2) {
    for (const auto& v : req["voices"].as_array()) voices.push_back(read_int_vec(v));
  } else {
    voices = {cf, cp};
  }
  const auto braid_rep = mc::extract_voice_braid(voices);
  Json cross_mat = Json::array();
  for (const auto& row : braid_rep.pair_crossings) {
    Json r = Json::array();
    for (long c : row) r.push(static_cast<double>(c));
    cross_mat.push(std::move(r));
  }

  return Json::object({
      {"first_species", Json::object({
          {"strict_valid", verdict.strict_valid},
          {"violations", std::move(viols)},
          {"motions", std::move(motions)},
          {"perfect_count", static_cast<double>(verdict.perfect_count)},
          {"imperfect_count", static_cast<double>(verdict.imperfect_count)},
          {"dissonance_count", static_cast<double>(verdict.dissonance_count)},
          {"contrary_motion_ratio", verdict.contrary_motion_ratio},
          {"stepwise_motion_ratio", verdict.stepwise_motion_ratio},
          {"imperfect_consonance_ratio", verdict.imperfect_consonance_ratio},
      })},
      {"braid", Json::object({
          {"strands", static_cast<double>(braid_rep.braid.strands)},
          {"word", vec_int(braid_rep.braid.word)},
          {"word_str", braid_rep.braid.str()},
          {"reduced_word", vec_int(braid_rep.reduced_word)},
          {"is_trivial", braid_rep.is_trivial},
          {"is_pure", braid_rep.is_pure},
          {"writhe", static_cast<double>(braid_rep.writhe)},
          {"crossing_events", static_cast<double>(braid_rep.crossing_events)},
          {"permutation", vec_size(braid_rep.permutation)},
          {"pair_crossings", std::move(cross_mat)},
      })},
  });
}

inline Json handle_rosetta(const Json& req) {
  auto all_sys = humanities_rosetta_systems();
  const auto sci_sys = kr::build_24_benchmark_systems();
  all_sys.insert(all_sys.end(), sci_sys.begin(), sci_sys.end());

  kr::BenchmarkSystem target = all_sys[0];
  if (req.has("custom_fibers") && req["custom_fibers"].is_array() && req["custom_fibers"].as_array().size() == kr::NUM_FIBERS) {
    target.id = "CUSTOM";
    target.name = req.has("name") ? req["name"].as_string() : "Custom 10-Fiber Structure";
    target.domain = "User";
    target.primary_lang = "MCF-IR";
    for (std::size_t i = 0; i < kr::NUM_FIBERS; ++i) target.fibers[i] = req["custom_fibers"].as_array()[i].as_number();
    target.int_trace = req.has("int_trace") ? static_cast<int64_t>(req["int_trace"].as_number()) : 42;
  } else if (req.has("system_id")) {
    const std::string sid = req["system_id"].as_string();
    for (const auto& s : all_sys) {
      if (s.id == sid) { target = s; break; }
    }
  }

  const int src_i = req.has("src") ? std::clamp(static_cast<int>(req["src"].as_number()), 0, 3) : 0;
  const int dst_i = req.has("dst") ? std::clamp(static_cast<int>(req["dst"].as_number()), 0, 3) : 2;
  const int hub_i = req.has("hub") ? std::clamp(static_cast<int>(req["hub"].as_number()), 0, 3) : 1;

  const kr::Lang Lsrc = static_cast<kr::Lang>(src_i);
  const kr::Lang Ldst = static_cast<kr::Lang>(dst_i);
  const kr::Lang Lhub = static_cast<kr::Lang>(hub_i);

  const auto nat_src = kr::project_native(Lsrc, target.fibers);
  const auto dir_vec = kr::compile_direct(Lsrc, Ldst, target.fibers);
  const auto hub_vec = kr::compile_via_hub(Lsrc, Lhub, Ldst, target.fibers);
  const auto mcf = kr::encode_mcf_ir(target.fibers, target.int_trace);
  const auto mcf_from_src = kr::decode_mcf_ir(Ldst, kr::encode_mcf_ir(nat_src, target.int_trace));
  const auto mcf_full_dst = kr::decode_mcf_ir(Ldst, mcf);

  const double en_src = kr::norm_sq(nat_src);
  const double dir_loss = en_src > 1e-12 ? kr::dist_sq(nat_src, dir_vec) / en_src : 0.0;
  const double hub_loss = en_src > 1e-12 ? kr::dist_sq(nat_src, hub_vec) / en_src : 0.0;
  const double mcf_loss = en_src > 1e-12 ? kr::dist_sq(nat_src, mcf_from_src) / en_src : 0.0;
  const double tot_en = kr::norm_sq(target.fibers);
  const double cocycle = tot_en > 1e-12 ? kr::dist_sq(hub_vec, dir_vec) / tot_en : 0.0;

  Json projs = Json::array();
  for (int i = 0; i < 4; ++i) {
    const auto p = kr::project_native(static_cast<kr::Lang>(i), target.fibers);
    const double keep = tot_en > 1e-12 ? kr::norm_sq(p) / tot_en : 1.0;
    projs.push(Json::object({
        {"lang", kr::lang_code(static_cast<kr::Lang>(i))},
        {"fibers", fiber_json(p)},
        {"retained_energy_share", keep},
    }));
  }

  // Evaluate all 6 architectures over the combined 8-Humanities + 24-Science = 32-system corpus!
  const std::vector<std::string> archs = {
      "Direct_O_C42", "Hub_IR1_Field", "Hub_IR2_Lang", "Hub_IR3_Info", "Hub_IR4_Spec", "Hybrid_MCF_IR"};
  Json arch_arr = Json::array();
  for (const auto& mode : archs) {
    const auto sm = kr::evaluate_architecture(mode, all_sys);
    arch_arr.push(Json::object({
        {"arch_name", sm.arch_name},
        {"compiler_count", static_cast<double>(sm.compiler_count)},
        {"mean_pairwise_fidelity", sm.mean_pairwise_fidelity},
        {"mean_pairwise_loss", sm.mean_pairwise_loss},
        {"mean_non_hub_amplification", sm.mean_non_hub_amplification},
        {"max_non_hub_amplification", sm.max_non_hub_amplification},
        {"mean_round_trip_fidelity", sm.mean_round_trip_fidelity},
        {"mean_triangle_cocycle", sm.mean_triangle_cocycle},
    }));
  }

  return Json::object({
      {"fiber_names", vec_str({"f_grad", "f_hol", "f_ord", "f_syn", "f_pad", "f_deg", "f_fish", "f_dev", "f_mem", "f_mod"})},
      {"system", Json::object({
          {"id", target.id},
          {"name", target.name},
          {"domain", target.domain},
          {"primary_lang", target.primary_lang},
          {"fibers", fiber_json(target.fibers)},
          {"int_trace", static_cast<double>(target.int_trace)},
          {"crt_residues", vec_int({static_cast<int>(mcf.mod2_sig), static_cast<int>(mcf.mod3_sig),
                                    static_cast<int>(mcf.mod5_sig), static_cast<int>(mcf.mod7_sig)})},
      })},
      {"projections", std::move(projs)},
      {"compilation", Json::object({
          {"src", kr::lang_code(Lsrc)},
          {"dst", kr::lang_code(Ldst)},
          {"hub", kr::lang_code(Lhub)},
          {"src_native", fiber_json(nat_src)},
          {"direct_out", fiber_json(dir_vec)},
          {"hub_out", fiber_json(hub_vec)},
          {"mcf_from_src_out", fiber_json(mcf_from_src)},
          {"mcf_full_dst_out", fiber_json(mcf_full_dst)},
          {"direct_fidelity", std::max(0.0, 1.0 - dir_loss)},
          {"hub_fidelity", std::max(0.0, 1.0 - hub_loss)},
          {"mcf_fidelity", std::max(0.0, 1.0 - mcf_loss)},
          {"transit_amplification", std::max(0.0, hub_loss - dir_loss)},
          {"triangle_cocycle", cocycle},
      })},
      {"architectures_32_systems", std::move(arch_arr)},
  });
}

inline Json handle_values(const Json& req) {
  pv::ValueFramework vf;
  if (req.has("arg_names") && req.has("value_names")) {
    for (const auto& x : req["arg_names"].as_array()) vf.arg_names.push_back(x.as_string());
    for (const auto& x : req["value_names"].as_array()) vf.value_names.push_back(x.as_string());
    vf.arg_count = vf.arg_names.size();
    for (const auto& x : req["arg_value"].as_array()) vf.arg_value.push_back(static_cast<std::size_t>(x.as_number()));
    for (const auto& e : req["attacks"].as_array()) {
      vf.attacks.emplace_back(static_cast<std::size_t>(e.as_array()[0].as_number()),
                              static_cast<std::size_t>(e.as_array()[1].as_number()));
    }
  } else {
    // Default rich Aesthetic & Scientific Dispute (5 arguments, 4 values)
    vf.arg_count = 5;
    vf.arg_names = {
        "Pure-5-Limit-Harmony",
        "Equal-Temperament-Modulation",
        "Explicit-Comma-Holonomy",
        "Scalar-Beauty-Metric",
        "Plural-Pareto-Reflective-Judgment"};
    vf.value_names = {"HarmonicPurity", "UniversalModulation", "EpistemicHonesty", "ReflectivePluralism"};
    vf.arg_value = {0, 1, 2, 1, 3};
    vf.attacks = {{0, 1}, {1, 0}, {3, 4}, {4, 3}, {2, 3}};
  }

  std::vector<pv::Audience> auds;
  if (req.has("audiences") && req["audiences"].is_array() && !req["audiences"].as_array().empty()) {
    for (const auto& a : req["audiences"].as_array()) {
      const std::string name = a.has("name") ? a["name"].as_string() : "Audience";
      if (a.has("ranking") && a["ranking"].is_array() && !a["ranking"].as_array().empty()) {
        std::vector<std::size_t> rk;
        for (const auto& v : a["ranking"].as_array()) rk.push_back(static_cast<std::size_t>(v.as_number()));
        auds.push_back(pv::Audience::from_ranking(name, vf.value_names.size(), rk));
      } else {
        pv::Audience aud{name, vf.value_names.size(), {}};
        if (a.has("strict_prefs") && a["strict_prefs"].is_array()) {
          for (const auto& p : a["strict_prefs"].as_array()) {
            aud.strict_prefs.emplace_back(static_cast<std::size_t>(p.as_array()[0].as_number()),
                                          static_cast<std::size_t>(p.as_array()[1].as_number()));
          }
        }
        auds.push_back(std::move(aud));
      }
    }
  } else {
    auds = {
        pv::Audience::from_ranking("Formalist-Pluralist (Honesty > Pluralism > Purity > Modulation)", 4, {2, 3, 0, 1}),
        pv::Audience::from_ranking("Romantic-Consonance (Purity > Pluralism > Honesty > Modulation)", 4, {0, 3, 2, 1}),
        pv::Audience::from_ranking("Universal-Modulator (Modulation > Honesty > Purity > Pluralism)", 4, {1, 2, 0, 3}),
        pv::Audience{"Open-Partial-Pluralist (Honesty > Modulation only)", 4, {{2, 1}}},
    };
  }

  std::vector<pv::AudienceVerdict> verdicts;
  Json aud_arr = Json::array();
  for (const auto& a : auds) {
    const auto v = pv::evaluate_audience(vf, a, true);
    Json pref_sets = Json::array();
    for (const auto& s : v.preferred.sets) pref_sets.push(vec_size(s));
    aud_arr.push(Json::object({
        {"name", v.audience_name},
        {"grounded_in", vec_size(v.grounded.extension)},
        {"preferred_extensions", std::move(pref_sets)},
        {"successful_attacks", static_cast<double>(v.successful_attacks.size())},
        {"blocked_attacks", static_cast<double>(v.blocked_attacks.size())},
    }));
    verdicts.push_back(v);
  }

  Json jacc_mat = Json::array();
  for (std::size_t i = 0; i < verdicts.size(); ++i) {
    Json row = Json::array();
    for (std::size_t j = 0; j < verdicts.size(); ++j) row.push(pv::audience_jaccard(verdicts[i], verdicts[j]));
    jacc_mat.push(std::move(row));
  }

  Json out = Json::object({
      {"arg_names", vec_str(vf.arg_names)},
      {"value_names", vec_str(vf.value_names)},
      {"arg_value", vec_size(vf.arg_value)},
      {"audiences", std::move(aud_arr)},
      {"jaccard_matrix", std::move(jacc_mat)},
  });
  if (vf.value_names.size() <= 6) {
    const auto univ = pv::analyze_all_audiences(vf);
    out.set("universal", Json::object({
        {"total_linear_audiences", static_cast<double>(univ.total_linear_audiences)},
        {"objectively_acceptable", vec_size(univ.objectively_acceptable)},
        {"subjectively_acceptable", vec_size(univ.subjectively_acceptable)},
        {"acceptance_fraction", vec_double(univ.acceptance_fraction)},
    }));
  }
  return out;
}

inline Json hodge_json(const pa::HodgeJudgment& h) {
  Json cyc = Json::array();
  const std::size_t lim = std::min<std::size_t>(h.top_cycles.size(), 10);
  for (std::size_t i = 0; i < lim; ++i) {
    cyc.push(Json::object({
        {"i", static_cast<double>(h.top_cycles[i].i)},
        {"j", static_cast<double>(h.top_cycles[i].j)},
        {"k", static_cast<double>(h.top_cycles[i].k)},
        {"curl", h.top_cycles[i].curl},
    }));
  }
  return Json::object({
      {"potential", vec_double(h.potential)},
      {"total_energy", h.total_energy},
      {"gradient_energy", h.gradient_energy},
      {"curl_energy", h.curl_energy},
      {"transitivity_ratio", h.transitivity_ratio},
      {"curl_ratio", h.curl_ratio},
      {"orthogonality_residual", h.orthogonality_residual},
      {"top_cycles", std::move(cyc)},
  });
}

inline Json handle_aesthetics(const Json& req) {
  auto read_mat = [](const Json& m) {
    pa::Matrix out;
    for (const auto& row : m.as_array()) {
      std::vector<double> r;
      for (const auto& v : row.as_array()) r.push_back(v.as_number());
      out.push_back(std::move(r));
    }
    return out;
  };

  std::vector<pa::AestheticWork> works;
  if (req.has("works") && req["works"].is_array() && !req["works"].as_array().empty()) {
    for (const auto& w : req["works"].as_array()) {
      pa::AestheticWork aw;
      aw.id = w.has("id") ? w["id"].as_string() : "w";
      aw.title = w.has("title") ? w["title"].as_string() : aw.id;
      for (const auto& x : w["registers"].as_array()) aw.registers.push_back(x.as_number());
      aw.provenance_grade = (w.has("grade") && !w["grade"].as_string().empty()) ? w["grade"].as_string()[0] : 'A';
      aw.human_endorsed = w.has("human_endorsed") ? w["human_endorsed"].as_bool() : (aw.provenance_grade == 'A');
      works.push_back(std::move(aw));
    }
  }

  Json out = Json::object();
  if (!works.empty()) {
    const auto p = pa::pareto_analysis(works);
    Json dom_edges = Json::array();
    for (const auto& [a, b] : p.dominance_edges) dom_edges.push(vec_size({a, b}));
    Json incomp = Json::array();
    for (const auto& [a, b] : p.incomparable_pairs) incomp.push(vec_size({a, b}));
    out.set("pareto", Json::object({
        {"frontier", vec_size(p.frontier)},
        {"dominated", vec_size(p.dominated)},
        {"dominance_edges", std::move(dom_edges)},
        {"incomparable_pairs", std::move(incomp)},
        {"incomparability_rate", p.incomparability_rate},
    }));
  }

  if (req.has("judge_a")) {
    const auto Ya = read_mat(req["judge_a"]);
    if (req.has("judge_b")) {
      const auto Yb = read_mat(req["judge_b"]);
      const auto al = pa::compare_judgments(Ya, Yb, works);
      out.set("judge_a", hodge_json(al.judge_a));
      out.set("judge_b", hodge_json(al.judge_b));
      out.set("alignment", Json::object({
          {"total_cosine", al.total_cosine},
          {"gradient_cosine", al.gradient_cosine},
          {"curl_cosine", al.curl_cosine},
          {"kendall_tau", al.kendall_tau},
          {"orthogonal_inner_product_error", al.orthogonal_inner_product_error},
          {"criticality_asymmetry", al.criticality_asymmetry},
          {"debt_of_generativity_share", al.debt_of_generativity_share},
      }));
    } else {
      out.set("judge_a", hodge_json(pa::hodge_decompose_judgment(Ya)));
    }
  }

  if (req.has("quotient_tower")) {
    const auto& qt = req["quotient_tower"];
    auto read_iv = [](const Json& arr) {
      std::vector<int> v;
      for (const auto& x : arr.as_array()) v.push_back(static_cast<int>(x.as_number()));
      return v;
    };
    const auto rep = pa::quotient_tower_residue(read_iv(qt["q1"]), read_iv(qt["q2"]), read_iv(qt["q3"]));
    out.set("quotient_tower", Json::object({
        {"state_count", static_cast<double>(rep.state_count)},
        {"classes_q1", static_cast<double>(rep.classes_q1)},
        {"classes_q2", static_cast<double>(rep.classes_q2)},
        {"classes_q3", static_cast<double>(rep.classes_q3)},
        {"residue_h1_bits", rep.residue_h1_bits},
        {"residue_h2_bits", rep.residue_h2_bits},
        {"residue_h3_bits", rep.residue_h3_bits},
        {"blindness_rate_q1", rep.blindness_rate_q1},
        {"blindness_rate_q2", rep.blindness_rate_q2},
        {"blindness_rate_q3", rep.blindness_rate_q3},
        {"strictly_increasing_residue", rep.strictly_increasing_residue},
    }));
  }

  return out;
}

inline Json handle_catalog() {
  Json rosetta_list = Json::array();
  auto all_sys = humanities_rosetta_systems();
  const auto sci_sys = kr::build_24_benchmark_systems();
  all_sys.insert(all_sys.end(), sci_sys.begin(), sci_sys.end());
  for (const auto& s : all_sys) {
    rosetta_list.push(Json::object({
        {"id", s.id}, {"name", s.name}, {"domain", s.domain}, {"primary_lang", s.primary_lang},
        {"fibers", fiber_json(s.fibers)}, {"int_trace", static_cast<double>(s.int_trace)},
    }));
  }
  return Json::object({
      {"tuning_systems", vec_str(science::sounding::systems())},
      {"rosetta_systems", std::move(rosetta_list)},
  });
}

inline Json answer(const Json& request) {
  const std::string op = request["op"].as_string();
  if (op == "tonnetz") return handle_tonnetz(request);
  if (op == "roughness") return handle_roughness(request);
  if (op == "rhythm") return handle_rhythm(request);
  if (op == "counterpoint") return handle_counterpoint(request);
  if (op == "rosetta") return handle_rosetta(request);
  if (op == "values") return handle_values(request);
  if (op == "aesthetics") return handle_aesthetics(request);
  if (op == "catalog") return handle_catalog();
  if (op == "tuning" || op == "compare" || op == "systems") return science::sounding::answer(request);
  throw std::invalid_argument("science::aesthesis: unknown operation '" + op + "'");
}

}  // namespace science::aesthesis
