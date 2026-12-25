#include "weftforge/assets/gltf_loader.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>

#include "nlohmann/json.hpp"
#include "weftforge/assets/image_io.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/log.h"
#include "weftforge/render/color.h"
#include "weftforge/render/renderer.h"

namespace wf {
namespace {

using Json = nlohmann::json;

struct AccessorInfo {
  int buffer_view = -1;
  std::uint32_t byte_offset = 0;
  int component_type = 0;
  std::uint32_t count = 0;
  std::string type;
  bool normalized = false;
};

struct BufferViewInfo {
  int buffer = -1;
  std::uint64_t byte_offset = 0;
  std::uint64_t byte_length = 0;
  std::uint32_t byte_stride = 0;
};

std::size_t component_size(int component_type) {
  switch (component_type) {
    case 5120: return 1;
    case 5121: return 1;
    case 5122: return 2;
    case 5123: return 2;
    case 5125: return 4;
    case 5126: return 4;
    default: return 0;
  }
}

std::uint32_t component_count(const std::string& type) {
  if (type == "SCALAR") return 1;
  if (type == "VEC2") return 2;
  if (type == "VEC3") return 3;
  if (type == "VEC4") return 4;
  if (type == "MAT4") return 16;
  return 0;
}

float read_component(const std::uint8_t* ptr, int component_type, bool normalized) {
  switch (component_type) {
    case 5120: {
      std::int8_t v;
      std::memcpy(&v, ptr, 1);
      return normalized ? std::max(static_cast<float>(v) / 127.0f, -1.0f) : static_cast<float>(v);
    }
    case 5121: {
      std::uint8_t v;
      std::memcpy(&v, ptr, 1);
      return normalized ? static_cast<float>(v) / 255.0f : static_cast<float>(v);
    }
    case 5122: {
      std::int16_t v;
      std::memcpy(&v, ptr, 2);
      return normalized ? std::max(static_cast<float>(v) / 32767.0f, -1.0f) : static_cast<float>(v);
    }
    case 5123: {
      std::uint16_t v;
      std::memcpy(&v, ptr, 2);
      return normalized ? static_cast<float>(v) / 65535.0f : static_cast<float>(v);
    }
    case 5125: {
      std::uint32_t v;
      std::memcpy(&v, ptr, 4);
      return static_cast<float>(v);
    }
    case 5126: {
      float v;
      std::memcpy(&v, ptr, 4);
      return v;
    }
    default:
      return 0.0f;
  }
}

std::uint32_t read_index(const std::uint8_t* ptr, int component_type) {
  switch (component_type) {
    case 5121: {
      std::uint8_t v;
      std::memcpy(&v, ptr, 1);
      return v;
    }
    case 5123: {
      std::uint16_t v;
      std::memcpy(&v, ptr, 2);
      return v;
    }
    case 5125: {
      std::uint32_t v;
      std::memcpy(&v, ptr, 4);
      return v;
    }
    default:
      return 0;
  }
}

std::vector<std::uint8_t> base64_decode(const std::string& input) {
  static const std::string table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::vector<std::uint8_t> out;
  int val = 0;
  int bits = -8;
  for (char c : input) {
    if (c == '=') break;
    const std::size_t pos = table.find(c);
    if (pos == std::string::npos) continue;
    val = (val << 6) | static_cast<int>(pos);
    bits += 6;
    if (bits >= 0) {
      out.push_back(static_cast<std::uint8_t>((val >> bits) & 0xFF));
      bits -= 8;
    }
  }
  return out;
}

class GltfLoader {
 public:
  GltfLoader(rhi::Device& device, std::string base_dir)
      : device_(device), base_dir_(std::move(base_dir)) {}

