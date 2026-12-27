// 138th cut B group: asset edge extractor
// (editor_assetextract138.h) feeding the 137
// asset reference graph, mounted as a section of
// the existing Content Browser panel in panels76
// draw_content_browser under the 137 section.
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114;
//   - material (.wfmat) reference fields:
//     texture maps, parent, shader, explicit
//     "-" none, scalars counted, unknown fields
//     refused by name;
//   - prefab (.wfprefab) node nested/mesh/
//     material fields plus ref property lines;
//   - scene-doc text (scenedoc59 v1..v3 entity
//     assets= lists, declared-path resolution,
//     undeclared ids dangling) and scene JSON
//     (document_io weftforge-scene mesh/material
//     component assets, null material skipped);
//   - resolution by id, by project-relative and
//     folder-relative path; unresolved kept as
//     named dangling edges, never dropped;
//   - transactional batch extract: malformed
//     sources refuse by name (file/line/field)
//     with the graph byte-identical and the
//     receipt untouched; re-extraction replaces
//     stale edges; duplicates collapse counted;
//   - panels76 mount smoke and headless
//     whole-window frames CPU-rasterized to PNG
//     evidence (mirrored chrome around the real
//     sections): extracted edges standing,
//     dangling rows named, malformed refusal
//     shown.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: binary asset formats are not
// parsed (binary_extraction NOT_DONE); real
// window / real click / GPU upload
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so evidence mirrors the editor
// chrome around the real sections, and the
// EditorApp mount is verified by editor_app.cpp
// syntax-only -Werror plus the
// draw_content_browser smoke here. A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the
// editor core document sources and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor138.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance138-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_assetextract138.h"
#include "weftforge/editor/editor_panels76.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/ui_context.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}

namespace ar = wf::editor::assetrefs137;
namespace ax = wf::editor::assetextract138;
namespace p76 = wf::editor::panels76;
namespace rc = wf::editor::recent118;
namespace shell = wf::editor::shell;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

// ---- Fixture --------------------------------------
ar::Node137 node(const char* id, const char* path,
                 const char* kind, bool entry = false,
                 const char* reason = "") {
  ar::Node137 made;
  made.id = id;
  made.path = path;
  made.kind = kind;
  made.entry = entry;
  made.entry_reason = reason;
  return made;
}

ar::Graph137 make_graph() {
  ar::Graph137 graph;
  const ar::Node137 nodes[] = {
      node("scene_main", "assets/scenes/main.wfscene",
           "scene", true, "scene_reference"),
      node("json_scene", "assets/scenes/json.wfscene",
           "scene", true, "scene_reference"),
      node("hero_prefab", "assets/prefabs/hero.wfprefab",
           "prefab"),
      node("weapon_prefab",
           "assets/prefabs/weapon.wfprefab", "prefab"),
      node("hero_mesh", "assets/meshes/hero.glb", "mesh"),
      node("hero_mat", "assets/materials/hero.wfmat",
           "material"),
      node("base_mat", "assets/materials/base.wfmat",
           "material"),
      node("hero_tex", "assets/textures/hero.png",
           "texture"),
      node("shared_tex", "assets/textures/shared.png",
           "texture"),
      node("hit_audio", "assets/audio/hit.wav", "audio"),
      node("orphan_tex", "assets/textures/orphan.png",
           "texture"),
  };
  for (const ar::Node137& made : nodes)
    graph.nodes[made.id] = made;
  return graph;
}

ax::Source138 source(const char* id, const char* path,
                     std::string text) {
  ax::Source138 made;
  made.id = id;
  made.path = path;
  made.text = std::move(text);
  return made;
}

const char* kMaterialText =
    "shuttleforge-material\n"
    "version=1\n"
    "# hero material\n"
    "name=hero\n"
    "base_color=1,0.5,0.5\n"
    "roughness=0.4\n"
    "base_color_map=../textures/hero.png\n"
    "roughness_map=assets/textures/shared.png\n"
    "normal_map=-\n"
    "parent=base_mat\n"
    "shader=assets/shaders/hero.glsl\n"
    "emissive_map=missing.png\n";
const char* kPrefabText =
    "shuttleforge-prefab\n"
    "version=1\n"
    "id=hero_prefab\n"
    "node root parent=- nested=- "
    "mesh=assets/meshes/hero.glb "
    "material=assets/materials/hero.wfmat\n"
    "node arm parent=root nested=weapon_prefab "
    "mesh=- material=-\n"
    "ref root audio assets/audio/hit.wav\n"
    "end\n";
