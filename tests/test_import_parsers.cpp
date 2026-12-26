// Import parser tests (2026-12-25): glTF/GLB, PNG header,
// WAV. All bytes program-constructed; no third-party files,
// no downloads. Real-world files NOT verified by this suite.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstring>

#include "weftforge/assets/import_parsers.h"

using namespace wf::assetpipe;

namespace {
void put_u32le(std::vector<std::uint8_t>& v, std::uint32_t x) {
  v.push_back(x & 0xff);
  v.push_back((x >> 8) & 0xff);
  v.push_back((x >> 16) & 0xff);
  v.push_back((x >> 24) & 0xff);
}
void put_u16le(std::vector<std::uint8_t>& v, std::uint16_t x) {
  v.push_back(x & 0xff);
  v.push_back((x >> 8) & 0xff);
}
void put_f32le(std::vector<std::uint8_t>& v, float f) {
  std::uint32_t u;
  std::memcpy(&u, &f, 4);
  put_u32le(v, u);
}
void put_str(std::vector<std::uint8_t>& v, const std::string& s) {
  v.insert(v.end(), s.begin(), s.end());
}

// Quad buffer: positions(48) normals(48) uvs(32) indices u16(12) = 140.
std::vector<std::uint8_t> quad_bin() {
  std::vector<std::uint8_t> b;
  const float pos[4][3] = {{0,0,0},{1,0,0},{1,1,0},{0,1,0}};
  for (auto& p : pos) for (float f : p) put_f32le(b, f);
  for (int i = 0; i < 4; ++i) { put_f32le(b,0); put_f32le(b,0); put_f32le(b,1); }
  const float uv[4][2] = {{0,0},{1,0},{1,1},{0,1}};
  for (auto& t : uv) for (float f : t) put_f32le(b, f);
  const std::uint16_t idx[6] = {0,1,2,0,2,3};
  for (std::uint16_t i : idx) put_u16le(b, i);
  return b;
}
std::string quad_json(const std::string& buffer_decl,
                      const std::string& extra_root = "") {
  return std::string(R"({"asset":{"version":"2.0","generator":"test"},)") +
      extra_root +
      R"("buffers":[)" + buffer_decl + R"(],
      "bufferViews":[
        {"buffer":0,"byteOffset":0,"byteLength":48},
        {"buffer":0,"byteOffset":48,"byteLength":48},
        {"buffer":0,"byteOffset":96,"byteLength":32},
        {"buffer":0,"byteOffset":128,"byteLength":12}],
      "accessors":[
        {"bufferView":0,"componentType":5126,"count":4,"type":"VEC3"},
        {"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"},
        {"bufferView":2,"componentType":5126,"count":4,"type":"VEC2"},
        {"bufferView":3,"componentType":5123,"count":6,"type":"SCALAR"}],
      "materials":[{"name":"m","pbrMetallicRoughness":{
        "baseColorFactor":[0.5,0.25,1,1],"metallicFactor":0.1,
        "roughnessFactor":0.9,"baseColorTexture":{"index":0}}}],
      "images":[{"uri":"tex/quad.png"}],
      "textures":[{"source":0}],
      "meshes":[{"name":"quad","primitives":[{"attributes":{
        "POSITION":0,"NORMAL":1,"TEXCOORD_0":2},"indices":3,"material":0}]}],
      "nodes":[{"name":"root","children":[1],
                 "translation":[1,2,3],"rotation":[0,0,0,1],"scale":[2,2,2]},
                {"name":"leaf","mesh":0}]})";
}
std::vector<std::uint8_t> make_glb(const std::string& json,
                                   const std::vector<std::uint8_t>& bin) {
  std::string j = json;
  while (j.size() % 4) j.push_back(' ');
  std::vector<std::uint8_t> b = bin;
  while (b.size() % 4) b.push_back(0);
  std::vector<std::uint8_t> out;
  put_u32le(out, 0x46546C67u);
  put_u32le(out, 2);
  put_u32le(out, static_cast<std::uint32_t>(12 + 8 + j.size() + 8 + b.size()));
  put_u32le(out, static_cast<std::uint32_t>(j.size()));
  put_u32le(out, 0x4E4F534Au);
  put_str(out, j);
  put_u32le(out, static_cast<std::uint32_t>(b.size()));
  put_u32le(out, 0x004E4942u);
  out.insert(out.end(), b.begin(), b.end());
  return out;
}
std::string b64(const std::vector<std::uint8_t>& data) {
  static const char* t =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string s;
  for (std::size_t i = 0; i < data.size(); i += 3) {
    std::uint32_t v = data[i] << 16;
    int rem = static_cast<int>(data.size() - i);
    if (rem > 1) v |= data[i + 1] << 8;
    if (rem > 2) v |= data[i + 2];
    s.push_back(t[(v >> 18) & 63]);
    s.push_back(t[(v >> 12) & 63]);
    s.push_back(rem > 1 ? t[(v >> 6) & 63] : '=');
    s.push_back(rem > 2 ? t[v & 63] : '=');
  }
  return s;
}
GltfImport parse_str(const std::string& s) {
  return parse_gltf(reinterpret_cast<const std::uint8_t*>(s.data()),
                    s.size(), "test.gltf");
}

