// Materials and anchors (ADR 0215): what an item of a corpus is kept in, and where in it the item is.
//
// A MATERIAL is a holding of any medium (a recording, a film, a photograph, a text, an RDF document), held by its SHA-256 (archeion's,
// FIPS 180-4) with its media type, its rights and how it was made, and its technical descriptor: an audio file's rate, channels and
// frames; an image's width and height; a film's width, height and duration; a text's characters; an RDF document's triples. The
// descriptor is read from the bytes where the format allows it (WAV after Microsoft's RIFF, PNG after ISO/IEC 15948, JPEG after
// ISO/IEC 10918-1's frame header, MP4 after ISO/IEC 14496-12's movie and track headers, UTF-8 after RFC 3629, Turtle and N-Triples
// read by symploke), and is otherwise declared; what is read is compared with what is declared.
//
// An ANCHOR places an item in a material by a selector, after W3C's Web Annotation Data Model (2017, §4.2) and Media Fragments URI 1.0
// (2012): the whole; a span of time t = [t0, t1) in seconds; a region xywh in pixels; a span of a region (a film's); a range of
// characters [begin, end) counted in Unicode code points, with the quote it must spell (TextQuoteSelector and
// TextPositionSelector together; the fragment written after RFC 5147, char=begin,end); or a node of an RDF document, by its IRI.
// An anchor is verified against its material: a span within the duration, a region within the frame, a quote that spells the text
// at its range, a node that the document names. A verified anchor says only that the item is there; what the item is, is the
// corpus's.
//
// *Remark.* These are general to archives and belong in archeion (its `holdings`); they are here because another session was
// working in archeion when they were written (ADR 0215), and are to be moved there with their checks.

#pragma once

#include <linguistics/core/core.hpp>

#include <archeion/fixity/sha256.hpp>
#include <symploke/syntax/syntax.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