const char* kSceneDocText =
    "shuttleforge-scene-doc\n"
    "version=3\n"
    "name=main\n"
    "asset hero_mesh_decl kind=mesh "
    "path=assets/meshes/hero.glb\n"
    "asset ghost_decl kind=mesh "
    "path=assets/meshes/ghost.glb\n"
    "entity e1 parent=- layer=default visible=1 "
    "pos=0,0,0 assets=hero_mesh_decl,ghost_decl,"
    "undeclared_id refs=- name=Hero\n"
    "entity e2 parent=e1 layer=default visible=1 "
    "pos=1,0,0 assets=hero_mesh_decl refs=- "
    "name=Copy\n"
    "end\n";
const char* kSceneJsonText =
    "{\n"
    "  \"format\": \"weftforge-scene\",\n"
    "  \"schema_version\": 1,\n"
    "  \"name\": \"json\",\n"
    "  \"objects\": [\n"
    "    {\"id\": \"o1\", \"components\": {\n"
    "      \"mesh\": {\"asset\": \"hero_mesh\"},\n"
    "      \"material\": {\"asset\": \"hero_mat\"}}},\n"
    "    {\"id\": \"o2\", \"components\": {\n"
    "      \"mesh\": {\"asset\": \"gone_mesh\"},\n"
    "      \"material\": {\"asset\": null}}}\n"
    "  ]\n"
    "}\n";

std::vector<ax::Source138> all_sources() {
  std::vector<ax::Source138> sources;
  sources.push_back(source("hero_mat",
                           "assets/materials/hero.wfmat",
                           kMaterialText));
  sources.push_back(source("hero_prefab",
                           "assets/prefabs/hero.wfprefab",
                           kPrefabText));
  sources.push_back(source("scene_main",
                           "assets/scenes/main.wfscene",
                           kSceneDocText));
  sources.push_back(source("json_scene",
                           "assets/scenes/json.wfscene",
                           kSceneJsonText));
  return sources;
}

bool has_edge(const ar::Graph137& graph, const char* from,
              const char* to, const char* relation) {
  for (const ar::Edge137& edge : graph.edges)
    if (edge.from_id == from && edge.to_id == to &&
        edge.relation == relation)
      return true;
  return false;
}