// PNG builder.
void png_chunk(std::vector<std::uint8_t>& v, const char* type,
               const std::vector<std::uint8_t>& payload,
               bool corrupt_crc = false) {
  auto be = [&](std::uint32_t x) {
    v.push_back((x >> 24) & 0xff); v.push_back((x >> 16) & 0xff);
    v.push_back((x >> 8) & 0xff); v.push_back(x & 0xff);
  };
  be(static_cast<std::uint32_t>(payload.size()));
  std::size_t crc_start = v.size();
  put_str(v, type);
  v.insert(v.end(), payload.begin(), payload.end());
  std::uint32_t crc = crc32_ieee(v.data() + crc_start, 4 + payload.size());
  be(corrupt_crc ? crc ^ 1 : crc);
}
std::vector<std::uint8_t> make_png(std::uint32_t w, std::uint32_t h,
                                   int depth, int color, bool plte = false,
                                   bool corrupt_ihdr_crc = false,
                                   bool iend = true) {
  std::vector<std::uint8_t> v = {137, 80, 78, 71, 13, 10, 26, 10};
  std::vector<std::uint8_t> ihdr;
  for (int s = 24; s >= 0; s -= 8) ihdr.push_back((w >> s) & 0xff);
  for (int s = 24; s >= 0; s -= 8) ihdr.push_back((h >> s) & 0xff);
  ihdr.insert(ihdr.end(), {static_cast<std::uint8_t>(depth),
                           static_cast<std::uint8_t>(color), 0, 0, 0});
  png_chunk(v, "IHDR", ihdr, corrupt_ihdr_crc);
  if (plte) png_chunk(v, "PLTE", {255, 0, 0, 0, 255, 0});
  png_chunk(v, "tRNS", {0, 128});
  png_chunk(v, "IDAT", {0x78, 0x9c, 1, 2, 3});
  if (iend) png_chunk(v, "IEND", {});
  return v;
}

// WAV builder: fmt + data, optional odd-size junk chunk.
std::vector<std::uint8_t> make_wav(int format, int channels,
                                   std::uint32_t rate, int bits,
                                   const std::vector<std::uint8_t>& pcm,
                                   bool junk_chunk = false) {
  std::vector<std::uint8_t> body;
  put_str(body, "WAVE");
  if (junk_chunk) {
    put_str(body, "JUNK");
    put_u32le(body, 3);
    body.insert(body.end(), {1, 2, 3, 0});  // payload + pad
  }
  int bps = (bits + 7) / 8;
  put_str(body, "fmt ");
  put_u32le(body, 16);
  put_u16le(body, static_cast<std::uint16_t>(format));
  put_u16le(body, static_cast<std::uint16_t>(channels));
  put_u32le(body, rate);
  put_u32le(body, rate * channels * bps);
  put_u16le(body, static_cast<std::uint16_t>(channels * bps));
  put_u16le(body, static_cast<std::uint16_t>(bits));
  put_str(body, "data");
  put_u32le(body, static_cast<std::uint32_t>(pcm.size()));
  body.insert(body.end(), pcm.begin(), pcm.end());
  if (pcm.size() & 1) body.push_back(0);
  std::vector<std::uint8_t> out;
  put_str(out, "RIFF");
  put_u32le(out, static_cast<std::uint32_t>(body.size()));
  out.insert(out.end(), body.begin(), body.end());
  return out;
}
}  // namespace