  Result<GltfLoadResult> load(const std::string& path) {
    auto file = fs::read_binary_file(path);
    if (!file.ok()) {
      return file.error();
    }
    const std::vector<std::uint8_t>& bytes = file.value();
    Json root;
    std::vector<std::uint8_t> glb_binary;
    if (bytes.size() >= 4 && std::memcmp(bytes.data(), "glTF", 4) == 0) {
      auto parsed = parse_glb(bytes, root, glb_binary);
      if (!parsed.ok()) {
        return parsed.error();
      }
    } else {
      try {
        root = Json::parse(bytes.begin(), bytes.end());
      } catch (const std::exception& e) {
        return make_error(ErrorCode::ParseError, std::string("glTF JSON parse failed: ") + e.what());
      }
    }
    return build(root, glb_binary);
  }

 private:
  Status parse_glb(const std::vector<std::uint8_t>& bytes, Json& root,
                   std::vector<std::uint8_t>& binary) {
    if (bytes.size() < 12) {
      return make_error(ErrorCode::ParseError, "GLB too small");
    }
    std::uint32_t version = 0;
    std::uint32_t length = 0;
    std::memcpy(&version, bytes.data() + 4, 4);
    std::memcpy(&length, bytes.data() + 8, 4);
    if (version != 2) {
      return make_error(ErrorCode::ParseError, "unsupported GLB version");
    }
    std::size_t offset = 12;
    bool have_json = false;
    while (offset + 8 <= bytes.size()) {
      std::uint32_t chunk_length = 0;
      std::uint32_t chunk_type = 0;
      std::memcpy(&chunk_length, bytes.data() + offset, 4);
      std::memcpy(&chunk_type, bytes.data() + offset + 4, 4);
      offset += 8;
      if (offset + chunk_length > bytes.size()) {
        return make_error(ErrorCode::ParseError, "GLB chunk exceeds file size");
      }
      if (chunk_type == 0x4E4F534A) {  // JSON
        try {
          root = Json::parse(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                             bytes.begin() + static_cast<std::ptrdiff_t>(offset + chunk_length));
        } catch (const std::exception& e) {
          return make_error(ErrorCode::ParseError, std::string("GLB JSON parse failed: ") + e.what());
        }
        have_json = true;
      } else if (chunk_type == 0x004E4942) {  // BIN\0
        binary.assign(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                      bytes.begin() + static_cast<std::ptrdiff_t>(offset + chunk_length));
      }
      offset += chunk_length;
    }
    if (!have_json) {
      return make_error(ErrorCode::ParseError, "GLB has no JSON chunk");
    }
    return ok_status();
  }

  Result<std::vector<std::uint8_t>> load_buffer(const Json& buffer_json,
                                                const std::vector<std::uint8_t>& glb_binary) {
    const std::uint64_t byte_length = buffer_json.value("byteLength", std::uint64_t{0});
    if (!buffer_json.contains("uri")) {
      if (glb_binary.empty()) {
        return make_error(ErrorCode::ParseError, "buffer without URI outside GLB");
      }
      std::vector<std::uint8_t> out = glb_binary;
      if (byte_length > 0 && out.size() > byte_length) {
        out.resize(static_cast<std::size_t>(byte_length));
      }
      return out;
    }
    const std::string uri = buffer_json["uri"].get<std::string>();
    const std::string prefix = "data:application/octet-stream;base64,";
    const std::string prefix2 = "data:application/gltf-buffer;base64,";
    if (uri.rfind(prefix, 0) == 0) {
      return base64_decode(uri.substr(prefix.size()));
    }
    if (uri.rfind(prefix2, 0) == 0) {
      return base64_decode(uri.substr(prefix2.size()));
    }
    const std::string path = (std::filesystem::path(base_dir_) / uri).string();
    return fs::read_binary_file(path);
  }

  const std::uint8_t* accessor_data(const AccessorInfo& accessor, std::size_t index) const {
    const BufferViewInfo& view = buffer_views_[static_cast<std::size_t>(accessor.buffer_view)];
    const std::vector<std::uint8_t>& buffer = buffers_[static_cast<std::size_t>(view.buffer)];
    const std::size_t element_size = component_size(accessor.component_type) *
                                     component_count(accessor.type);
    const std::size_t stride = view.byte_stride != 0 ? view.byte_stride : element_size;
    const std::size_t offset = static_cast<std::size_t>(view.byte_offset) + accessor.byte_offset +
                               index * stride;
    if (offset + element_size > buffer.size()) {
      return nullptr;
    }
    return buffer.data() + offset;
  }