void test_verdict_and_extract() {
  check(ax::kTextEdgeExtractionDone &&
            !ax::kBinaryEdgeExtractionDone &&
            !ax::kRealWindowVerified &&
            !ax::kRealClickVerified &&
            !ax::kGpuUploadVerified &&
            ax::kEditorAppMounted &&
            !ax::kRegisteredAsPanel &&
            ax::kEmbeddedInContentBrowser &&
            ax::kAppPanelCount138 == 68 &&
            !ax::kA3Authorized &&
            !ax::kBeyondUeClaimed,
        "138 verdict constants");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  check(ax::extractable_path138("a/b.wfmat") &&
            ax::extractable_path138("a/b.material") &&
            ax::extractable_path138("a/b.wfprefab") &&
            ax::extractable_path138("a/b.wfscene") &&
            !ax::extractable_path138("a/b.glb") &&
            !ax::extractable_path138("a/b.png"),
        "extractable path table");

  ar::Graph137 graph = make_graph();
  ax::Receipt138 receipt;
  const std::string error =
      ax::extract138(&graph, all_sources(), &receipt);
  check(error.empty(), "batch extract succeeds");
  check(receipt.sources == 4 &&
            receipt.material_sources == 1 &&
            receipt.prefab_sources == 1 &&
            receipt.scene_sources == 2,
        "receipt source kinds");
  check(receipt.refs_found == 16 &&
            receipt.edges_added == 16 &&
            receipt.stale_removed == 0 &&
            receipt.duplicates_collapsed == 0 &&
            receipt.skipped_none == 5,
        "receipt refs/edges/none");
  check(receipt.resolved_by_id == 4 &&
            receipt.resolved_by_path == 7 &&
            receipt.unresolved == 5,
        "receipt resolution split");
  check(graph.edges.size() == 16 &&
            ar::validate_graph137(graph).empty(),
        "graph holds extracted edges valid");
  // Material edges.
  check(has_edge(graph, "hero_mat", "hero_tex",
                 "uses_texture"),
        "material relative texture path resolved");
  check(has_edge(graph, "hero_mat", "shared_tex",
                 "uses_texture"),
        "material project texture path resolved");
  check(has_edge(graph, "hero_mat", "base_mat",
                 "parent_material"),
        "material parent by id");
  check(has_edge(graph, "hero_mat",
                 "assets/shaders/hero.glsl",
                 "uses_shader"),
        "material shader dangling kept by path");
  check(has_edge(graph, "hero_mat", "missing.png",
                 "uses_texture"),
        "material bare filename dangling kept");
  // Prefab edges.
  check(has_edge(graph, "hero_prefab", "hero_mesh",
                 "uses_mesh") &&
            has_edge(graph, "hero_prefab", "hero_mat",
                     "uses_material") &&
            has_edge(graph, "hero_prefab", "weapon_prefab",
                     "nested_prefab") &&
            has_edge(graph, "hero_prefab", "hit_audio",
                     "prefab_property"),
        "prefab nested/mesh/material/ref edges");
  // Scene-doc edges.
  check(has_edge(graph, "scene_main", "hero_mesh",
                 "scene_asset"),
        "scene-doc declared path resolved to node");
  check(has_edge(graph, "scene_main",
                 "assets/meshes/ghost.glb", "scene_asset"),
        "scene-doc declared ghost dangling by path");
  check(has_edge(graph, "scene_main", "undeclared_id",
                 "scene_asset"),
        "scene-doc undeclared id dangling kept");
  // Scene JSON edges.
  check(has_edge(graph, "json_scene", "hero_mesh",
                 "uses_mesh") &&
            has_edge(graph, "json_scene", "hero_mat",
                     "uses_material") &&
            has_edge(graph, "json_scene", "gone_mesh",
                     "uses_mesh"),
        "scene JSON component edges");
  // Graph queries over extracted edges.
  const ar::Query137 in =
      ar::in_edges137(graph, "hero_tex");
  check(in.ok() && in.rows.size() == 1 &&
            contains(in.rows[0].edge.source_location,
                     "hero.wfmat:base_color_map"),
        "who references hero_tex with location");
  const std::vector<ar::EdgeRow137> dangling =
      ar::dangling_edges137(graph);
  check(dangling.size() == 5, "five dangling rows named");
  const std::vector<ar::Node137> orphans =
      ar::orphans137(graph);
  check(orphans.size() == 2 &&
            orphans[0].id == "hero_prefab" &&
            orphans[1].id == "orphan_tex",
        "prefab root and orphan_tex orphaned");
  std::vector<std::string> deps;
  check(ar::dependencies137(graph, "hero_prefab", &deps)
                .ok() &&
            std::find(deps.begin(), deps.end(),
                      "hero_tex") != deps.end() &&
            std::find(deps.begin(), deps.end(),
                      "base_mat") != deps.end() &&
            std::find(deps.begin(), deps.end(),
                      "weapon_prefab") != deps.end(),
        "transitive dependencies through extraction");
  check(ar::cycles137(graph).cycles.empty(),
        "no cycles in fixture");
  const std::string described = ax::describe138(receipt);
  check(contains(described, "edges_added=16") &&
            contains(described, "unresolved_dangling=5") &&
            contains(described,
                     "binary_extraction=NOT_DONE") &&
            contains(described, "registry=68"),
        "describe138 standing text");

  // Re-extract edited material: stale edges of
  // that source are replaced, others stand.
  const std::string edited =
      "base_color_map=assets/textures/shared.png\n"
      "parent=base_mat\n";
  ax::Receipt138 again;
  check(ax::extract138(
            &graph,
            std::vector<ax::Source138>{source(
                "hero_mat", "assets/materials/hero.wfmat",
                edited)},
            &again)
            .empty(),
        "re-extract edited material");
  check(again.stale_removed == 5 &&
            again.edges_added == 2 &&
            graph.edges.size() == 13,
        "stale material edges replaced");
  check(!has_edge(graph, "hero_mat", "hero_tex",
                  "uses_texture") &&
            ar::dangling_edges137(graph).size() == 3,
        "removed refs no longer dangling");
  check(has_edge(graph, "hero_prefab", "hero_mesh",
                 "uses_mesh"),
        "other sources edges stand after re-extract");

  // Identical re-extraction is stable.
  std::string before;
  check(ar::serialize137(graph, &before).empty(),
        "serialize before idempotent re-extract");
  ax::Receipt138 third;
  check(ax::extract138(
            &graph,
            std::vector<ax::Source138>{source(
                "hero_mat", "assets/materials/hero.wfmat",
                edited)},
            &third)
            .empty() &&
            third.stale_removed == 2 &&
            third.edges_added == 2,
        "idempotent re-extract counts");
  std::string after;
  check(ar::serialize137(graph, &after).empty() &&
            before == after,
        "idempotent re-extract byte-identical");
}

