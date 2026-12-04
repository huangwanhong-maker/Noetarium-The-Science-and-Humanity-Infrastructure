// Checks of linguistics/materials: descriptors read from bytes made here to known values (a WAV of 22,050 frames at 11,025 Hz, a PNG
// and a JPEG of 640 × 360, an MP4 whose movie lasts 2.5 s with a track of 640 × 360, a Turtle document of three triples, UTF-8 text);
// fixity refused when one byte changes; declared fields compared with those read; UTF-8 refused where it is not; anchors verified
// and refused for every reason named; Media Fragments written and read back.

#include <linguistics/materials/materials.hpp>

#include <calx/verification/check.hpp>

#include <cstdint>
#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::materials;

namespace {

void put32le(std::string& s, std::uint32_t v) { for (int i = 0; i < 4; i++) s += static_cast<char>((v >> (8 * i)) & 0xFF); }
void put16le(std::string& s, std::uint16_t v) { for (int i = 0; i < 2; i++) s += static_cast<char>((v >> (8 * i)) & 0xFF); }
void put32be(std::string& s, std::uint32_t v) { for (int i = 3; i >= 0; i--) s += static_cast<char>((v >> (8 * i)) & 0xFF); }
void put16be(std::string& s, std::uint16_t v) { s += static_cast<char>(v >> 8); s += static_cast<char>(v & 0xFF); }

std::string wav(std::uint32_t rate, std::uint32_t frames) {
  std::string body;
  body += "WAVE";
  body += "fmt ";
  put32le(body, 16);
  put16le(body, 1);     // PCM
  put16le(body, 1);     // mono
  put32le(body, rate);
  put32le(body, rate * 2);
  put16le(body, 2);     // block align
  put16le(body, 16);    // bits
  body += "data";
  put32le(body, frames * 2);
  body += std::string(frames * 2, '\0');
  std::string s = "RIFF";
  put32le(s, static_cast<std::uint32_t>(body.size()));
  return s + body;
}

std::string png(std::uint32_t w, std::uint32_t h) {
  std::string s = "\x89PNG\r\n\x1a\n";
  put32be(s, 13);
  s += "IHDR";
  put32be(s, w);
  put32be(s, h);
  s += std::string("\x08\x06\x00\x00\x00", 5);
  put32be(s, 0);  // a CRC is not read
  return s;
}

std::string jpeg(std::uint16_t w, std::uint16_t h) {
  std::string s = "\xFF\xD8";
  s += "\xFF\xE0";            // APP0
  put16be(s, 16);
  s += std::string(14, '\0');
  s += "\xFF\xC0";            // SOF0
  put16be(s, 11);
  s += '\x08';
  put16be(s, h);
  put16be(s, w);
  s += std::string("\x01\x01\x11\x00", 4);
  s += "\xFF\xD9";
  return s;
}

std::string box(const std::string& type, const std::string& body) {
  std::string s;
  put32be(s, static_cast<std::uint32_t>(8 + body.size()));
  return s + type + body;
}

std::string mp4(std::uint32_t scale, std::uint32_t duration, std::uint32_t w, std::uint32_t h) {
  std::string mvhd(100, '\0');
  mvhd[0] = 0;  // version 0: creation, modification, timescale at 12, duration at 16
  for (int i = 0; i < 4; i++) mvhd[12 + i] = static_cast<char>((scale >> (8 * (3 - i))) & 0xFF), mvhd[16 + i] = static_cast<char>((duration >> (8 * (3 - i))) & 0xFF);
  std::string tkhd(84, '\0');
  const std::uint32_t fw = w << 16, fh = h << 16;
  for (int i = 0; i < 4; i++) tkhd[76 + i] = static_cast<char>((fw >> (8 * (3 - i))) & 0xFF), tkhd[80 + i] = static_cast<char>((fh >> (8 * (3 - i))) & 0xFF);
  return box("ftyp", "isom\x00\x00\x02\x00isom") + box("moov", box("mvhd", mvhd) + box("trak", box("tkhd", tkhd)));
}

Material material(const std::string& id, const std::string& type, const std::string& bytes) {
  Material m;
  m.id = id;
  m.media_type = type;
  m.sha256 = archeion::fixity::sha256_hex(bytes);
  m.descriptor.medium = medium_of_type(type);
  return m;
}

bool says(const std::vector<Fault>& f, const std::string& part) {
  for (const auto& x : f)
    if (x.what.find(part) != std::string::npos) return true;
  return false;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  const std::string a = wav(11025, 22050), p = png(640, 360), j = jpeg(640, 360), v = mp4(1000, 2500, 640, 360);
  const std::string ttl = "@prefix ex: <https://example.org/> .\nex:work ex:title \"Untitled\" ; ex:by ex:maker .\nex:maker ex:name \"A maker\" .\n";
  const std::string text = "Chào. 我爱这件艺术品。 I love this art.";

  // ---- descriptors read from bytes ----
  {
    const Descriptor da = describe(a, "audio/wav");
    s.require("wav: 11,025 Hz, one channel, 16 bits, 22,050 frames", da.format == "wav" && da.sample_rate == 11025 && da.channels == 1 && da.bits == 16 && da.frames == 22050);
    s.check("wav: two seconds long", da.duration() - 2.0, 1e-12, "s");
    const Descriptor dp = describe(p, "image/png"), dj = describe(j, "image/jpeg");
    s.require("png: 640 × 360 from its header", dp.format == "png" && dp.width == 640 && dp.height == 360 && dp.medium == Medium::image);
    s.require("jpeg: 640 × 360 from its frame header", dj.format == "jpeg" && dj.width == 640 && dj.height == 360);
    const Descriptor dv = describe(v, "video/mp4");
    s.require("mp4: a film of 640 × 360", dv.format == "mp4" && dv.width == 640 && dv.height == 360 && dv.medium == Medium::video);
    s.check("mp4: its movie lasts 2,500 units of a thousandth of a second", dv.duration() - 2.5, 1e-12, "s");
    const Descriptor dt = describe(ttl, "text/turtle");
    s.require("turtle: three triples read by symploke", dt.format == "turtle" && dt.triples == 3);
    const Descriptor dx = describe(text, "text/plain");
    s.require("text: code points counted, not bytes", dx.format == "utf-8" && dx.characters == 31 && dx.bytes > 33, std::to_string(dx.characters));
  }

  // ---- fixity and the declared compared with the read ----
  {
    Material m = material("rec-1", "audio/wav", a);
    m.descriptor.sample_rate = 11025;
    m.descriptor.frames = 22050;
    s.require("fixity: the holding as declared", inspect(m, a).empty());
    std::string changed = a;
    changed[100] = '\x01';
    s.require("fixity: one byte changed is another holding", says(inspect(m, changed), "is not the holding described"));
    m.descriptor.sample_rate = 44100;
    s.require("descriptor: a declared rate the bytes contradict", says(inspect(m, a), "sample rate reads 11025"));
    Material img = material("img-1", "image/png", p);
    img.descriptor.medium = Medium::audio;
    s.require("descriptor: a medium the bytes contradict", says(inspect(img, p), "its bytes are image, not the audio declared"));
  }

  // ---- UTF-8 ----
  {
    s.require("utf-8: an overlong '/' refused", !code_points(std::string("\xC0\xAF", 2)).has_value());
    s.require("utf-8: a surrogate refused", !code_points(std::string("\xED\xA0\x80", 3)).has_value());
    std::size_t at = 99;
    s.require("utf-8: a lone continuation byte refused where it stands", !code_points(std::string("ab\x80", 3), &at).has_value() && at == 2);
    const auto cps = code_points(text);
    s.require("utf-8: a slice of Chinese characters spelt back", slice(*cps, 6, 13) == "我爱这件艺术品");
  }

  // ---- anchors ----
  {
    const Material ma = material("rec-1", "audio/wav", a), mp = material("img-1", "image/png", p), mv = material("film-1", "video/mp4", v);
    Material mt = material("text-1", "text/plain", text), mr = material("doc-1", "text/turtle", ttl);
    Selector t; t.kind = SelectorKind::time;
    t.t0 = 0.5; t.t1 = 1.75;
    s.require("anchor: a span within the recording holds", verify({"rec-1", t}, ma, a).empty());
    t.t1 = 2.5;
    s.require("anchor: a span past the end named", says(verify({"rec-1", t}, ma, a), "after the material's 2 s"));
    s.require("anchor: a span of time in a photograph refused", says(verify({"img-1", t}, mp, p), "needs audio or video"));
    Selector r; r.kind = SelectorKind::region;
    r.x = 600; r.y = 300; r.w = 40; r.h = 60;
    s.require("anchor: a region at the corner holds", verify({"img-1", r}, mp, p).empty());
    r.w = 41;
    s.require("anchor: a region one pixel too wide named", says(verify({"img-1", r}, mp, p), "within the frame of 640 × 360"));
    Selector tr; tr.kind = SelectorKind::time_region;
    tr.t0 = 1; tr.t1 = 2; tr.x = 10; tr.y = 10; tr.w = 100; tr.h = 100;
    s.require("anchor: a span of a region of a film holds", verify({"film-1", tr}, mv, v).empty());
    tr.t1 = 3;
    s.require("anchor: and past the film's end named", says(verify({"film-1", tr}, mv, v), "after the material's 2.5 s"));
    Selector q; q.kind = SelectorKind::text;
    q.begin = 6; q.end = 13; q.exact = "我爱这件艺术品"; q.prefix = "Chào. "; q.suffix = "。";
    s.require("anchor: a quote with what stands before and after it holds", verify({"text-1", q}, mt, text).empty());
    q.exact = "我爱这件作品";
    s.require("anchor: a quote the text does not spell named", says(verify({"text-1", q}, mt, text), "not the quote"));
    q.exact = "我爱这件艺术品"; q.prefix = "Hi. ";
    s.require("anchor: a wrong prefix named", says(verify({"text-1", q}, mt, text), "before the range"));
    q.prefix.clear(); q.end = 99;
    s.require("anchor: a range past the text named", says(verify({"text-1", q}, mt, text), "after the text's 31 characters"));
    Selector n; n.kind = SelectorKind::node;
    n.node = "https://example.org/maker";
    s.require("anchor: a node the document names holds", verify({"doc-1", n}, mr, ttl).empty());
    n.node = "https://example.org/nobody";
    s.require("anchor: a node it does not name refused", says(verify({"doc-1", n}, mr, ttl), "names no node"));
    s.require("anchor: a node cannot be verified without the bytes, and says so", says(verify({"doc-1", n}, mr), "without the document's bytes"));
    Material declared = material("film-2", "video/mp4", "");
    declared.descriptor.width = 1920; declared.descriptor.height = 1080; declared.descriptor.duration_s = 10;
    Selector big; big.kind = SelectorKind::time_region;
    big.t0 = 9; big.t1 = 10; big.x = 0; big.y = 0; big.w = 1920; big.h = 1080;
    s.require("anchor: held to a declared descriptor where no bytes are given", verify({"film-2", big}, declared).empty());
  }

  // ---- Media Fragments ----
  {
    Selector t; t.kind = SelectorKind::time_region;
    t.t0 = 1.5; t.t1 = 3.25; t.x = 10; t.y = 20; t.w = 30; t.h = 40;
    s.require("fragment: a span of a region written", fragment(t) == "t=1.5,3.25&xywh=pixel:10,20,30,40", fragment(t));
    const auto back = parse_fragment("#" + fragment(t));
    s.require("fragment: and read back", back && back->kind == SelectorKind::time_region && back->t1 == 3.25 && back->h == 40);
    const auto npt = parse_fragment("t=npt:2,4");
    s.require("fragment: npt read", npt && npt->kind == SelectorKind::time && npt->t0 == 2 && npt->t1 == 4);
    Selector c; c.kind = SelectorKind::text;
    c.begin = 6; c.end = 13;
    const auto cb = parse_fragment(fragment(c));
    s.require("fragment: char= after RFC 5147 written and read", fragment(c) == "char=6,13" && cb && cb->kind == SelectorKind::text && cb->end == 13);
    s.require("fragment: nonsense refused", !parse_fragment("q=1,2").has_value());
  }

  return s.done();
}