TEST_CASE("GLB quad parses, validates, hierarchy/material refs",
          "[import][gltf]") {
  auto glb = make_glb(quad_json(R"({"byteLength":140})"), quad_bin());
  auto r = parse_gltf(glb.data(), glb.size(), "quad.glb");
  REQUIRE(r.ok());
  REQUIRE(r.version == "2.0");
  REQUIRE(r.meshes.size() == 1);
  REQUIRE(r.total_vertices == 4);
  REQUIRE(r.total_triangles == 2);
  const auto& prim = r.meshes[0].primitives[0];
  REQUIRE(prim.mesh.positions[2] == std::array<float, 3>{1, 1, 0});
  REQUIRE(prim.mesh.uvs[3] == std::array<float, 2>{0, 1});
  REQUIRE(prim.mesh.indices == std::vector<std::uint32_t>{0, 1, 2, 0, 2, 3});
  REQUIRE(prim.mesh_report.report.issues.empty());
  REQUIRE(r.nodes.size() == 2);
  REQUIRE(r.nodes[0].children == std::vector<int>{1});
  REQUIRE(r.nodes[0].translation[1] == 2.0);
  REQUIRE(r.nodes[1].mesh == 0);
  REQUIRE(r.materials[0].base_color[0] == 0.5);
  REQUIRE(r.materials[0].roughness == 0.9);
  REQUIRE(r.external_uris == std::vector<std::string>{"tex/quad.png"});
  // Deterministic: reparse gives identical geometry.
  auto r2 = parse_gltf(glb.data(), glb.size(), "quad.glb");
  REQUIRE(r2.meshes[0].primitives[0].mesh.positions ==
          prim.mesh.positions);
}

TEST_CASE("glTF JSON data-URI buffer decodes", "[import][gltf]") {
  std::string decl = "{\"byteLength\":140,\"uri\":\"data:application/"
                     "octet-stream;base64," +
                     b64(quad_bin()) + "\"}";
  auto r = parse_str(quad_json(decl));
  REQUIRE(r.ok());
  REQUIRE(r.total_triangles == 2);
}

TEST_CASE("glTF named rejections", "[import][gltf]") {
  // Bad magic GLB.
  std::vector<std::uint8_t> bad = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
  REQUIRE(parse_glb(bad.data(), bad.size()).file.report.has("BadMagic"));
  // Truncated GLB.
  auto glb = make_glb(quad_json(R"({"byteLength":140})"), quad_bin());
  glb.resize(glb.size() - 20);
  REQUIRE(parse_glb(glb.data(), glb.size()).file.report.has("Truncated"));
  // JSON syntax.
  REQUIRE(parse_str("{not json").file.report.has("JsonSyntax"));
  // Unsupported version + required extension + sparse.
  auto v1 = parse_str(R"({"asset":{"version":"1.0"}})");
  REQUIRE(v1.file.report.has("UnsupportedVersion"));
  auto ext = parse_str(quad_json(R"({"byteLength":140})",
                                 R"("extensionsRequired":["KHR_x"],)"));
  REQUIRE(ext.file.report.has("ExtensionsRequiredUnsupported"));
  std::string sparse = quad_json(R"({"byteLength":140,"uri":"buf.bin"})");
  sparse.replace(sparse.find("\"type\":\"VEC3\"}"),
                 std::string("\"type\":\"VEC3\"}").size(),
                 "\"type\":\"VEC3\",\"sparse\":{\"count\":1,"
                 "\"indices\":{\"bufferView\":0,\"componentType\":5123},"
                 "\"values\":{\"bufferView\":0}}}");
  REQUIRE(parse_str(sparse).file.report.has("SparseAccessorUnsupported"));
  // Accessor count overruns buffer.
  std::string over = quad_json(
      "{\"byteLength\":140,\"uri\":\"data:application/octet-stream;"
      "base64," +
      b64(quad_bin()) + "\"}");
  over.replace(over.find("\"count\":4,\"type\":\"VEC3\""),
               std::string("\"count\":4,\"type\":\"VEC3\"").size(),
               "\"count\":4000,\"type\":\"VEC3\"");
  REQUIRE(parse_str(over).file.report.has("AccessorOutOfRange"));
  // External buffer: registered, traversal rejected, not read.
  auto ext_buf = parse_str(quad_json(R"({"byteLength":140,"uri":"buf.bin"})"));
  REQUIRE(ext_buf.external_uris.size() == 2);  // buf.bin + tex/quad.png
  REQUIRE(ext_buf.file.report.has("ExternalBufferNotLoaded"));
  auto trav =
      parse_str(quad_json(R"({"byteLength":140,"uri":"../secret.bin"})"));
  REQUIRE(trav.file.report.has("ExternalUriTraversal"));
  auto abs = parse_str(
      quad_json(R"({"byteLength":140,"uri":"/etc/passwd"})"));
  REQUIRE(abs.file.report.has("ExternalUriTraversal"));
  auto enc = parse_str(
      quad_json(R"({"byteLength":140,"uri":"%2e%2e/secret.bin"})"));
  REQUIRE(enc.file.report.has("ExternalUriTraversal"));
  // Node cycle.
  std::string cyc = quad_json(R"({"byteLength":140,"uri":"buf.bin"})");
  cyc.replace(cyc.find("\"children\":[1]"),
              std::string("\"children\":[1]").size(), "\"children\":[0]");
  REQUIRE(parse_str(cyc).file.report.has("NodeCycle"));
}