void test_parse_details() {
  ax::Parsed138 parsed;
  check(ax::parse_source138(
            source("hero_mat",
                   "assets/materials/hero.wfmat",
                   kMaterialText),
            &parsed)
            .empty() &&
            parsed.kind == ax::SourceKind138::Material &&
            parsed.refs.size() == 5 &&
            parsed.skipped_none == 1 &&
            parsed.scalar_fields == 3,
        "material parse counts");
  check(ax::parse_source138(
            source("scene_main",
                   "assets/scenes/main.wfscene",
                   kSceneDocText),
            &parsed)
            .empty() &&
            parsed.kind == ax::SourceKind138::SceneDoc &&
            parsed.declared_assets == 2 &&
            parsed.refs.size() == 4,
        "scene-doc parse counts");
  // v1 scene-doc: no kind/visible/layer/refs.
  const char* v1 =
      "shuttleforge-scene-doc\nversion=1\nname=old\n"
      "asset a1 path=assets/meshes/hero.glb\n"
      "entity e1 parent=- pos=0,0,0 assets=a1 "
      "name=Hero\nend\n";
  check(ax::parse_source138(
            source("scene_main",
                   "assets/scenes/main.wfscene", v1),
            &parsed)
            .empty() &&
            parsed.refs.size() == 1,
        "scene-doc v1 parses");
  // Duplicate identical JSON edges collapse.
  ar::Graph137 graph = make_graph();
  const char* dup_json =
      "{\"format\":\"weftforge-scene\","
      "\"schema_version\":1,\"objects\":["
      "{\"id\":\"o1\",\"components\":{\"mesh\":"
      "{\"asset\":\"hero_mesh\"}}},"
      "{\"id\":\"o1\",\"components\":{\"mesh\":"
      "{\"asset\":\"hero_mesh\"}}}]}";
  ax::Receipt138 receipt;
  check(ax::extract138(
            &graph,
            std::vector<ax::Source138>{source(
                "json_scene", "assets/scenes/json.wfscene",
                dup_json)},
            &receipt)
            .empty() &&
            receipt.refs_found == 2 &&
            receipt.edges_added == 1 &&
            receipt.duplicates_collapsed == 1,
        "duplicate identical edges collapsed counted");
  // Unregistered source: edges stand dangling-from.
  ar::Graph137 graph2 = make_graph();
  ax::Receipt138 receipt2;
  check(ax::extract138(
            &graph2,
            std::vector<ax::Source138>{source(
                "loose_mat", "assets/materials/loose.wfmat",
                "base_color_map=hero_tex\n")},
            &receipt2)
            .empty() &&
            receipt2.unregistered_sources == 1 &&
            has_edge(graph2, "loose_mat", "hero_tex",
                     "uses_texture") &&
            ar::dangling_edges137(graph2).size() == 1,
        "unregistered source dangling-from kept");
  // Self reference stands for cycle naming.
  ar::Graph137 graph3 = make_graph();
  check(ax::extract138(
            &graph3,
            std::vector<ax::Source138>{source(
                "hero_mat", "assets/materials/hero.wfmat",
                "parent=hero_mat\n")},
            nullptr)
            .empty() &&
            ar::cycles137(graph3).cycles.size() == 1,
        "self parent cycle named by graph");
}

void malformed138(const ax::Source138& bad,
                  const char* named, const char* what) {
  ax::Parsed138 parsed;
  parsed.scalar_fields = 77;  // sentinel
  const std::string error =
      ax::parse_source138(bad, &parsed);
  check(!error.empty() && contains(error, named) &&
            parsed.scalar_fields == 77,
        what);
  // Batch refusal leaves graph + receipt intact.
  ar::Graph137 graph = make_graph();
  std::string before;
  (void)ar::serialize137(graph, &before);
  ax::Receipt138 receipt;
  receipt.sources = 99;  // sentinel
  const std::string batch_error = ax::extract138(
      &graph, std::vector<ax::Source138>{bad}, &receipt);
  std::string after;
  (void)ar::serialize137(graph, &after);
  check(!batch_error.empty() && before == after &&
            receipt.sources == 99,
        what);
}

