// Identify a field without prior pixel associations. Triangle ratios seed
// affine hypotheses. The refinement uses a one-to-one minimum-cost assignment.
#pragma once

#include <astronomy/astrometry/imaging.hpp>
#include <calx/optimisation/assignment.hpp>

#include <limits>
#include <map>
#include <set>

namespace astronomy::astrometry {

struct Reference { Direction direction; double sigma = 0; };  // catalogue standard error in radians
struct Identification {
  Plate plate;
  std::vector<std::pair<std::size_t,std::size_t>> pairs;  // detection, reference
  double rms;                                             // 2D tangent error in radians
};
struct AssociationOptions {
  double tolerance;             // acceptance radius in the tangent plane
  double shape_tolerance = 0.03;
  std::size_t minimum = 5;
  std::size_t seed_count = 16;   // first entries in each list, usually the brightest
};

namespace matching_detail {
using Indices = std::array<std::size_t,3>;
struct Triangle { double short_ratio, middle_ratio; Indices vertices; };
inline double cross(Pixel a, Pixel b, Pixel c) {
  return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}
inline double length(Pixel a, Pixel b) { return std::hypot(a.x-b.x,a.y-b.y); }
inline std::vector<Triangle> triangles(std::span<const Pixel> p) {
  std::vector<Triangle> list;
  for (std::size_t i=0;i<p.size();++i) for (std::size_t j=0;j<i;++j) for (std::size_t k=0;k<j;++k) {
    std::array<double,3> side{length(p[i],p[j]),length(p[i],p[k]),length(p[j],p[k])};
    std::sort(side.begin(),side.end());
    if (!(side[0] > 0.1*side[2] && std::abs(cross(p[i],p[j],p[k])) > 0.1*side[2]*side[2])) continue;
    list.push_back({side[0]/side[2],side[1]/side[2],{k,j,i}});
  }
  std::sort(list.begin(),list.end(),[](auto& a,auto& b){return a.short_ratio<b.short_ratio;});
  return list;
}
inline Pixel affine(const std::vector<Pixel>& from, const std::vector<Pixel>& to,
                    Indices f, Indices g, Pixel p) {
  const auto a=from[f[0]], b=from[f[1]], c=from[f[2]], d=to[g[0]], e=to[g[1]], h=to[g[2]];
  const double det=cross(a,b,c), u=cross(a,p,c)/det, v=cross(a,b,p)/det;
  return {d.x+u*(e.x-d.x)+v*(h.x-d.x),d.y+u*(e.y-d.y)+v*(h.y-d.y)};
}
using Links = std::vector<std::pair<std::size_t,std::size_t>>;
inline Links assign(const std::vector<Pixel>& predicted, const std::vector<Pixel>& ref, double tol) {
  // One dummy column per row. Every added association improves the cost
  // more than the maximum possible change in the sum of all inlier errors.
  const double dummy=double(predicted.size())+1;
  calx::linalg::Rectangular costs(predicted.size(),ref.size()+predicted.size());
  std::fill(costs.a.begin(),costs.a.end(),dummy);
  for (std::size_t i=0;i<predicted.size();++i) for (std::size_t j=0;j<ref.size();++j) {
    const double d=length(predicted[i],ref[j])/tol;
    costs(i,j)=d<=1 ? d*d : 2*dummy;
  }
  auto a=calx::optimisation::assignment(costs);
  Links pairs;
  for (std::size_t i=0;i<a.column.size();++i) if (a.column[i]<ref.size()) pairs.emplace_back(i,a.column[i]);
  return pairs;
}
}  // namespace matching_detail

inline Identification identify(Direction centre, std::span<const Detection> detections,
                               std::span<const Reference> catalog, AssociationOptions opt) {
  using namespace matching_detail;
  if (!(opt.minimum >= 4 && opt.seed_count >= 3 && opt.tolerance > 0 && std::isfinite(opt.tolerance) &&
        opt.shape_tolerance > 0 && opt.shape_tolerance < 1))
    throw std::invalid_argument("astrometry: invalid association bounds");
  std::vector<Pixel> observed, ref;
  for (const auto& d: detections) {
    if (!std::isfinite(d.centre.x+d.centre.y) || d.covariance.n<2 || d.covariance.n>d.covariance.a.size()/d.covariance.n ||
        d.covariance.a.size()!=d.covariance.n*d.covariance.n ||
        !(d.covariance(0,0)>0 && d.covariance(1,1)>0 && d.covariance(0,1)==d.covariance(1,0) &&
          std::abs(d.covariance(0,1))<std::sqrt(d.covariance(0,0))*std::sqrt(d.covariance(1,1)) &&
          std::isfinite(d.covariance(0,0)+d.covariance(1,1))))
      throw std::invalid_argument("astrometry: invalid stellar centroid");
    observed.push_back(d.centre);
  }
  for (const auto& r: catalog) {
    if (!(r.sigma>=0 && std::isfinite(r.sigma))) throw std::invalid_argument("astrometry: invalid reference error");
    const auto v=project(centre,r.direction);
    ref.push_back({v.east,v.north});
  }
  const auto a=triangles(std::span(observed).first(std::min(observed.size(),opt.seed_count)));
  const auto b=triangles(std::span(ref).first(std::min(ref.size(),opt.seed_count)));
  std::vector<Pixel> predicted(observed.size());
  std::map<Links, Identification> finalists;
  std::set<Links> tried;
  for (const auto& t:a) {
    auto it=std::lower_bound(b.begin(),b.end(),t.short_ratio-opt.shape_tolerance,
                             [](const Triangle& u,double r){return u.short_ratio<r;});
    for (;it!=b.end() && it->short_ratio<=t.short_ratio+opt.shape_tolerance;++it) {
      if (std::abs(it->middle_ratio-t.middle_ratio)>opt.shape_tolerance) continue;
      auto u=it->vertices;
      do {
        // Test all labellings, including near-isosceles triangles and reflections.
        const auto f=t.vertices;
        const auto ratio=[&](int i,int j){return length(ref[u[i]],ref[u[j]])/length(observed[f[i]],observed[f[j]]);};
        const double scale=ratio(0,1);
        if (std::max(std::abs(ratio(1,2)/scale-1),std::abs(ratio(0,2)/scale-1))>2*opt.shape_tolerance) continue;
        std::size_t count=0;
        for (std::size_t i=0;i<observed.size();++i) {
          predicted[i]=affine(observed,ref,f,u,observed[i]);
          if (std::any_of(ref.begin(),ref.end(),[&](Pixel q){return length(q,predicted[i])<=opt.tolerance;})) ++count;
        }
        if (count<opt.minimum) continue;
        auto links=assign(predicted,ref,opt.tolerance);
        if (links.size()<opt.minimum || !tried.insert(links).second) continue;
        for (int iteration=0;iteration<8 && links.size()>=opt.minimum;++iteration) {
          // Use the RMS scale of the whole matched field. The seed that
          // happened to find a pairing first must not set its uncertainties.
          Pixel mean{}, sky{};
          for (auto [i,j]:links) {
            mean.x+=observed[i].x/links.size(); mean.y+=observed[i].y/links.size();
            sky.x+=ref[j].x/links.size(); sky.y+=ref[j].y/links.size();
          }
          double xy2=0,uv2=0;
          for (auto [i,j]:links) {
            xy2+=std::pow(length(observed[i],mean),2);
            uv2+=std::pow(length(ref[j],sky),2);
          }
          if (!(xy2>0 && uv2>0)) break;
          const double field_scale=std::sqrt(uv2/xy2);
          std::vector<Match> matches;
          for (auto [i,j]:links) {
            const auto& c=detections[i].covariance;
            const double error=field_scale*std::sqrt((c(0,0)+c(1,1))/2);
            matches.push_back({observed[i],catalog[j].direction,std::hypot(error,catalog[j].sigma)});
          }
          std::optional<Plate> candidate;
          try { candidate=fit_plate(centre,matches); }
          catch (const std::domain_error&) { break; }  // a collinear subset need not invalidate the field
          const auto& plate=*candidate;
          for (std::size_t i=0;i<observed.size();++i) {
            const auto p=project(centre,plate.sky(observed[i]));
            predicted[i]={p.east,p.north};
          }
          auto updated=assign(predicted,ref,opt.tolerance);
          if (updated!=links) { links=std::move(updated); continue; }
          double sum=0;
          for (auto [i,j]:links) sum+=std::pow(length(predicted[i],ref[j]),2);
          const double rms=std::sqrt(sum/links.size());
          if (finalists.empty() || links.size()>finalists.begin()->first.size()) finalists.clear();
          if (finalists.empty() || links.size()==finalists.begin()->first.size()) {
            const auto existing=finalists.find(links);
            if (existing==finalists.end() || rms<existing->second.rms)
              finalists.insert_or_assign(links,Identification{std::move(*candidate),links,rms});
          }
          break;
        }
      } while (std::next_permutation(u.begin(),u.end()));
    }
  }
  if (finalists.empty()) throw std::domain_error("astrometry: no consistent plate");
  const auto best=std::min_element(finalists.begin(),finalists.end(),
      [](const auto& x,const auto& y){return x.second.rms<y.second.rms;});
  for (auto it=finalists.begin();it!=finalists.end();++it)
    if (it!=best && it->second.rms<=best->second.rms+0.01*opt.tolerance)
      throw std::domain_error("astrometry: ambiguous catalogue alignment");
  return std::move(best->second);
}
}  // namespace astronomy::astrometry