  Result<std::vector<float>> read_floats(int accessor_index, std::uint32_t expected_components) const {
    if (accessor_index < 0 || static_cast<std::size_t>(accessor_index) >= accessors_.size()) {
      return make_error(ErrorCode::ParseError, "accessor index out of range");
    }
    const AccessorInfo& accessor = accessors_[static_cast<std::size_t>(accessor_index)];
    const std::uint32_t components = component_count(accessor.type);
    if (components != expected_components) {
      return make_error(ErrorCode::ParseError, "accessor component count mismatch");
    }
    std::vector<float> out;
    out.reserve(static_cast<std::size_t>(accessor.count) * components);
    const std::size_t comp_size = component_size(accessor.component_type);
    for (std::uint32_t i = 0; i < accessor.count; ++i) {
      const std::uint8_t* ptr = accessor_data(accessor, i);
      if (ptr == nullptr) {
        return make_error(ErrorCode::ParseError, "accessor data out of bounds");
      }
      for (std::uint32_t c = 0; c < components; ++c) {
        out.push_back(read_component(ptr + c * comp_size, accessor.component_type, accessor.normalized));
      }
    }
    return out;
  }

  Result<std::vector<std::uint32_t>> read_indices(int accessor_index) const {
    if (accessor_index < 0 || static_cast<std::size_t>(accessor_index) >= accessors_.size()) {
      return make_error(ErrorCode::ParseError, "index accessor out of range");
    }
    const AccessorInfo& accessor = accessors_[static_cast<std::size_t>(accessor_index)];
    std::vector<std::uint32_t> out;
    out.reserve(accessor.count);
    for (std::uint32_t i = 0; i < accessor.count; ++i) {
      const std::uint8_t* ptr = accessor_data(accessor, i);
      if (ptr == nullptr) {
        return make_error(ErrorCode::ParseError, "index data out of bounds");
      }
      out.push_back(read_index(ptr, accessor.component_type));
    }
    return out;
  }

  void compute_tangents(std::vector<Vertex>& vertices, const std::vector<std::uint32_t>& indices) {
    std::vector<Vec3> tan1(vertices.size(), {0, 0, 0});
    std::vector<Vec3> tan2(vertices.size(), {0, 0, 0});
    for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
      const std::uint32_t i0 = indices[i], i1 = indices[i + 1], i2 = indices[i + 2];
      if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size()) {
        continue;
      }
      const Vertex& v0 = vertices[i0];
      const Vertex& v1 = vertices[i1];
      const Vertex& v2 = vertices[i2];
      const Vec3 p0{v0.position[0], v0.position[1], v0.position[2]};
      const Vec3 p1{v1.position[0], v1.position[1], v1.position[2]};
      const Vec3 p2{v2.position[0], v2.position[1], v2.position[2]};
      const float du1 = v1.uv[0] - v0.uv[0], dv1 = v1.uv[1] - v0.uv[1];
      const float du2 = v2.uv[0] - v0.uv[0], dv2 = v2.uv[1] - v0.uv[1];
      const float det = du1 * dv2 - du2 * dv1;
      if (std::abs(det) < 1e-8f) {
        continue;
      }
      const float r = 1.0f / det;
      const Vec3 e1 = p1 - p0;
      const Vec3 e2 = p2 - p0;
      const Vec3 sdir = (e1 * dv2 - e2 * dv1) * r;
      const Vec3 tdir = (e2 * du1 - e1 * du2) * r;
      tan1[i0] = tan1[i0] + sdir;
      tan1[i1] = tan1[i1] + sdir;
      tan1[i2] = tan1[i2] + sdir;
      tan2[i0] = tan2[i0] + tdir;
      tan2[i1] = tan2[i1] + tdir;
      tan2[i2] = tan2[i2] + tdir;
    }
    for (std::size_t i = 0; i < vertices.size(); ++i) {
      const Vec3 n{vertices[i].normal[0], vertices[i].normal[1], vertices[i].normal[2]};
      const Vec3 t = tan1[i];
      Vec3 tangent = t - n * n.dot(t);
      if (tangent.length() < 1e-6f) {
        tangent = std::abs(n.y) < 0.9f ? n.cross({0, 1, 0}) : n.cross({1, 0, 0});
      }
      tangent = tangent.normalized();
      const float handedness = n.cross(t).dot(tan2[i]) < 0.0f ? -1.0f : 1.0f;
      vertices[i].tangent[0] = tangent.x;
      vertices[i].tangent[1] = tangent.y;
      vertices[i].tangent[2] = tangent.z;
      vertices[i].tangent[3] = handedness;
    }
  }