void test_malformed() {
  auto mat = [](std::string text) {
    return source("hero_mat",
                  "assets/materials/hero.wfmat",
                  std::move(text));
  };
  malformed138(mat("bogus_field=1\n"),
               "MaterialFieldUnknown",
               "material unknown field refused");
  malformed138(mat("roughness=0.5\nroughness=0.6\n"),
               "MaterialFieldDuplicate",
               "material duplicate field refused");
  malformed138(mat("base_color_map=/abs/hero.png\n"),
               "MaterialRefInvalid",
               "material absolute ref refused");
  malformed138(mat("base_color_map=..\\hero.png\n"),
               "MaterialRefInvalid",
               "material backslash ref refused");
  malformed138(mat("base_color_map=hero tex.png\n"),
               "MaterialRefInvalid",
               "material spaced ref refused");
  malformed138(mat("base_color_map=\n"),
               "MaterialRefInvalid",
               "material empty ref refused");
  malformed138(mat("roughness=\n"),
               "MaterialScalarEmpty",
               "material empty scalar refused");
  malformed138(mat("just some words\n"),
               "MaterialLineMalformed",
               "material bare line refused");
  malformed138(mat("shuttleforge-material\n"
                   "version=2\nroughness=0.5\n"),
               "MaterialVersionUnsupported",
               "material version refused");
  malformed138(mat("shuttleforge-material\n"
                   "roughness=0.5\n"),
               "MaterialVersionMissing",
               "material header without version refused");
  malformed138(mat(""), "SourceEmpty",
               "empty source refused");
  malformed138(mat("# only a comment\n"), "SourceEmpty",
               "comment-only material refused");

  auto prefab = [](std::string text) {
    return source("hero_prefab",
                  "assets/prefabs/hero.wfprefab",
                  std::move(text));
  };
  const std::string head =
      "shuttleforge-prefab\nversion=1\nid=hero_prefab\n";
  malformed138(prefab("version=1\nid=x\nend\n"),
               "PrefabHeaderInvalid",
               "prefab header refused");
  malformed138(prefab("shuttleforge-prefab\nversion=9\n"
                      "id=x\nend\n"),
               "PrefabVersionUnsupported",
               "prefab version refused");
  malformed138(prefab(head +
                      "node root parent=- nested=- "
                      "mesh=- material=-\n"),
               "PrefabTruncated", "prefab missing end");
  malformed138(prefab(head +
                      "node root parent=- nested=- "
                      "mesh=-\nend\n"),
               "PrefabNodeMalformed",
               "prefab node field set refused");
  malformed138(prefab(head +
                      "node root parent=- nested=- "
                      "mesh=- material=-\n"
                      "node root parent=- nested=- "
                      "mesh=- material=-\nend\n"),
               "PrefabNodeDuplicate",
               "prefab duplicate node refused");
  malformed138(prefab(head +
                      "node root parent=root nested=- "
                      "mesh=- material=-\nend\n"),
               "PrefabParentSelf",
               "prefab parent self refused");
  malformed138(prefab(head +
                      "node root parent=- nested=- "
                      "mesh=- material=-\n"
                      "node arm parent=ghost nested=- "
                      "mesh=- material=-\nend\n"),
               "PrefabParentMissing",
               "prefab parent missing refused");
  malformed138(prefab(head +
                      "node a parent=b nested=- mesh=- "
                      "material=-\n"
                      "node b parent=a nested=- mesh=- "
                      "material=-\n"
                      "node root parent=- nested=- "
                      "mesh=- material=-\nend\n"),
               "PrefabParentCycle",
               "prefab parent cycle refused");
  malformed138(prefab(head +
                      "node a parent=- nested=- mesh=- "
                      "material=-\n"
                      "node b parent=- nested=- mesh=- "
                      "material=-\nend\n"),
               "PrefabRootCountInvalid",
               "prefab two roots refused");
  malformed138(prefab(head +
                      "node root parent=- nested=- "
                      "mesh=- material=-\n"
                      "ref root audio a.wav\n"
                      "ref root audio b.wav\nend\n"),
               "PrefabRefDuplicate",
               "prefab duplicate ref refused");
  malformed138(prefab(head +
                      "node root parent=- nested=- "
                      "mesh=- material=-\n"
                      "ref ghost audio a.wav\nend\n"),
               "PrefabRefNodeMissing",
               "prefab ref node missing refused");
  malformed138(prefab(head + "warp root\nend\n"),
               "PrefabRecordUnknown",
               "prefab unknown record refused");
  malformed138(prefab(head +
                      "node root parent=- nested=- "
                      "mesh=/abs.glb material=-\nend\n"),
               "PrefabRefInvalid",
               "prefab bad ref refused");

  auto scene = [](std::string text) {
    return source("scene_main",
                  "assets/scenes/main.wfscene",
                  std::move(text));
  };
  malformed138(scene("hello\n"), "SceneDocHeaderInvalid",
                 "scene-doc header refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=4\nname=x\nend\n"),
               "SceneDocVersionUnsupported",
               "scene-doc version refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=3\nname=x\n"),
               "SceneDocTruncated",
               "scene-doc truncated refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=3\nname=x\n"
                     "asset a1 kind=widget "
                     "path=assets/a.bin\nend\n"),
               "SceneDocAssetKindUnknown",
               "scene-doc asset kind refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=3\nname=x\n"
                     "asset a1 kind=mesh "
                     "path=assets/a.glb\n"
                     "asset a1 kind=mesh "
                     "path=assets/b.glb\nend\n"),
               "SceneDocAssetDuplicate",
               "scene-doc duplicate asset refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=1\nname=x\n"
                     "entity e1 parent=- visible=1 "
                     "pos=0,0,0 assets=- name=E\nend\n"),
               "SceneDocEntityMalformed",
               "scene-doc v1 with v2 field refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=3\nname=x\n"
                     "entity e1 parent=- layer=default "
                     "visible=1 pos=0,0 assets=- "
                     "refs=- name=E\nend\n"),
               "SceneDocPosInvalid",
               "scene-doc pos refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=3\nname=x\n"
                     "entity e1 parent=- layer=default "
                     "visible=1 pos=0,0,0 "
                     "assets=a1,a1 refs=- name=E\n"
                     "end\n"),
               "SceneDocAssetRefDuplicate",
               "scene-doc duplicate ref refused");
  malformed138(scene("shuttleforge-scene-doc\n"
                     "version=3\nname=x\n"
                     "portal p1 x=1\nend\n"),
               "SceneDocRecordUnknown",
               "scene-doc unknown record refused");

  auto json = [](std::string text) {
    return source("json_scene",
                  "assets/scenes/json.wfscene",
                  std::move(text));
  };
  malformed138(json("{\"format\":\"other\","
                    "\"schema_version\":1,\"objects\":[]}"),
               "SceneJsonFormatInvalid",
               "scene JSON format refused");
  malformed138(json("{\"format\":\"weftforge-scene\","
                    "\"schema_version\":2,\"objects\":[]}"),
               "SceneJsonVersionUnsupported",
               "scene JSON version refused");
  malformed138(json("{\"format\":\"weftforge-scene\","
                    "\"schema_version\":1}"),
               "SceneJsonObjectsInvalid",
               "scene JSON objects missing refused");
  malformed138(json("{\"format\":\"weftforge-scene\","
                    "\"format\":\"weftforge-scene\","
                    "\"schema_version\":1,\"objects\":[]}"),
               "JsonDuplicateKey",
               "scene JSON duplicate key refused");
  malformed138(json("{\"format\":\"weftforge-scene\","
                    "\"schema_version\":1,\"objects\":[]}"
                    " trailing"),
               "JsonTrailingContent",
               "scene JSON trailing refused");
  malformed138(json("{\"format\":\"weftforge-scene\","
                    "\"schema_version\":1,\"objects\":["
                    "{\"id\":\"o1\",\"components\":"
                    "{\"mesh\":{\"asset\":42}}}]}"),
               "SceneJsonAssetInvalid",
               "scene JSON asset type refused");
  malformed138(json("{\"format\":\"weftforge-scene\","
                    "\"schema_version\":1,\"objects\":["
                    "{\"id\":\"o1\",\"components\":"
                    "{\"mesh\":{}}}]}"),
               "SceneJsonAssetMissing",
               "scene JSON asset missing refused");
  malformed138(json("{\"format\":\"weftforge-scene\","
                    "\"schema_version\":1,\"objects\":["
                    "{\"components\":{}}]}"),
               "SceneJsonObjectIdInvalid",
               "scene JSON object id refused");
  malformed138(json("{\"format\":\"weftforge-scene\\q\","
                    "\"schema_version\":1,\"objects\":[]}"),
               "JsonStringEscapeInvalid",
               "scene JSON bad escape refused");
  std::string deep = "{\"format\":\"weftforge-scene\","
                     "\"schema_version\":1,\"objects\":[],"
                     "\"x\":";
  for (int i = 0; i < 80; ++i) deep += "[";
  for (int i = 0; i < 80; ++i) deep += "]";
  deep += "}";
  malformed138(json(deep), "JsonDepthExceeded",
               "scene JSON depth refused");

  // Batch-level refusals.
  ar::Graph137 graph = make_graph();
  check(contains(ax::extract138(nullptr, all_sources(),
                                nullptr),
                 "NullGraph"),
        "null graph refused");
  check(contains(ax::extract138(
                     &graph,
                     std::vector<ax::Source138>{},
                     nullptr),
                 "EmptyBatch"),
        "empty batch refused");
  std::vector<ax::Source138> dup_id = all_sources();
  dup_id.push_back(dup_id[0]);
  check(contains(ax::extract138(&graph, dup_id, nullptr),
                 "DuplicateSourceId"),
        "duplicate source id refused");
  check(contains(
            ax::extract138(
                &graph,
                std::vector<ax::Source138>{source(
                    "hero_mesh", "assets/meshes/hero.glb",
                    "binary")},
                nullptr),
            "UnsupportedSourceKind"),
        "binary source kind refused named");
  check(contains(
            ax::extract138(
                &graph,
                std::vector<ax::Source138>{source(
                    "hero_mesh",
                    "assets/materials/hero.wfmat",
                    "roughness=0.5\n")},
                nullptr),
            "SourceKindMismatch"),
        "source kind mismatch refused");
  check(contains(
            ax::extract138(
                &graph,
                std::vector<ax::Source138>{source(
                    "hero_mat",
                    "assets/materials/other.wfmat",
                    "roughness=0.5\n")},
                nullptr),
            "SourcePathMismatch"),
        "source path mismatch refused");
  check(contains(
            ax::extract138(
                &graph,
                std::vector<ax::Source138>{source(
                    "hero_mat",
                    "assets/materials/hero.wfmat",
                    "base_color_map="
                    "../../../etc/passwd.png\n")},
                nullptr),
            "ReferenceEscapesProject"),
        "escaping reference refused");
  check(graph.edges.empty(),
        "all batch refusals left graph untouched");
  ax::Parsed138 parsed;
  check(contains(ax::parse_source138(
                     source("hero_mat",
                            "assets/materials/hero.wfmat",
                            "roughness=0.5\n"),
                     nullptr),
                 "NullOutput"),
        "parse null output named");
}
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}