namespace linguistics::materials {

enum class Medium { audio, video, image, text, rdf, other };

inline const char* medium_name(Medium m) {
  switch (m) {
    case Medium::audio: return "audio";
    case Medium::video: return "video";
    case Medium::image: return "image";
    case Medium::text: return "text";
    case Medium::rdf: return "rdf";
    case Medium::other: return "other";
  }
  return "other";
}

inline Medium medium_of(const std::string& name) {
  if (name == "audio") return Medium::audio;
  if (name == "video") return Medium::video;
  if (name == "image") return Medium::image;
  if (name == "text") return Medium::text;
  if (name == "rdf") return Medium::rdf;
  return Medium::other;
}

// The medium a media type names (RFC 6838's top-level types; RDF's registered types).
inline Medium medium_of_type(const std::string& type) {
  if (type == "text/turtle" || type == "application/n-triples" || type == "application/ld+json" || type == "application/rdf+xml") return Medium::rdf;
  if (type.rfind("audio/", 0) == 0) return Medium::audio;
  if (type.rfind("video/", 0) == 0) return Medium::video;
  if (type.rfind("image/", 0) == 0) return Medium::image;
  if (type.rfind("text/", 0) == 0) return Medium::text;
  return Medium::other;
}

struct Descriptor {
  Medium medium = Medium::other;
  std::uint64_t bytes = 0;
  double sample_rate = 0;   // audio, Hz
  int channels = 0;         // audio
  int bits = 0;             // audio, bits per sample
  std::uint64_t frames = 0; // audio: samples per channel
  int width = 0, height = 0;  // image, video, pixels
  double duration_s = 0;      // video (and audio, from its frames)
  double frame_rate = 0;      // video, declared
  std::uint64_t characters = 0;  // text: Unicode code points
  std::uint64_t triples = 0;     // rdf
  std::string format;            // what was read: wav, png, jpeg, mp4, utf-8, turtle, n-triples; empty when declared
  double duration() const { return medium == Medium::audio && sample_rate > 0 ? static_cast<double>(frames) / sample_rate : duration_s; }
};

struct Material {
  std::string id, sha256, media_type, title;
  std::string licence, rights;
  std::string made_how;   // recorded, photographed, filmed, written, generated, derived, transcribed, scanned
  std::string made_by, made_when, derived_from, protocol;
  Descriptor descriptor;  // as declared (or as read and kept)
};

enum class SelectorKind { whole, time, region, time_region, text, node };

inline const char* selector_name(SelectorKind k) {
  switch (k) {
    case SelectorKind::whole: return "whole";
    case SelectorKind::time: return "time";
    case SelectorKind::region: return "region";
    case SelectorKind::time_region: return "time and region";
    case SelectorKind::text: return "text";
    case SelectorKind::node: return "node";
  }
  return "whole";
}

struct Selector {
  SelectorKind kind = SelectorKind::whole;
  double t0 = 0, t1 = 0;                 // seconds
  double x = 0, y = 0, w = 0, h = 0;     // pixels
  std::uint64_t begin = 0, end = 0;      // code points
  std::string exact, prefix, suffix;     // the quote, and optionally what stands just before and after it
  std::string node;                      // an IRI
};

struct Anchor {
  std::string material;
  Selector selector;
};

// ---- UTF-8 ------------------------------------------------------------------------------------------------------------------------

// The code points of UTF-8 text (RFC 3629), or nothing when it is not UTF-8 (overlong forms, surrogates and values past U+10FFFF
// refused); `at` gets the offset of the first fault.
inline std::optional<std::vector<std::uint32_t>> code_points(std::string_view s, std::size_t* at = nullptr) {
  std::vector<std::uint32_t> out;
  out.reserve(s.size());
  std::size_t i = 0;
  while (i < s.size()) {
    const auto b0 = static_cast<unsigned char>(s[i]);
    std::uint32_t cp = 0;
    std::size_t n = 0;
    if (b0 < 0x80) { cp = b0; n = 1; }
    else if ((b0 & 0xE0) == 0xC0) { cp = b0 & 0x1F; n = 2; }
    else if ((b0 & 0xF0) == 0xE0) { cp = b0 & 0x0F; n = 3; }
    else if ((b0 & 0xF8) == 0xF0) { cp = b0 & 0x07; n = 4; }
    else { if (at) *at = i; return std::nullopt; }
    if (i + n > s.size()) { if (at) *at = i; return std::nullopt; }
    for (std::size_t k = 1; k < n; k++) {
      const auto b = static_cast<unsigned char>(s[i + k]);
      if ((b & 0xC0) != 0x80) { if (at) *at = i; return std::nullopt; }
      cp = (cp << 6) | (b & 0x3F);
    }
    const bool overlong = (n == 2 && cp < 0x80) || (n == 3 && cp < 0x800) || (n == 4 && cp < 0x10000);
    if (overlong || (cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) { if (at) *at = i; return std::nullopt; }
    out.push_back(cp);
    i += n;
  }
  return out;
}

inline void append_utf8(std::string& out, std::uint32_t cp) {
  if (cp < 0x80) {
    out += static_cast<char>(cp);
  } else if (cp < 0x800) {
    out += static_cast<char>(0xC0 | (cp >> 6));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (cp >> 18));
    out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  }
}

// The code points [begin, end) of UTF-8 text, written as UTF-8.
inline std::string slice(const std::vector<std::uint32_t>& cps, std::uint64_t begin, std::uint64_t end) {
  std::string out;
  for (std::uint64_t i = begin; i < end && i < cps.size(); i++) append_utf8(out, cps[i]);
  return out;
}

inline std::uint64_t length(std::string_view text) {
  const auto cps = code_points(text);
  return cps ? cps->size() : 0;
}

// ---- descriptors read from bytes --------------------------------------------------------------------------------------------------

namespace detail {
inline std::uint32_t le32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<std::uint32_t>(p[3]) << 24); }
inline std::uint16_t le16(const unsigned char* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
inline std::uint32_t be32(const unsigned char* p) { return (static_cast<std::uint32_t>(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }
inline std::uint16_t be16(const unsigned char* p) { return static_cast<std::uint16_t>((p[0] << 8) | p[1]); }
inline std::uint64_t be64(const unsigned char* p) { return (static_cast<std::uint64_t>(be32(p)) << 32) | be32(p + 4); }

inline bool wav(std::string_view b, Descriptor& d) {
  const auto* p = reinterpret_cast<const unsigned char*>(b.data());
  if (b.size() < 12 || b.substr(0, 4) != "RIFF" || b.substr(8, 4) != "WAVE") return false;
  std::size_t at = 12;
  bool fmt = false;
  int align = 0;
  while (at + 8 <= b.size()) {
    const std::string_view id = b.substr(at, 4);
    const std::uint32_t size = le32(p + at + 4);
    const std::size_t body = at + 8;
    if (id == "fmt " && body + 16 <= b.size()) {
      d.channels = le16(p + body + 2);
      d.sample_rate = le32(p + body + 4);
      align = le16(p + body + 12);
      d.bits = le16(p + body + 14);
      fmt = true;
    } else if (id == "data" && fmt && align > 0) {
      const std::uint64_t n = std::min<std::uint64_t>(size, b.size() - body);
      d.frames = n / static_cast<std::uint64_t>(align);
      d.medium = Medium::audio;
      d.format = "wav";
      d.duration_s = d.sample_rate > 0 ? static_cast<double>(d.frames) / d.sample_rate : 0;
      return true;
    }
    at = body + size + (size & 1);
  }
  return false;
}

inline bool png(std::string_view b, Descriptor& d) {
  static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  const auto* p = reinterpret_cast<const unsigned char*>(b.data());
  if (b.size() < 24 || !std::equal(sig, sig + 8, p) || b.substr(12, 4) != "IHDR") return false;
  d.width = static_cast<int>(be32(p + 16));
  d.height = static_cast<int>(be32(p + 20));
  d.medium = Medium::image;
  d.format = "png";
  return true;
}

inline bool jpeg(std::string_view b, Descriptor& d) {
  const auto* p = reinterpret_cast<const unsigned char*>(b.data());
  if (b.size() < 4 || p[0] != 0xFF || p[1] != 0xD8) return false;
  std::size_t at = 2;
  while (at + 4 <= b.size()) {
    if (p[at] != 0xFF) return false;
    const unsigned char m = p[at + 1];
    if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) { at += 2; continue; }
    const std::size_t len = be16(p + at + 2);
    const bool sof = (m >= 0xC0 && m <= 0xCF) && m != 0xC4 && m != 0xC8 && m != 0xCC;
    if (sof && at + 9 <= b.size()) {
      d.height = be16(p + at + 5);
      d.width = be16(p + at + 7);
      d.medium = Medium::image;
      d.format = "jpeg";
      return true;
    }
    at += 2 + len;
  }
  return false;
}

// MP4 (ISO/IEC 14496-12): the movie header's duration and the first track header of a nonzero size.
inline bool mp4_boxes(const unsigned char* p, std::size_t from, std::size_t to, Descriptor& d, int depth) {
  std::size_t at = from;
  bool any = false;
  while (at + 8 <= to) {
    std::uint64_t size = be32(p + at);
    const std::string type(reinterpret_cast<const char*>(p + at + 4), 4);
    std::size_t head = 8;
    if (size == 1 && at + 16 <= to) { size = be64(p + at + 8); head = 16; }
    if (size == 0) size = to - at;
    if (size < head || at + size > to) break;
    const std::size_t body = at + head;
    if (type == "moov" || type == "trak") any = mp4_boxes(p, body, at + size, d, depth + 1) || any;
    else if (type == "mvhd" && body + 32 <= at + size) {
      const int version = p[body];
      const std::uint32_t scale = version == 1 ? be32(p + body + 20) : be32(p + body + 12);
      const std::uint64_t dur = version == 1 ? be64(p + body + 24) : be32(p + body + 16);
      if (scale) d.duration_s = static_cast<double>(dur) / scale;
      any = true;
    } else if (type == "tkhd" && d.width == 0) {
      const int version = p[body];
      const std::size_t wh = body + (version == 1 ? 88 : 76);
      if (wh + 8 <= at + size) {
        const int w = static_cast<int>(be32(p + wh) >> 16), h = static_cast<int>(be32(p + wh + 4) >> 16);
        if (w > 0 && h > 0) { d.width = w; d.height = h; }
      }
    }
    at += size;
  }
  return any;
}

inline bool mp4(std::string_view b, Descriptor& d) {
  if (b.size() < 12 || b.substr(4, 4) != "ftyp") return false;
  Descriptor t = d;
  if (!mp4_boxes(reinterpret_cast<const unsigned char*>(b.data()), 0, b.size(), t, 0)) return false;
  d = t;
  d.medium = Medium::video;
  d.format = "mp4";
  return true;
}
}  // namespace detail

// What can be read of a holding's bytes, given its media type: a descriptor whose `format` is empty when nothing could be read.
inline Descriptor describe(std::string_view bytes, const std::string& media_type) {
  Descriptor d;
  d.bytes = bytes.size();
  d.medium = medium_of_type(media_type);
  if (detail::wav(bytes, d) || detail::png(bytes, d) || detail::jpeg(bytes, d) || detail::mp4(bytes, d)) return d;
  if (d.medium == Medium::text || d.medium == Medium::rdf) {
    const auto cps = code_points(bytes);
    if (!cps) return d;
    d.characters = cps->size();
    d.format = "utf-8";
    if (d.medium == Medium::rdf && (media_type == "text/turtle" || media_type == "application/n-triples")) {
      try {
        const auto doc = media_type == "text/turtle" ? symploke::syntax::read_turtle(std::string(bytes)) : symploke::syntax::read_ntriples(std::string(bytes));
        d.triples = doc.quads.size();
        d.format = media_type == "text/turtle" ? "turtle" : "n-triples";
      } catch (const std::exception&) {
        d.format = "utf-8";
      }
    }
  }
  return d;
}

// ---- fixity and descriptors compared --------------------------------------------------------------------------------------------

inline bool well_formed_digest(const std::string& h) {
  return h.size() == 64 && std::all_of(h.begin(), h.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// Every way a material's bytes disagree with what is declared of it: its digest (fixity), its size, and each field of its descriptor
// that could be read (a declared field left at zero is taken as unstated). Empty when they agree.
inline std::vector<Fault> inspect(const Material& m, std::string_view bytes) {
  std::vector<Fault> out;
  const std::string where = "material " + m.id;
  const std::string digest = archeion::fixity::sha256_hex(bytes);
  if (digest != m.sha256) out.push_back({where, "its bytes digest to " + digest.substr(0, 12) + "…, not the " + m.sha256.substr(0, 12) + "… declared: it is not the holding described"});
  const Descriptor r = describe(bytes, m.media_type), &d = m.descriptor;
  if (d.bytes && d.bytes != r.bytes) out.push_back({where, "it has " + std::to_string(r.bytes) + " bytes, not " + std::to_string(d.bytes)});
  if (r.format.empty()) return out;
  const auto differ = [&](const char* what, double declared, double read, double tolerance = 0) {
    if (declared != 0 && std::fabs(declared - read) > tolerance) {
      char buf[160];
      std::snprintf(buf, sizeof buf, "its %s reads %.6g from its bytes, not the %.6g declared", what, read, declared);
      out.push_back({where, buf});
    }
  };
  differ("sample rate", d.sample_rate, r.sample_rate);
  differ("channels", d.channels, r.channels);
  differ("frames", static_cast<double>(d.frames), static_cast<double>(r.frames));
  differ("width", d.width, r.width);
  differ("height", d.height, r.height);
  differ("duration", d.duration_s, r.duration(), 0.05);
  differ("characters", static_cast<double>(d.characters), static_cast<double>(r.characters));
  if (d.medium != Medium::other && r.medium != Medium::other && d.medium != r.medium)
    out.push_back({where, std::string("its bytes are ") + medium_name(r.medium) + ", not the " + medium_name(d.medium) + " declared"});
  return out;
}

// The descriptor to verify anchors against: what the bytes give where they were read, else what is declared.
inline Descriptor effective(const Material& m, std::string_view bytes) {
  if (bytes.empty()) return m.descriptor;
  Descriptor r = describe(bytes, m.media_type);
  if (r.format.empty()) return m.descriptor;
  if (r.frame_rate == 0) r.frame_rate = m.descriptor.frame_rate;
  if (r.medium == Medium::video && r.duration_s == 0) r.duration_s = m.descriptor.duration_s;
  return r;
}

// ---- Media Fragments ---------------------------------------------------------------------------------------------------------------

namespace detail {
inline std::string number(double v) {
  char buf[48];
  std::snprintf(buf, sizeof buf, "%.6g", v);
  return buf;
}
}  // namespace detail

// The fragment that names a selector (without '#'): t=t0,t1; xywh=pixel:x,y,w,h; both joined by '&'; char=begin,end (RFC 5147);
// a node is named by its IRI; the whole by nothing.
inline std::string fragment(const Selector& s) {
  using detail::number;
  switch (s.kind) {
    case SelectorKind::whole: return "";
    case SelectorKind::time: return "t=" + number(s.t0) + "," + number(s.t1);
    case SelectorKind::region: return "xywh=pixel:" + number(s.x) + "," + number(s.y) + "," + number(s.w) + "," + number(s.h);
    case SelectorKind::time_region: return "t=" + number(s.t0) + "," + number(s.t1) + "&xywh=pixel:" + number(s.x) + "," + number(s.y) + "," + number(s.w) + "," + number(s.h);
    case SelectorKind::text: return "char=" + std::to_string(s.begin) + "," + std::to_string(s.end);
    case SelectorKind::node: return s.node;
  }
  return "";
}

// Reads a fragment back (the forms written above; t=npt:… and a bare xywh= without "pixel:" are read too). Nothing when it does not read.
inline std::optional<Selector> parse_fragment(std::string f) {
  if (!f.empty() && f[0] == '#') f.erase(0, 1);
  Selector s;
  if (f.empty()) return s;
  bool time = false, region = false;
  std::size_t at = 0;
  while (at <= f.size()) {
    const auto amp = f.find('&', at);
    const std::string part = f.substr(at, amp == std::string::npos ? std::string::npos : amp - at);
    double a = 0, b = 0, c = 0, d = 0;
    if (part.rfind("t=", 0) == 0) {
      std::string v = part.substr(2);
      if (v.rfind("npt:", 0) == 0) v.erase(0, 4);
      if (std::sscanf(v.c_str(), "%lf,%lf", &a, &b) != 2) return std::nullopt;
      s.t0 = a; s.t1 = b; time = true;
    } else if (part.rfind("xywh=", 0) == 0) {
      std::string v = part.substr(5);
      if (v.rfind("pixel:", 0) == 0) v.erase(0, 6);
      if (std::sscanf(v.c_str(), "%lf,%lf,%lf,%lf", &a, &b, &c, &d) != 4) return std::nullopt;
      s.x = a; s.y = b; s.w = c; s.h = d; region = true;
    } else if (part.rfind("char=", 0) == 0) {
      unsigned long long x = 0, y = 0;
      if (std::sscanf(part.c_str() + 5, "%llu,%llu", &x, &y) != 2) return std::nullopt;
      s.kind = SelectorKind::text;
      s.begin = x; s.end = y;
      return s;
    } else if (part.find(':') != std::string::npos && amp == std::string::npos && !time && !region) {
      s.kind = SelectorKind::node;
      s.node = part;
      return s;
    } else {
      return std::nullopt;
    }
    if (amp == std::string::npos) break;
    at = amp + 1;
  }
  s.kind = time && region ? SelectorKind::time_region : time ? SelectorKind::time : SelectorKind::region;
  return s;
}

// ---- anchors verified ----------------------------------------------------------------------------------------------------------------

// Every way an anchor fails its material (empty when it holds). `bytes` may be empty, in which case a quote is held to the declared
// length only and a node cannot be verified (said so).
inline std::vector<Fault> verify(const Anchor& a, const Material& m, std::string_view bytes = {}) {
  std::vector<Fault> out;
  const std::string where = "anchor in " + m.id + (a.selector.kind == SelectorKind::whole ? "" : "#" + fragment(a.selector));
  const Descriptor d = effective(m, bytes);
  const auto& s = a.selector;
  const bool timed = s.kind == SelectorKind::time || s.kind == SelectorKind::time_region;
  const bool framed = s.kind == SelectorKind::region || s.kind == SelectorKind::time_region;
  if (timed) {
    if (d.medium != Medium::audio && d.medium != Medium::video) out.push_back({where, std::string("a span of time needs audio or video, and this is ") + medium_name(d.medium)});
    else {
      const double T = d.duration();
      const double eps = d.sample_rate > 0 ? 0.5 / d.sample_rate : d.frame_rate > 0 ? 0.5 / d.frame_rate : 1e-3;
      if (!(s.t0 >= 0) || !(s.t1 > s.t0)) out.push_back({where, "a span of time runs forward from a time not before 0"});
      else if (T <= 0) out.push_back({where, "the material's duration is unknown: neither read nor declared"});
      else if (s.t1 > T + eps) out.push_back({where, "the span ends at " + detail::number(s.t1) + " s, after the material's " + detail::number(T) + " s"});
    }
  }
  if (framed) {
    if (d.medium != Medium::image && d.medium != Medium::video) out.push_back({where, std::string("a region needs an image or a film, and this is ") + medium_name(d.medium)});
    else if (d.width <= 0 || d.height <= 0) out.push_back({where, "the material's size is unknown: neither read nor declared"});
    else if (!(s.x >= 0 && s.y >= 0 && s.w > 0 && s.h > 0) || s.x + s.w > d.width || s.y + s.h > d.height)
      out.push_back({where, "the region does not lie within the frame of " + std::to_string(d.width) + " × " + std::to_string(d.height) + " pixels"});
  }
  if (s.kind == SelectorKind::text) {
    if (d.medium != Medium::text && d.medium != Medium::rdf) out.push_back({where, std::string("a range of characters needs a text, and this is ") + medium_name(d.medium)});
    else if (!(s.end > s.begin)) out.push_back({where, "a range of characters runs forward"});
    else if (!bytes.empty()) {
      const auto cps = code_points(bytes);
      if (!cps) out.push_back({where, "the material is not UTF-8"});
      else if (s.end > cps->size()) out.push_back({where, "the range ends at " + std::to_string(s.end) + ", after the text's " + std::to_string(cps->size()) + " characters"});
      else {
        const std::string got = slice(*cps, s.begin, s.end);
        if (!s.exact.empty() && got != s.exact) out.push_back({where, "the text at the range reads \"" + got + "\", not the quote \"" + s.exact + "\""});
        if (!s.prefix.empty()) {
          const auto pl = length(s.prefix);
          if (pl > s.begin || slice(*cps, s.begin - pl, s.begin) != s.prefix) out.push_back({where, "the text before the range is not \"" + s.prefix + "\""});
        }
        if (!s.suffix.empty()) {
          const auto sl = length(s.suffix);
          if (s.end + sl > cps->size() || slice(*cps, s.end, s.end + sl) != s.suffix) out.push_back({where, "the text after the range is not \"" + s.suffix + "\""});
        }
      }
    } else if (d.characters && s.end > d.characters) {
      out.push_back({where, "the range ends at " + std::to_string(s.end) + ", after the declared " + std::to_string(d.characters) + " characters"});
    }
  }
  if (s.kind == SelectorKind::node) {
    if (d.medium != Medium::rdf) out.push_back({where, std::string("a node needs an RDF document, and this is ") + medium_name(d.medium)});
    else if (bytes.empty()) out.push_back({where, "a node cannot be verified without the document's bytes"});
    else {
      try {
        const auto doc = m.media_type == "application/n-triples" ? symploke::syntax::read_ntriples(std::string(bytes)) : symploke::syntax::read_turtle(std::string(bytes));
        bool named = false;
        for (const auto& q : doc.quads) named = named || (q.s.is_iri() && q.s.value == s.node) || (q.o.is_iri() && q.o.value == s.node);
        if (!named) out.push_back({where, "the document names no node " + s.node});
      } catch (const std::exception& e) {
        out.push_back({where, std::string("the document does not read: ") + e.what()});
      }
    }
  }
  return out;
}

}  // namespace linguistics::materials