TEST_CASE("PNG header parse + texture validator feed", "[import][png]") {
  auto png = make_png(256, 128, 8, 6);
  auto r = parse_png(png.data(), png.size(), true, "a.png");
  REQUIRE(r.ok());
  REQUIRE(r.width == 256);
  REQUIRE(r.height == 128);
  REQUIRE(r.color_type == 6);
  REQUIRE(r.has_trns);
  REQUIRE(r.has_iend);
  REQUIRE(r.idat_bytes == 5);
  REQUIRE(r.chunk_types.front() == "IHDR");
  // Non-POT with require_pot -> texture error merged.
  auto npot = make_png(100, 50, 8, 2);
  auto r2 = parse_png(npot.data(), npot.size(), true);
  REQUIRE(r2.file.report.has("NonPowerOfTwo"));
  REQUIRE_FALSE(r2.ok());
  auto r3 = parse_png(npot.data(), npot.size(), false);
  REQUIRE(r3.ok());  // warning only
  // CRC corruption named.
  auto bad = make_png(64, 64, 8, 6, false, true);
  REQUIRE(parse_png(bad.data(), bad.size()).file.report.has("CrcMismatch"));
  // Palette without PLTE; with PLTE ok.
  auto pal = make_png(64, 64, 8, 3, false);
  REQUIRE(parse_png(pal.data(), pal.size()).file.report.has("MissingPlte"));
  auto pal2 = make_png(64, 64, 8, 3, true);
  REQUIRE(parse_png(pal2.data(), pal2.size()).ok());
  // Invalid combo: RGB at depth 4. Bad signature. Missing IEND.
  auto combo = make_png(64, 64, 4, 2);
  REQUIRE(parse_png(combo.data(), combo.size())
              .file.report.has("InvalidBitDepthColorCombo"));
  std::vector<std::uint8_t> notpng = {1, 2, 3};
  REQUIRE(parse_png(notpng.data(), notpng.size())
              .file.report.has("BadSignature"));
  auto noiend = make_png(64, 64, 8, 6, false, false, false);
  REQUIRE(parse_png(noiend.data(), noiend.size())
              .file.report.has("MissingIend"));
  auto trunc = make_png(64, 64, 8, 6);
  trunc.resize(trunc.size() - 6);
  auto rt = parse_png(trunc.data(), trunc.size());
  REQUIRE((rt.file.report.has("TruncatedChunk") ||
           rt.file.report.has("MissingIend")));
}

