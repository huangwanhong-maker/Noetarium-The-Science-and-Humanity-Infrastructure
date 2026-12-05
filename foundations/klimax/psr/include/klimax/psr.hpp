// Backward-compatible forwarding header for klimax::psr (ADR 0198).
//
// Canonical phase-space reconstruction and empirical dynamic modelling now live
// in foundations/kinesis/reconstruction (kinesis::reconstruction, ADR 0213) so
// that delay embeddings, KdTree neighbour search, seasonal/IAAFT surrogates,
// CCM, S-map Jacobian fields, and Hsieh pooling have a single authoritative
// owner across the entire infrastructure.

#pragma once

#include <kinesis/reconstruction/reconstruction.hpp>
#include <klimax/cycles.hpp>

namespace klimax::psr {

using namespace kinesis::reconstruction;
using klimax::cycles::SplitMix64;
using klimax::cycles::Xoshiro256StarStar;

}  // namespace klimax::psr