  Result<rhi::ImageHandle> load_texture_image(const Json& root, int texture_index, rhi::Format format,
                                              Scene& scene, bool normal_map = false) {
    if (texture_index < 0) {
      return rhi::kInvalidHandle;
    }
    const auto cached = texture_cache_.find(texture_index);
    if (cached != texture_cache_.end()) {
      return cached->second;
    }
    if (!root.contains("textures") ||
        static_cast<std::size_t>(texture_index) >= root["textures"].size()) {
      return make_error(ErrorCode::ParseError, "texture index out of range");
    }
    const Json& texture = root["textures"][static_cast<std::size_t>(texture_index)];
    const int source = texture.value("source", -1);
    if (source < 0 || !root.contains("images") ||
        static_cast<std::size_t>(source) >= root["images"].size()) {
      return make_error(ErrorCode::ParseError, "texture image source missing");
    }
    const Json& image_json = root["images"][static_cast<std::size_t>(source)];
    Result<DecodedImage> decoded = make_error(ErrorCode::ParseError, "no image data");
    if (image_json.contains("bufferView")) {
      const int view_index = image_json["bufferView"].get<int>();
      if (view_index < 0 || static_cast<std::size_t>(view_index) >= buffer_views_.size()) {
        return make_error(ErrorCode::ParseError, "image bufferView out of range");
      }
      const BufferViewInfo& view = buffer_views_[static_cast<std::size_t>(view_index)];
      const std::vector<std::uint8_t>& buffer = buffers_[static_cast<std::size_t>(view.buffer)];
      if (view.byte_offset + view.byte_length > buffer.size()) {
        return make_error(ErrorCode::ParseError, "image bufferView out of bounds");
      }
      decoded = decode_image(buffer.data() + view.byte_offset,
                             static_cast<std::size_t>(view.byte_length));
    } else if (image_json.contains("uri")) {
      const std::string uri = image_json["uri"].get<std::string>();
      const std::string prefix = "data:image/png;base64,";
      const std::string prefix_jpg = "data:image/jpeg;base64,";
      if (uri.rfind(prefix, 0) == 0) {
        const auto bytes = base64_decode(uri.substr(prefix.size()));
        decoded = decode_image(bytes.data(), bytes.size());
      } else if (uri.rfind(prefix_jpg, 0) == 0) {
        const auto bytes = base64_decode(uri.substr(prefix_jpg.size()));
        decoded = decode_image(bytes.data(), bytes.size());
      } else {
        decoded = decode_image_file((std::filesystem::path(base_dir_) / uri).string());
      }
    }
    if (!decoded.ok()) {
      return decoded.error();
    }
    auto uploaded = upload_image(device_, decoded.value().rgba.data(), decoded.value().width,
                                 decoded.value().height, format, true, normal_map);
    if (!uploaded.ok()) {
      return uploaded.error();
    }
    texture_cache_[texture_index] = uploaded.value();
    scene.owned_textures.push_back(uploaded.value());
    report_.texture_count += 1;
    return uploaded.value();
  }