// ---- Headless frames ------------------------------
// Mirrored chrome around the real sections
// (EditorApp::frame needs an RHI device; this is
// not a captured EditorApp frame). The mount
// smoke below drives the real
// draw_content_browser with both sections inside.
struct Frame138 {
  ar::SectionState137 refs;
  ax::SectionState138 extract;
  ar::Probe137 refs_probe;
  ax::Probe138 extract_probe;
  Frame138() {
    refs.graph = make_graph();
    ax::Receipt138 receipt;
    const std::string error = ax::extract138(
        &refs.graph, all_sources(), &receipt);
    check(error.empty(), "frame fixture extraction");
    extract.last_receipt = receipt;
    extract.has_receipt = true;
    extract.extract_runs = 1;
    extract.last_status =
        "Extracted 16 edges from 4 text files "
        "(0 refused by name)";
  }
};

void render_frame138(Frame138& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  if (ImGui::BeginMainMenuBar()) {
    ImGui::TextUnformatted("File  Edit  View  Window");
    ImGui::EndMainMenuBar();
  }
  ImGui::SetNextWindowPos(ImVec2(16.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(700.0f, 930.0f));
  if (ImGui::Begin("Content Browser")) {
    ImGui::TextUnformatted("Content Browser");
    ImGui::SameLine();
    ImGui::TextDisabled("(11 entries, 11 registered)");
    ImGui::TextDisabled(
        "Content / assets (entry table mirrored "
        "as counts; sections below are real)");
    (void)ar::render_section137(&frame.refs,
                                &frame.refs_probe);
    (void)ax::render_section138(&frame.extract,
                                &frame.extract_probe);
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(732.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(532.0f, 930.0f));
  if (ImGui::Begin("Viewport")) {
    const ar::Summary137 summary =
        ar::summarize137(frame.refs.graph);
    ImGui::Text("extracted reference graph (data only):");
    ImGui::Text("  assets=%zu references=%zu",
                summary.nodes, summary.edges);
    ImGui::Text("  orphans=%zu dangling=%zu cycles=%zu",
                summary.orphans, summary.dangling,
                summary.cycles);
    for (const ar::EdgeRow137& row :
         ar::dangling_edges137(frame.refs.graph))
      ImGui::Text("  dangling %s",
                  ar::edge_text137(row).c_str());
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        at, ImVec2(at.x + 480.0f, at.y + 260.0f),
        IM_COL32(28, 28, 28, 255));
    draw->AddRect(at, ImVec2(at.x + 480.0f, at.y + 260.0f),
                  IM_COL32(74, 74, 74, 255));
    draw->AddText(ImVec2(at.x + 16.0f, at.y + 12.0f),
                  IM_COL32(242, 242, 242, 255),
                  "viewport mirror: graph is data only");
  }
  ImGui::End();
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "frame draw data");
}