TEST_CASE("WAV PCM16/24/float decode + audio validator feed",
          "[import][wav]") {
  // Stereo PCM16: 4 frames, one full-scale clip.
  std::vector<std::uint8_t> pcm;
  const std::int16_t pcm16[8] = {0, 16384, -16384, 32767,
                                 8192, -8192, 0, 0};
  for (std::int16_t s : pcm16)
    put_u16le(pcm, static_cast<std::uint16_t>(s));
  auto wav = make_wav(1, 2, 48000, 16, pcm, true);
  auto r = parse_wav(wav.data(), wav.size(), "a.wav");
  REQUIRE(r.channels == 2);
  REQUIRE(r.sample_rate == 48000);
  REQUIRE(r.frames == 4);
  REQUIRE(r.audio.samples.size() == 8);
  REQUIRE(std::fabs(r.audio.samples[1] - 0.5f) < 1e-4f);
  REQUIRE(r.audio_report.clipped >= 1);
  REQUIRE(r.file.report.has("Clipping"));  // warning merged
  REQUIRE(r.ok());
  REQUIRE(std::fabs(r.audio_report.duration_s - 4.0 / 48000) < 1e-9);
  // PCM24 mono.
  std::vector<std::uint8_t> p24 = {0x00, 0x00, 0x40,   // +0.5
                                   0x00, 0x00, 0xC0};  // -0.5
  auto w24 = make_wav(1, 1, 44100, 24, p24);
  auto r24 = parse_wav(w24.data(), w24.size());
  REQUIRE(r24.frames == 2);
  REQUIRE(std::fabs(r24.audio.samples[0] - 0.5f) < 1e-6f);
  REQUIRE(std::fabs(r24.audio.samples[1] + 0.5f) < 1e-6f);
  // Float32 mono.
  std::vector<std::uint8_t> pf;
  put_f32le(pf, 0.25f);
  put_f32le(pf, -0.75f);
  auto wf32 = make_wav(3, 1, 32000, 32, pf);
  auto rf = parse_wav(wf32.data(), wf32.size());
  REQUIRE(rf.audio.samples[0] == 0.25f);
  REQUIRE(rf.audio.samples[1] == -0.75f);
  // Rejections: bad RIFF, unsupported format/bits, truncated data.
  std::vector<std::uint8_t> junk(20, 0);
  REQUIRE(parse_wav(junk.data(), junk.size()).file.report.has("BadRiff"));
  auto mulaw = make_wav(7, 1, 8000, 8, {1, 2, 3, 4});
  REQUIRE(parse_wav(mulaw.data(), mulaw.size())
              .file.report.has("UnsupportedAudioFormat"));
  auto bits12 = make_wav(1, 1, 44100, 12, {1, 2, 3, 4});
  REQUIRE(parse_wav(bits12.data(), bits12.size())
              .file.report.has("UnsupportedBitsPerSample"));
  auto trunc = make_wav(1, 1, 44100, 16, pcm);
  trunc.resize(trunc.size() - 4);
  REQUIRE(parse_wav(trunc.data(), trunc.size())
              .file.report.has("TruncatedChunk"));
  // Unsupported sample rate flows from validate_audio.
  auto odd = make_wav(1, 1, 12345, 16, pcm);
  REQUIRE(parse_wav(odd.data(), odd.size())
              .file.report.has("UnsupportedSampleRate"));
}

TEST_CASE("import report summary + license gate blocks manifest",
          "[import][license]") {
  auto glb = make_glb(quad_json(R"({"byteLength":140})"), quad_bin());
  auto g = parse_gltf(glb.data(), glb.size(), "quad.glb");
  auto png = make_png(64, 64, 8, 6);
  auto p = parse_png(png.data(), png.size(), false, "tex.png");
  REQUIRE(g.ok());
  REQUIRE(p.ok());
  // No provenance: gate errors land in the file report.
  FileImportReport fr = g.file;
  apply_license_gate(fr, {"", ""});
  REQUIRE(fr.report.has("SourceMissing"));
  REQUIRE(fr.report.has("LicenseMissing"));
  REQUIRE_FALSE(fr.ok());
  // Registry: unlicensed import blocks manifest, licensed passes.
  AssetRegistry reg;
  REQUIRE(register_import(reg, "tex/quad", "texture",
                          {"authored in-house", "CC0-1.0"}, {}, 1000) ==
          PipeError::None);
  REQUIRE(register_import(reg, "mesh/quad", "mesh", {"", ""},
                          {"tex/quad"}, 5000) == PipeError::None);
  auto blocked = reg.build_manifest({"mesh/quad"});
  REQUIRE(blocked.error == PipeError::LicenseIncomplete);
  REQUIRE(blocked.entries.empty());
  AssetRegistry reg2;
  register_import(reg2, "tex/quad", "texture",
                  {"authored in-house", "CC0-1.0"}, {}, 1000);
  register_import(reg2, "mesh/quad", "mesh",
                  {"authored in-house", "MITNC-1.0"}, {"tex/quad"}, 5000);
  auto manifest = reg2.build_manifest({"mesh/quad"});
  REQUIRE(manifest.error == PipeError::None);
  REQUIRE(manifest.entries.size() == 2);
  REQUIRE(manifest.total_bytes == 6000);
  auto summary = summarize_imports({g.file, p.file, fr});
  REQUIRE(summary.files == 3);
  REQUIRE(summary.ok_files == 2);
  REQUIRE(summary.errors >= 2);
}