  Result<GltfLoadResult> build(const Json& root, const std::vector<std::uint8_t>& glb_binary) {
    GltfLoadResult result;
    Scene& scene = result.scene;

    if (root.contains("skins") && !root["skins"].empty()) {
      report_.unsupported_features.push_back("skins (skeleton ignored, bind pose rendered)");
    }
    if (root.contains("animations") && !root["animations"].empty()) {
      report_.unsupported_features.push_back("animations (not played)");
    }

    if (root.contains("buffers")) {
      for (const auto& buffer_json : root["buffers"]) {
        auto buffer = load_buffer(buffer_json, glb_binary);
        if (!buffer.ok()) {
          return buffer.error();
        }
        buffers_.push_back(std::move(buffer.value()));
      }
    }
    if (root.contains("bufferViews")) {
      for (const auto& view_json : root["bufferViews"]) {
        BufferViewInfo view;
        view.buffer = view_json.value("buffer", -1);
        view.byte_offset = view_json.value("byteOffset", std::uint64_t{0});
        view.byte_length = view_json.value("byteLength", std::uint64_t{0});
        view.byte_stride = view_json.value("byteStride", std::uint32_t{0});
        buffer_views_.push_back(view);
      }
    }
    if (root.contains("accessors")) {
      for (const auto& accessor_json : root["accessors"]) {
        AccessorInfo accessor;
        accessor.buffer_view = accessor_json.value("bufferView", -1);
        accessor.byte_offset = accessor_json.value("byteOffset", std::uint32_t{0});
        accessor.component_type = accessor_json.value("componentType", 0);
        accessor.count = accessor_json.value("count", std::uint32_t{0});
        accessor.type = accessor_json.value("type", std::string("SCALAR"));
        accessor.normalized = accessor_json.value("normalized", false);
        if (accessor_json.contains("sparse")) {
          report_.unsupported_features.push_back("sparse accessor (base data used)");
        }
        accessors_.push_back(accessor);
      }
    }

    // Materials.
    if (root.contains("materials")) {
      for (const auto& material_json : root["materials"]) {
        Material material;
        material.name = material_json.value("name", std::string("material"));
        if (material_json.contains("pbrMetallicRoughness")) {
          const Json& pbr = material_json["pbrMetallicRoughness"];
          if (pbr.contains("baseColorFactor")) {
            const auto& factor = pbr["baseColorFactor"];
            material.base_color_factor = {factor[0].get<float>(), factor[1].get<float>(),
                                          factor[2].get<float>(), factor[3].get<float>()};
          }
          material.metallic_factor = pbr.value("metallicFactor", 1.0f);
          material.roughness_factor = pbr.value("roughnessFactor", 1.0f);
          if (pbr.contains("baseColorTexture")) {
            auto texture = load_texture_image(root, pbr["baseColorTexture"].value("index", -1),
                                              color::texture_format_for_slot(color::TextureSlot::BaseColor), scene);
            if (!texture.ok()) return texture.error();
            material.base_color_texture = texture.value();
          }
          if (pbr.contains("metallicRoughnessTexture")) {
            auto texture = load_texture_image(root, pbr["metallicRoughnessTexture"].value("index", -1),
                                              color::texture_format_for_slot(color::TextureSlot::MetallicRoughness), scene);
            if (!texture.ok()) return texture.error();
            material.metallic_roughness_texture = texture.value();
          }
        }
        if (material_json.contains("normalTexture")) {
          auto texture = load_texture_image(root, material_json["normalTexture"].value("index", -1),
                                            color::texture_format_for_slot(color::TextureSlot::Normal), scene, true);
          if (!texture.ok()) return texture.error();
          material.normal_texture = texture.value();
        }
        if (material_json.contains("occlusionTexture")) {
          auto texture = load_texture_image(root, material_json["occlusionTexture"].value("index", -1),
                                            color::texture_format_for_slot(color::TextureSlot::Occlusion), scene);
          if (!texture.ok()) return texture.error();
          material.occlusion_texture = texture.value();
        }
        if (material_json.contains("emissiveTexture")) {
          auto texture = load_texture_image(root, material_json["emissiveTexture"].value("index", -1),
                                            color::texture_format_for_slot(color::TextureSlot::Emissive), scene);
          if (!texture.ok()) return texture.error();
          material.emissive_texture = texture.value();
        }
        if (material_json.contains("emissiveFactor")) {
          const auto& factor = material_json["emissiveFactor"];
          material.emissive_factor = {factor[0].get<float>(), factor[1].get<float>(),
                                      factor[2].get<float>()};
        }
        scene.materials.push_back(material);
        report_.material_count += 1;
      }
    }
    if (scene.materials.empty()) {
      Material material;
      material.name = "default";
      scene.materials.push_back(material);
    }

    // Meshes (each primitive becomes one Mesh; node references first primitive
    // mesh, extra primitives get their own nodes appended as siblings).
    std::map<int, std::vector<int>> mesh_primitives;  // gltf mesh index -> scene mesh indices
    if (root.contains("meshes")) {
      int mesh_index = 0;
      for (const auto& mesh_json : root["meshes"]) {
        std::vector<int> primitives;
        for (const auto& primitive : mesh_json["primitives"]) {
          auto built = build_primitive(primitive, mesh_json.value("name", std::string("mesh")), scene);
          if (!built.ok()) {
            scene.release_gpu(device_);
            return built.error();
          }
          primitives.push_back(built.value());
          report_.primitive_count += 1;
        }
        mesh_primitives[mesh_index] = primitives;
        mesh_index += 1;
        report_.mesh_count += 1;
      }
    }

    // Nodes. Pass 1 creates scene nodes in glTF order (scene index == glTF
    // index); extra mesh primitives become child nodes appended afterwards.
    std::map<int, std::vector<int>> extra_primitives;
    if (root.contains("nodes")) {
      int node_index = 0;
      for (const auto& node_json : root["nodes"]) {
        Node node;
        node.name = node_json.value("name", std::string("node"));
        if (node_json.contains("matrix")) {
          node.has_matrix = true;
          const auto& m = node_json["matrix"];
          for (int i = 0; i < 16; ++i) {
            node.matrix.m[i] = m[static_cast<std::size_t>(i)].get<float>();
          }
        } else {
          if (node_json.contains("translation")) {
            const auto& t = node_json["translation"];
            node.transform.position = {t[0].get<float>(), t[1].get<float>(), t[2].get<float>()};
          }
          if (node_json.contains("rotation")) {
            const auto& r = node_json["rotation"];
            node.transform.rotation = {r[0].get<float>(), r[1].get<float>(), r[2].get<float>(),
                                       r[3].get<float>()};
          }
          if (node_json.contains("scale")) {
            const auto& s = node_json["scale"];
            node.transform.scale = {s[0].get<float>(), s[1].get<float>(), s[2].get<float>()};
          }
        }
        if (node_json.contains("children")) {
          for (const auto& child : node_json["children"]) {
            node.children.push_back(child.get<int>());
          }
        }
        if (node_json.contains("mesh")) {
          const int gltf_mesh = node_json["mesh"].get<int>();
          const auto it = mesh_primitives.find(gltf_mesh);
          if (it != mesh_primitives.end() && !it->second.empty()) {
            node.mesh_index = it->second[0];
            for (std::size_t prim = 1; prim < it->second.size(); ++prim) {
              extra_primitives[node_index].push_back(it->second[prim]);
            }
          }
        }
        scene.nodes.push_back(node);
        node_index += 1;
        report_.node_count += 1;
      }
      // Parents from children lists.
      for (std::size_t i = 0; i < scene.nodes.size(); ++i) {
        for (int child : scene.nodes[i].children) {
          if (child >= 0 && static_cast<std::size_t>(child) < scene.nodes.size()) {
            scene.nodes[static_cast<std::size_t>(child)].parent = static_cast<int>(i);
          }
        }
      }
      // Extra primitive child nodes (identity transform under their parent).
      for (const auto& [parent_index, primitives] : extra_primitives) {
        for (std::size_t prim = 0; prim < primitives.size(); ++prim) {
          Node extra;
          extra.name = scene.nodes[static_cast<std::size_t>(parent_index)].name + "_primitive" +
                       std::to_string(prim + 1);
          extra.mesh_index = primitives[prim];
          extra.parent = parent_index;
          scene.nodes.push_back(extra);
          scene.nodes[static_cast<std::size_t>(parent_index)].children.push_back(
              static_cast<int>(scene.nodes.size()) - 1);
        }
      }
    }

    // Scene roots.
    const int scene_index = root.value("scene", 0);
    if (root.contains("scenes") && static_cast<std::size_t>(scene_index) < root["scenes"].size()) {
      for (const auto& node_ref : root["scenes"][static_cast<std::size_t>(scene_index)]["nodes"]) {
        const int gltf_node = node_ref.get<int>();
        if (gltf_node >= 0 && static_cast<std::size_t>(gltf_node) < scene.nodes.size()) {
          scene.roots.push_back(gltf_node);
        }
      }
    }
    if (scene.roots.empty()) {
      for (std::size_t i = 0; i < scene.nodes.size(); ++i) {
        if (scene.nodes[i].parent < 0) {
          scene.roots.push_back(static_cast<int>(i));
        }
      }
    }

    scene.compute_bounds();
    scene.camera.frame_bounds(scene.bounds_min, scene.bounds_max);
    result.report = report_;
    return result;
  }