void test_panels76_mount(UiContext& ui) {
  p76::ContentState state;
  state.asset_refs.graph = make_graph();
  ax::Receipt138 receipt;
  check(ax::extract138(&state.asset_refs.graph,
                       all_sources(), &receipt)
            .empty(),
        "mount fixture extraction");
  state.asset_extract.last_receipt = receipt;
  state.asset_extract.has_receipt = true;
  std::vector<shell::ContentEntry> entries;
  for (const auto& entry : state.asset_refs.graph.nodes) {
    shell::ContentEntry made;
    made.path = entry.second.path;
    made.kind = shell::classify_asset(entry.second.path);
    made.size_bytes = 1024;
    made.registered = true;
    entries.push_back(made);
  }
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(ImVec2(760.0f, 760.0f));
  const p76::ContentResult result =
      p76::draw_content_browser(
          "Content Browser###content_import", &state,
          entries);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "draw_content_browser with extract section");
  check(result.asset_extract.error.empty() &&
            result.asset_extract.has_receipt &&
            result.asset_refs.dangling_shown == 5 &&
            result.asset_refs.orphans_shown == 2,
        "extract section inside Content Browser");
  check(state.asset_refs.graph.edges.size() == 16,
        "mount frame did not mutate graph");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1000;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  test_panels76_mount(ui);

  Frame138 frame;
  frame.refs.selected_id = "hero_mat";
  render_frame138(frame, ui, width, height);
  check(frame.extract_probe.drawn &&
            frame.extract_probe.title ==
                "Asset edge extraction" &&
            contains(frame.extract_probe.footer,
                     "edges_added=16") &&
            contains(frame.extract_probe.footer,
                     "binary_extraction=NOT_DONE"),
        "extract section drawn with receipt footer");
  check(contains(frame.refs_probe.footer, "dangling=5") &&
            contains(frame.refs_probe.footer,
                     "orphans=2"),
        "refs section footer after extraction");
  const std::vector<std::uint8_t> en_image =
      capture("assetextract138_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.extract_probe.footer.c_str());

  // Removing hero_tex turns its extracted edge
  // into a named dangling row in a frame.
  check(ar::remove_node137(&frame.refs.graph, "hero_tex")
            .empty(),
        "frame remove hero_tex");
  render_frame138(frame, ui, width, height);
  check(contains(frame.refs_probe.footer, "dangling=6"),
        "extracted dangling rows drawn named");
  (void)capture("assetextract138_en_dangling.png");

  // A malformed source refusal stands named in
  // the extraction section; previous edges stand.
  const std::string refusal = ax::extract138(
      &frame.refs.graph,
      std::vector<ax::Source138>{source(
          "hero_mat", "assets/materials/hero.wfmat",
          "bogus_field=1\n")},
      nullptr);
  check(contains(refusal, "MaterialFieldUnknown"),
        "frame malformed refusal named");
  frame.extract.failed_sources = 1;
  frame.extract.last_error = refusal;
  frame.extract.last_status =
      "Extracted 0 edges from 0 text files "
      "(1 refused by name)";
  render_frame138(frame, ui, width, height);
  check(frame.refs.graph.edges.size() == 16,
        "refused extraction kept previous edges");
  (void)capture("assetextract138_en_refused.png");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance138-20261227";
  test_verdict_and_extract();
  test_parse_details();
  test_malformed();
  test_frames(dir);
  std::printf("editor138 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