  Result<int> build_primitive(const Json& primitive, const std::string& mesh_name, Scene& scene) {
    const Json& attributes = primitive["attributes"];
    if (!attributes.contains("POSITION")) {
      return make_error(ErrorCode::ParseError, "primitive without POSITION");
    }
    auto positions = read_floats(attributes["POSITION"].get<int>(), 3);
    if (!positions.ok()) return positions.error();
    const std::uint32_t vertex_count = static_cast<std::uint32_t>(positions.value().size() / 3);

    std::vector<float> normals;
    if (attributes.contains("NORMAL")) {
      auto read = read_floats(attributes["NORMAL"].get<int>(), 3);
      if (!read.ok()) return read.error();
      normals = read.value();
    } else {
      normals.assign(static_cast<std::size_t>(vertex_count) * 3, 0.0f);
      for (std::uint32_t i = 0; i < vertex_count; ++i) {
        normals[i * 3 + 1] = 1.0f;
      }
    }
    std::vector<float> uvs;
    if (attributes.contains("TEXCOORD_0")) {
      auto read = read_floats(attributes["TEXCOORD_0"].get<int>(), 2);
      if (!read.ok()) return read.error();
      uvs = read.value();
    } else {
      uvs.assign(static_cast<std::size_t>(vertex_count) * 2, 0.0f);
    }
    std::vector<float> tangents;
    bool have_tangents = false;
    if (attributes.contains("TANGENT")) {
      auto read = read_floats(attributes["TANGENT"].get<int>(), 4);
      if (!read.ok()) return read.error();
      tangents = read.value();
      have_tangents = true;
    }

    std::vector<std::uint32_t> indices;
    if (primitive.contains("indices")) {
      auto read = read_indices(primitive["indices"].get<int>());
      if (!read.ok()) return read.error();
      indices = read.value();
    } else {
      indices.resize(vertex_count);
      for (std::uint32_t i = 0; i < vertex_count; ++i) {
        indices[i] = i;
      }
    }

    std::vector<Vertex> vertices(vertex_count);
    for (std::uint32_t i = 0; i < vertex_count; ++i) {
      Vertex& vertex = vertices[i];
      vertex.position[0] = positions.value()[i * 3 + 0];
      vertex.position[1] = positions.value()[i * 3 + 1];
      vertex.position[2] = positions.value()[i * 3 + 2];
      vertex.normal[0] = normals[i * 3 + 0];
      vertex.normal[1] = normals[i * 3 + 1];
      vertex.normal[2] = normals[i * 3 + 2];
      vertex.uv[0] = uvs[i * 2 + 0];
      vertex.uv[1] = uvs[i * 2 + 1];
      if (have_tangents) {
        vertex.tangent[0] = tangents[i * 4 + 0];
        vertex.tangent[1] = tangents[i * 4 + 1];
        vertex.tangent[2] = tangents[i * 4 + 2];
        vertex.tangent[3] = tangents[i * 4 + 3];
      } else {
        vertex.tangent[0] = 1.0f;
        vertex.tangent[1] = 0.0f;
        vertex.tangent[2] = 0.0f;
        vertex.tangent[3] = 1.0f;
      }
    }
    if (!have_tangents) {
      compute_tangents(vertices, indices);
    }

    Mesh mesh;
    mesh.name = mesh_name;
    mesh.vertex_count = vertex_count;
    mesh.index_count = static_cast<std::uint32_t>(indices.size());
    mesh.index32 = true;
    mesh.material_index = primitive.value("material", 0);
    if (mesh.material_index < 0 ||
        static_cast<std::size_t>(mesh.material_index) >= scene.materials.size()) {
      mesh.material_index = 0;
    }
    bool first = true;
    for (const Vertex& vertex : vertices) {
      const Vec3 p{vertex.position[0], vertex.position[1], vertex.position[2]};
      if (first) {
        mesh.bounds_min = p;
        mesh.bounds_max = p;
        first = false;
      } else {
        mesh.bounds_min.x = std::min(mesh.bounds_min.x, p.x);
        mesh.bounds_min.y = std::min(mesh.bounds_min.y, p.y);
        mesh.bounds_min.z = std::min(mesh.bounds_min.z, p.z);
        mesh.bounds_max.x = std::max(mesh.bounds_max.x, p.x);
        mesh.bounds_max.y = std::max(mesh.bounds_max.y, p.y);
        mesh.bounds_max.z = std::max(mesh.bounds_max.z, p.z);
      }
    }

    rhi::BufferDesc vertex_desc;
    vertex_desc.size = vertices.size() * sizeof(Vertex);
    vertex_desc.usage = rhi::BufferUsage::Vertex;
    auto vertex_buffer = device_.create_buffer(vertex_desc, vertices.data());
    if (!vertex_buffer.ok()) {
      return vertex_buffer.error();
    }
    mesh.vertex_buffer = vertex_buffer.value();
    rhi::BufferDesc index_desc;
    index_desc.size = indices.size() * sizeof(std::uint32_t);
    index_desc.usage = rhi::BufferUsage::Index;
    auto index_buffer = device_.create_buffer(index_desc, indices.data());
    if (!index_buffer.ok()) {
      device_.destroy_buffer(mesh.vertex_buffer);
      return index_buffer.error();
    }
    mesh.index_buffer = index_buffer.value();

    report_.vertex_count += vertex_count;
    report_.triangle_count += mesh.index_count / 3;
    scene.meshes.push_back(mesh);
    return static_cast<int>(scene.meshes.size()) - 1;
  }

  rhi::Device& device_;
  std::string base_dir_;
  std::vector<std::vector<std::uint8_t>> buffers_;
  std::vector<BufferViewInfo> buffer_views_;
  std::vector<AccessorInfo> accessors_;
  std::map<int, rhi::ImageHandle> texture_cache_;
  GltfLoadReport report_;
};

}  // namespace

Result<GltfLoadResult> load_gltf(rhi::Device& device, const std::string& path) {
  const std::string base_dir = std::filesystem::path(path).parent_path().string();
  GltfLoader loader(device, base_dir);
  return loader.load(path);
}

}  // namespace wf
