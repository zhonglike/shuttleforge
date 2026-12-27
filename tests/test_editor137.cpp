// 137th cut B group: asset reference graph data
// layer (editor_assetrefs137.h, mounted as a
// section of the existing Content Browser panel
// in panels76 draw_content_browser). Covers:
//   - registration verdict: section of the
//     Content Browser, not a new panel --
//     registry stays 68, i18n table 114, mounted
//     in EditorApp through draw_content_browser
//     with the manifest node sync;
//   - in/out edge queries (who references whom)
//     with source locations and named dangling
//     states, transitive dependencies/dependents;
//   - orphan assets (no in-edge from an existing
//     node, not entry), cycle detection with
//     named closed paths incl. self-loops and
//     the truncation cap, dangling rows kept;
//   - transactions: add/remove node/edge, set
//     entry, all-or-nothing batch, manifest
//     sync; duplicate/missing/invalid/empty/null
//     refusals are named and leave the graph
//     byte-identical; receipts count edges a
//     removal left dangling;
//   - strict serialization round-trip (escaped
//     fields, dangling edges kept) and named
//     refusal of malformed text with the output
//     graph untouched;
//   - panels76 mount smoke: the real
//     draw_content_browser submits vertices with
//     the section inside;
//   - headless whole-window frames CPU-
//     rasterized to PNG evidence (mirrored
//     chrome around the real section): injected
//     Refs click selects an asset and shows its
//     referrers/references, a node removal
//     leaves named dangling rows standing.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the evidence mirrors the
// editor chrome around the real section, not a
// captured EditorApp frame; the EditorApp mount
// itself is verified by editor_app.cpp
// syntax-only -Werror plus the
// draw_content_browser smoke here, not by a
// running editor. No importer extracts edges
// from asset files yet (edge_extraction
// NOT_DONE). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the
// editor core document sources and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor137.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance137-20261227).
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

#include "weftforge/editor/editor_assetrefs137.h"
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
namespace p76 = wf::editor::panels76;
namespace rc = wf::editor::recent118;
namespace shell = wf::editor::shell;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

// ---- Fixture --------------------------------------
// scene_main (entry) -> hero_mesh -> hero_mat ->
// hero_tex / shared_tex / missing_tex (dangling
// to); ghost_mat -> hero_tex (dangling from);
// cycle_a <-> cycle_b; self_loop -> itself;
// orphan_tex referenced by nobody.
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
ar::Edge137 edge(const char* from, const char* to,
                 const char* relation, const char* source) {
  ar::Edge137 made;
  made.from_id = from;
  made.to_id = to;
  made.relation = relation;
  made.source_location = source;
  return made;
}

ar::Graph137 make_graph() {
  ar::Graph137 graph;
  const ar::Node137 nodes[] = {
      node("scene_main", "assets/scenes/main.wfscene",
           "scene", true, "scene_reference"),
      node("hero_mesh", "assets/meshes/hero.glb", "mesh"),
      node("hero_mat", "assets/materials/hero.wfmat",
           "material"),
      node("hero_tex", "assets/textures/hero.png",
           "texture"),
      node("shared_tex", "assets/textures/shared.png",
           "texture"),
      node("orphan_tex", "assets/textures/unused.png",
           "texture"),
      node("cycle_a", "assets/materials/cycle_a.wfmat",
           "material"),
      node("cycle_b", "assets/materials/cycle_b.wfmat",
           "material"),
      node("self_loop", "assets/scripts/self.aicl",
           "script"),
  };
  for (const ar::Node137& made : nodes)
    check(ar::add_node137(&graph, made).empty(),
          "fixture node added");
  const ar::Edge137 edges[] = {
      edge("scene_main", "hero_mesh", "uses_mesh",
           "assets/scenes/main.wfscene:objects/Hero/mesh"),
      edge("hero_mesh", "hero_mat", "uses_material",
           "assets/meshes/hero.glb:materials[0]"),
      edge("hero_mat", "hero_tex", "uses_texture",
           "assets/materials/hero.wfmat:base_color_map"),
      edge("hero_mat", "shared_tex", "uses_texture",
           "assets/materials/hero.wfmat:roughness_map"),
      edge("hero_mat", "missing_tex", "uses_texture",
           "assets/materials/hero.wfmat:normal_map"),
      edge("ghost_mat", "hero_tex", "uses_texture",
           "assets/materials/ghost.wfmat:base_color_map"),
      edge("cycle_a", "cycle_b", "uses_material",
           "assets/materials/cycle_a.wfmat:parent"),
      edge("cycle_b", "cycle_a", "uses_material",
           "assets/materials/cycle_b.wfmat:parent"),
      edge("self_loop", "self_loop", "includes",
           "assets/scripts/self.aicl:line3"),
  };
  for (const ar::Edge137& made : edges)
    check(ar::add_edge137(&graph, made).empty(),
          "fixture edge added");
  return graph;
}

std::string serialized(const ar::Graph137& graph) {
  std::string text;
  check(ar::serialize137(graph, &text).empty(),
        "serialize ok");
  return text;
}

void test_verdict_and_queries() {
  check(!ar::kRealWindowVerified &&
            !ar::kRealClickVerified &&
            !ar::kGpuUploadVerified &&
            !ar::kEdgeExtractionDone &&
            ar::kEditorAppMounted &&
            !ar::kRegisteredAsPanel &&
            ar::kEmbeddedInContentBrowser &&
            ar::kAppPanelCount137 == 68 &&
            !ar::kA3Authorized && !ar::kBeyondUeClaimed,
        "137 verdict constants");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");

  const ar::Graph137 graph = make_graph();
  check(ar::validate_graph137(graph).empty(),
        "fixture graph valid");
  const ar::Summary137 summary = ar::summarize137(graph);
  check(summary.nodes == 9 && summary.edges == 9 &&
            summary.entry_nodes == 1 &&
            summary.orphans == 1 && summary.dangling == 2 &&
            summary.cycles == 2 && !summary.cycles_truncated,
        "summary 9/9 entry1 orphan1 dangling2 cycles2");
  const std::string described = ar::describe137(graph);
  check(contains(described, "registry=68") &&
            contains(described, "panel=0") &&
            contains(described, "mounted=1") &&
            contains(described, "edge_extraction=text_138_binary_NOT_DONE") &&
            contains(described, "real_window=NOT_VERIFIED") &&
            contains(described, "gpu=NOT_VERIFIED"),
        "describe caliber line");

  // Who references hero_tex: hero_mat + ghost_mat.
  const ar::Query137 in = ar::in_edges137(graph, "hero_tex");
  check(in.ok() && in.node_exists && in.rows.size() == 2,
        "in_edges hero_tex 2 rows");
  check(in.rows[0].edge.from_id == "ghost_mat" &&
            in.rows[0].state ==
                ar::EdgeState137::DanglingFrom &&
            in.rows[0].from_path.empty() &&
            in.rows[0].to_path == "assets/textures/hero.png",
        "ghost referrer dangling_from named");
  check(in.rows[1].edge.from_id == "hero_mat" &&
            in.rows[1].state == ar::EdgeState137::Ok &&
            contains(ar::edge_text137(in.rows[1]),
                     "assets/materials/hero.wfmat -> "
                     "assets/textures/hero.png "
                     "[uses_texture] at "
                     "assets/materials/hero.wfmat:"
                     "base_color_map"),
        "hero_mat referrer row text with source");
  check(contains(ar::edge_text137(in.rows[0]),
                 "(dangling_from)"),
        "dangling row text tagged");

  // What hero_mat references: 3 rows, one dangling.
  const ar::Query137 out = ar::out_edges137(graph, "hero_mat");
  check(out.ok() && out.rows.size() == 3,
        "out_edges hero_mat 3 rows");
  check(out.rows[2].edge.to_id == "shared_tex" ||
            out.rows[0].edge.to_id == "hero_tex",
        "out_edges sorted by target");
  bool saw_missing = false;
  for (const ar::EdgeRow137& row : out.rows)
    if (row.edge.to_id == "missing_tex")
      saw_missing =
          row.state == ar::EdgeState137::DanglingTo &&
          row.to_path.empty();
  check(saw_missing, "missing_tex dangling_to named");

  // Querying a missing id stands, not an error.
  const ar::Query137 ghost =
      ar::in_edges137(graph, "missing_tex");
  check(ghost.ok() && !ghost.node_exists &&
            ghost.rows.size() == 1,
        "missing target query rows stand");
  check(!ar::in_edges137(graph, "").ok(),
        "empty query id named refusal");

  // Transitive closures exclude dangling endpoints.
  std::vector<std::string> ids;
  check(ar::dependencies137(graph, "scene_main", &ids)
                .ok() &&
            ids.size() == 4 && ids[0] == "hero_mat" &&
            ids[1] == "hero_mesh" && ids[2] == "hero_tex" &&
            ids[3] == "shared_tex",
        "dependencies of scene_main");
  check(ar::dependents137(graph, "hero_tex", &ids).ok() &&
            ids.size() == 3 && ids[0] == "hero_mat" &&
            ids[1] == "hero_mesh" && ids[2] == "scene_main",
        "dependents of hero_tex exclude ghost");
  check(ar::dependencies137(graph, "cycle_a", &ids).ok() &&
            ids.size() == 1 && ids[0] == "cycle_b",
        "closure inside cycle excludes start");
  check(contains(
            ar::dependencies137(graph, "nope", &ids).error,
            "NodeMissing"),
        "closure missing node named");
  check(contains(
            ar::dependencies137(graph, "hero_tex", nullptr)
                .error,
            "NullOutput"),
        "closure null output named");

  // Node rows: counts + orphan flag.
  const std::vector<ar::NodeRow137> rows =
      ar::node_rows137(graph);
  check(rows.size() == 9, "node rows 9");
  for (const ar::NodeRow137& row : rows) {
    if (row.node.id == "hero_tex")
      check(row.in_count == 1 && row.out_count == 0 &&
                !row.orphan,
            "hero_tex in=1 (ghost not counted)");
    if (row.node.id == "scene_main")
      check(row.in_count == 0 && !row.orphan &&
                row.node.entry,
            "entry root is not orphan");
    if (row.node.id == "orphan_tex")
      check(row.orphan && row.in_count == 0,
            "orphan_tex flagged");
    if (row.node.id == "self_loop")
      check(row.in_count == 1 && !row.orphan,
            "self-loop counts as in-edge");
  }
  const std::vector<ar::Node137> orphans =
      ar::orphans137(graph);
  check(orphans.size() == 1 &&
            orphans[0].id == "orphan_tex",
        "orphans list exact");
  const std::vector<ar::EdgeRow137> dangling =
      ar::dangling_edges137(graph);
  check(dangling.size() == 2, "dangling rows kept 2");
}

void test_cycles() {
  const ar::Graph137 graph = make_graph();
  const ar::Cycles137 found = ar::cycles137(graph);
  check(found.cycles.size() == 2 && !found.truncated,
        "two cycles found");
  check(found.cycles[0].text ==
                "cycle_a -> cycle_b -> cycle_a" &&
            found.cycles[0].path.size() == 3 &&
            found.cycles[0].path.front() ==
                found.cycles[0].path.back(),
        "pair cycle named closed path");
  check(found.cycles[1].text == "self_loop -> self_loop",
        "self-loop cycle named");
  const ar::Cycles137 capped = ar::cycles137(graph, 1);
  check(capped.cycles.size() == 1 && capped.truncated,
        "cycle cap truncates with flag");
  ar::Graph137 acyclic;
  check(ar::add_node137(&acyclic,
                        node("a", "assets/a.png", "texture"))
            .empty() &&
            ar::add_node137(
                &acyclic, node("b", "assets/b.png", "texture"))
                .empty() &&
            ar::add_edge137(
                &acyclic,
                edge("a", "b", "uses_texture", "assets/a.png:x"))
                .empty(),
        "acyclic fixture");
  check(ar::cycles137(acyclic).cycles.empty(),
        "acyclic graph no cycles");
  // Longer ring canonical rotation.
  ar::Graph137 ring;
  for (const char* id : {"c_node", "a_node", "b_node"})
    check(ar::add_node137(
              &ring,
              node(id, (std::string("assets/") + id + ".png")
                           .c_str(),
                   "texture"))
              .empty(),
          "ring node");
  check(ar::add_edge137(&ring, edge("c_node", "a_node",
                                    "uses_texture", "s:1"))
                .empty() &&
            ar::add_edge137(&ring, edge("a_node", "b_node",
                                        "uses_texture", "s:2"))
                .empty() &&
            ar::add_edge137(&ring, edge("b_node", "c_node",
                                        "uses_texture", "s:3"))
                .empty(),
        "ring edges");
  const ar::Cycles137 ring_cycles = ar::cycles137(ring);
  check(ring_cycles.cycles.size() == 1 &&
            ring_cycles.cycles[0].text ==
                "a_node -> b_node -> c_node -> a_node",
        "ring canonical rotation smallest first");
}

void test_transactions() {
  ar::Graph137 graph = make_graph();
  const std::string before = serialized(graph);
  const auto refused = [&](const std::string& error,
                           const char* name,
                           const char* what) {
    check(contains(error, name) &&
              contains(error, "unchanged=true") &&
              serialized(graph) == before,
          what);
  };
  refused(ar::add_node137(&graph, node("hero_tex",
                                       "assets/other.png",
                                       "texture")),
          "NodeIdDuplicate", "duplicate id refused intact");
  refused(ar::add_node137(&graph,
                          node("new_tex",
                               "assets/textures/hero.png",
                               "texture")),
          "NodePathDuplicate", "duplicate path refused intact");
  refused(ar::add_node137(&graph, node("bad id",
                                       "assets/x.png",
                                       "texture")),
          "NodeIdInvalid", "bad id refused intact");
  refused(ar::add_node137(&graph, node("x", "../escape.png",
                                       "texture")),
          "NodePathInvalid", "escaping path refused intact");
  refused(ar::add_node137(&graph, node("x", "assets/x.png",
                                       "widget")),
          "NodeKindUnknown", "unknown kind refused intact");
  refused(ar::add_node137(&graph,
                          node("x", "assets/x.png", "texture",
                               true, "")),
          "EntryReasonMissing",
          "entry without reason refused intact");
  refused(ar::remove_node137(&graph, "nope"), "NodeMissing",
          "remove missing node refused intact");
  refused(ar::add_edge137(
              &graph, edge("hero_mat", "hero_tex",
                           "uses_texture",
                           "assets/materials/hero.wfmat:"
                           "base_color_map")),
          "EdgeDuplicate", "duplicate edge refused intact");
  refused(ar::add_edge137(&graph,
                          edge("hero_mat", "hero_tex",
                               "Uses Texture", "s:1")),
          "EdgeRelationInvalid",
          "bad relation refused intact");
  refused(ar::add_edge137(
              &graph, edge("hero_mat", "hero_tex",
                           "uses_texture", "")),
          "EdgeSourceLocationInvalid",
          "empty source refused intact");
  refused(ar::remove_edge137(
              &graph, edge("hero_mat", "shared_tex",
                           "uses_texture", "elsewhere:1")),
          "EdgeMissing", "remove missing edge refused intact");
  refused(ar::set_entry137(&graph, "nope", true, "root"),
          "NodeMissing", "set entry missing refused intact");
  refused(ar::set_entry137(&graph, "scene_main", true,
                           "scene_reference"),
          "EntryUnchangedRefused",
          "entry unchanged refused intact");
  refused(ar::set_entry137(&graph, "orphan_tex", true, ""),
          "EntryReasonMissing",
          "entry no reason refused intact");
  refused(ar::batch137(&graph, {}), "EmptyBatchRefused",
          "empty batch refused intact");
  check(contains(ar::add_node137(nullptr, node("x",
                                               "assets/x.png",
                                               "texture")),
                 "NullGraph"),
        "null graph named");

  // Batch rollback: second op refuses, first undone.
  std::vector<ar::Op137> ops;
  ar::Op137 add;
  add.kind = ar::OpKind137::AddNode;
  add.node = node("batch_tex", "assets/textures/batch.png",
                  "texture");
  ops.push_back(add);
  ar::Op137 bad;
  bad.kind = ar::OpKind137::RemoveNode;
  bad.id = "nope";
  ops.push_back(bad);
  const std::string batch_error = ar::batch137(&graph, ops);
  check(contains(batch_error, "BatchRefused") &&
            contains(batch_error, "op=1") &&
            ar::find_node137(graph, "batch_tex") == nullptr &&
            serialized(graph) == before,
        "batch all-or-nothing rollback");

  // Batch success across op kinds.
  ops.pop_back();
  ar::Op137 link;
  link.kind = ar::OpKind137::AddEdge;
  link.edge = edge("hero_mat", "batch_tex", "uses_texture",
                   "assets/materials/hero.wfmat:detail_map");
  ops.push_back(link);
  ar::Op137 mark;
  mark.kind = ar::OpKind137::SetEntry;
  mark.id = "orphan_tex";
  mark.entry = true;
  mark.entry_reason = "kept_for_later";
  ops.push_back(mark);
  ar::Receipt137 receipt;
  check(ar::batch137(&graph, ops, &receipt).empty() &&
            receipt.scope == "batch" &&
            receipt.nodes_before == 9 &&
            receipt.nodes_after == 10 &&
            receipt.edges_after == 10,
        "batch commit receipt");
  check(ar::orphans137(graph).empty(),
        "entry mark clears orphan");
  check(ar::set_entry137(&graph, "orphan_tex", false, "")
            .empty() &&
            ar::orphans137(graph).size() == 1,
        "entry clear restores orphan");

  // Dangling edge add stands with receipt flag.
  ar::Receipt137 edge_receipt;
  check(ar::add_edge137(&graph,
                        edge("hero_mat", "future_tex",
                             "uses_texture",
                             "assets/materials/hero.wfmat:"
                             "future_map"),
                        &edge_receipt)
                .empty() &&
            edge_receipt.edge_dangling &&
            edge_receipt.newly_dangling == 1,
        "dangling edge add receipt");
  check(ar::remove_edge137(
            &graph, edge("hero_mat", "future_tex",
                         "uses_texture",
                         "assets/materials/hero.wfmat:"
                         "future_map"))
            .empty(),
        "dangling edge removable");

  // Node removal leaves edges dangling, named.
  ar::Receipt137 remove_receipt;
  check(ar::remove_node137(&graph, "hero_tex",
                           &remove_receipt)
                .empty() &&
            remove_receipt.newly_dangling == 1 &&
            remove_receipt.edges_after ==
                remove_receipt.edges_before,
        "remove node keeps edges, newly dangling 1");
  const ar::Query137 in = ar::in_edges137(graph, "hero_tex");
  check(in.ok() && !in.node_exists && in.rows.size() == 2 &&
            in.rows[0].state ==
                ar::EdgeState137::DanglingBoth &&
            in.rows[1].state == ar::EdgeState137::DanglingTo,
        "removed node edges stand dangling named");
}

void test_sync() {
  ar::Graph137 graph = make_graph();
  // Manifest sync: hero_tex gone, new_tex arrives,
  // entry flags refreshed; edges preserved.
  std::vector<ar::Node137> nodes;
  for (const auto& entry : graph.nodes)
    if (entry.first != "hero_tex") nodes.push_back(entry.second);
  nodes.push_back(node("new_tex", "assets/textures/new.png",
                       "texture"));
  ar::Receipt137 receipt;
  check(ar::sync_nodes137(&graph, nodes, &receipt).empty() &&
            receipt.scope == "sync" &&
            receipt.sync_added == 1 &&
            receipt.sync_removed == 1 &&
            receipt.sync_kept == 8 &&
            receipt.newly_dangling == 1 &&
            graph.edges.size() == 9,
        "sync receipt added/removed/kept, edges kept");
  const std::string before = serialized(graph);
  std::vector<ar::Node137> dup = nodes;
  dup.push_back(nodes[0]);
  const std::string error = ar::sync_nodes137(&graph, dup);
  check(contains(error, "NodeIdDuplicate") &&
            serialized(graph) == before,
        "sync duplicate refused intact");
  check(ar::sync_nodes137(&graph, {}).empty() &&
            graph.nodes.empty() && graph.edges.size() == 9 &&
            ar::dangling_edges137(graph).size() == 9,
        "sync to empty leaves all edges dangling named");
}

void test_serialization() {
  ar::Graph137 graph = make_graph();
  // Fields needing escapes: spaces and colon.
  check(ar::add_node137(&graph,
                        node("spaced",
                             "assets/textures/my tex.png",
                             "texture", true,
                             "kept by hand"))
            .empty() &&
            ar::add_edge137(&graph,
                            edge("hero_mat", "spaced",
                                 "uses_texture",
                                 "assets/materials/hero.wfmat:"
                                 "detail map:1"))
                .empty(),
        "escaped fixture rows");
  const std::string text = serialized(graph);
  check(contains(text, "shuttleforge-assetrefs137 v1\n") &&
            contains(text, "my%20tex.png") &&
            contains(text, "kept%20by%20hand") &&
            contains(text, "detail%20map%3A1"),
        "canonical escaped text");
  ar::Graph137 parsed;
  check(ar::parse137(text, &parsed).empty() &&
            parsed == graph &&
            serialized(parsed) == text,
        "round-trip exact incl dangling edges");
  ar::Graph137 empty;
  ar::Graph137 empty_parsed = graph;
  check(ar::parse137(serialized(empty), &empty_parsed)
                .empty() &&
            empty_parsed.nodes.empty() &&
            empty_parsed.edges.empty(),
        "empty graph round-trip");

  const ar::Graph137 sentinel = make_graph();
  const auto malformed = [&](const std::string& bad,
                             const char* name,
                             const char* what) {
    ar::Graph137 out = sentinel;
    const std::string error = ar::parse137(bad, &out);
    check(contains(error, name) && out == sentinel, what);
  };
  malformed("", "ParseShapeRefused", "empty text refused");
  malformed("shuttleforge-assetrefs137 v1", "ParseShapeRefused",
            "no final newline refused");
  malformed("other v1\nend 0 0\n", "ParseHeaderRefused",
            "bad header refused");
  malformed("shuttleforge-assetrefs137 v1\r\nend 0 0\r\n",
            "ParseShapeRefused", "CRLF refused");
  malformed("shuttleforge-assetrefs137 v1\n\nend 0 0\n",
            "ParseBlankLineRefused", "blank line refused");
  malformed("shuttleforge-assetrefs137 v1\nwat 1\nend 0 0\n",
            "ParseUnknownLineRefused", "unknown line refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a texture 0 assets/a.png\nend 1 0\n",
            "ParseNodeFieldCountRefused",
            "node field count refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a texture 2 assets/a.png -\nend 1 0\n",
            "ParseEntryFlagRefused", "entry flag refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a texture 1 assets/a.png -\nend 1 0\n",
            "ParseEntryReasonRefused",
            "entry dash reason refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a texture 0 assets/a.png reason\nend 1 0\n",
            "ParseEntryReasonRefused",
            "non-entry reason refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node b texture 0 assets/b.png -\n"
            "node a texture 0 assets/a.png -\nend 2 0\n",
            "ParseNodeOrderRefused", "node order refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a widget 0 assets/a.png -\nend 1 0\n",
            "ParseNodeRefused", "unknown kind refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a texture 0 assets/a.png -\n"
            "node b texture 0 assets/a.png -\nend 2 0\n",
            "ParseNodeRefused", "duplicate path refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a%2G texture 0 assets/a.png -\nend 1 0\n",
            "ParseEscapeRefused", "bad escape refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node %61 texture 0 assets/a.png -\nend 1 0\n",
            "ParseEscapeRefused",
            "escaped safe byte refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a  texture 0 assets/a.png -\nend 1 0\n",
            "ParseFieldSpacingRefused", "double space refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "edge a b uses_texture s%3A1\n"
            "node a texture 0 assets/a.png -\nend 1 1\n",
            "ParseNodeAfterEdgeRefused",
            "node after edge refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "edge b a uses_texture s%3A1\n"
            "edge a b uses_texture s%3A2\nend 0 2\n",
            "ParseEdgeOrderRefused", "edge order refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "edge a b uses_texture s%3A1\n"
            "edge a b uses_texture s%3A1\nend 0 2\n",
            "ParseEdgeOrderRefused", "duplicate edge refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "edge a b UsesTexture s%3A1\nend 0 1\n",
            "ParseEdgeRefused", "bad relation refused");
  malformed("shuttleforge-assetrefs137 v1\nend 1 0\n",
            "ParseCountMismatchRefused",
            "count mismatch refused");
  malformed("shuttleforge-assetrefs137 v1\nend 01 0\n",
            "ParseEndCountRefused", "leading zero refused");
  malformed("shuttleforge-assetrefs137 v1\n"
            "node a texture 0 assets/a.png -\n",
            "ParseMissingEndRefused", "missing end refused");
  malformed("shuttleforge-assetrefs137 v1\nend 0 0\n"
            "node a texture 0 assets/a.png -\n",
            "ParseTrailingContentRefused",
            "trailing content refused");
  check(contains(ar::parse137(text, nullptr), "NullOutput"),
        "parse null output named");
  std::string out_text = "keep";
  ar::Graph137 broken;
  broken.nodes["x"] = node("y", "assets/y.png", "texture");
  check(contains(ar::serialize137(broken, &out_text),
                 "NodeKeyMismatch") &&
            out_text == "keep",
        "serialize invalid graph refused intact");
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
// Mirrored chrome around the real section
// (EditorApp::frame needs an RHI device; this is
// not a captured EditorApp frame). The mount
// smoke below drives the real
// draw_content_browser with the section inside.
struct Frame137 {
  ar::SectionState137 state;
  ar::Probe137 probe;
  Frame137() { state.graph = make_graph(); }
};

void render_frame137(Frame137& frame, UiContext& ui,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  ui.begin_frame(events, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  if (ImGui::BeginMainMenuBar()) {
    ImGui::TextUnformatted("File  Edit  View  Window");
    ImGui::EndMainMenuBar();
  }
  ImGui::SetNextWindowPos(ImVec2(16.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(700.0f, 730.0f));
  if (ImGui::Begin("Content Browser")) {
    ImGui::TextUnformatted("Content Browser");
    ImGui::SameLine();
    ImGui::TextDisabled("(9 entries, 9 registered)");
    ImGui::TextDisabled("Content / assets");
    for (const auto& entry : frame.state.graph.nodes)
      ImGui::Text("  %s [%s]", entry.second.path.c_str(),
                  entry.second.kind.c_str());
    (void)ar::render_section137(&frame.state, &frame.probe);
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(732.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(532.0f, 730.0f));
  if (ImGui::Begin("Viewport")) {
    const ar::Summary137 summary =
        ar::summarize137(frame.state.graph);
    ImGui::Text("reference graph (data only):");
    ImGui::Text("  assets=%zu references=%zu",
                summary.nodes, summary.edges);
    ImGui::Text("  orphans=%zu dangling=%zu cycles=%zu",
                summary.orphans, summary.dangling,
                summary.cycles);
    for (const ar::Node137& orphan :
         ar::orphans137(frame.state.graph))
      ImGui::Text("  orphan %s", orphan.path.c_str());
    for (const ar::Cycle137& cycle :
         ar::cycles137(frame.state.graph).cycles)
      ImGui::Text("  cycle %s", cycle.text.c_str());
    for (const ar::EdgeRow137& row :
         ar::dangling_edges137(frame.state.graph))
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

wf::WindowEvent mouse_move(float x, float y) {
  wf::WindowEvent event;
  event.type = wf::WindowEventType::MouseMoved;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}
wf::WindowEvent mouse_button(bool pressed, float x, float y) {
  wf::WindowEvent event;
  event.type = pressed
                   ? wf::WindowEventType::MouseButtonPressed
                   : wf::WindowEventType::MouseButtonReleased;
  event.button = wf::MouseButton::Left;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}

void click_at137(Frame137& frame, UiContext& ui, float x,
                 float y, int width, int height) {
  std::vector<wf::WindowEvent> move;
  move.push_back(mouse_move(x, y));
  render_frame137(frame, ui, move, width, height);
  std::vector<wf::WindowEvent> press;
  press.push_back(mouse_move(x, y));
  press.push_back(mouse_button(true, x, y));
  render_frame137(frame, ui, press, width, height);
  std::vector<wf::WindowEvent> release;
  release.push_back(mouse_move(x, y));
  release.push_back(mouse_button(false, x, y));
  render_frame137(frame, ui, release, width, height);
}

void test_panels76_mount(UiContext& ui) {
  p76::ContentState state;
  state.asset_refs.graph = make_graph();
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
        "draw_content_browser with refs section vertices");
  check(result.asset_refs.nodes_shown == 9 &&
            result.asset_refs.orphans_shown == 1 &&
            result.asset_refs.cycles_shown == 2 &&
            result.asset_refs.dangling_shown == 2 &&
            result.asset_refs.error.empty(),
        "section inside Content Browser rows");
  check(state.asset_refs.graph.nodes.size() == 9,
        "mount frame did not mutate graph");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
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

  Frame137 frame;
  render_frame137(frame, ui, {}, width, height);
  check(frame.probe.drawn && frame.probe.rows.size() == 9,
        "refs section drawn with 9 node rows");
  check(contains(frame.probe.footer, "orphans=1") &&
            contains(frame.probe.footer, "dangling=2") &&
            contains(frame.probe.footer, "cycles=2") &&
            contains(frame.probe.footer, "registry=68"),
        "section footer standing");
  const std::vector<std::uint8_t> en_image =
      capture("assetrefs137_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.probe.footer.c_str());

  // Injected click on hero_mat's Refs button.
  ar::RowProbe137 hero_row;
  for (const ar::RowProbe137& row : frame.probe.rows)
    if (row.id == "hero_mat") hero_row = row;
  check(hero_row.select_x1 > hero_row.select_x0,
        "hero_mat row probe rect");
  click_at137(frame, ui,
              (hero_row.select_x0 + hero_row.select_x1) * 0.5f,
              (hero_row.select_y0 + hero_row.select_y1) * 0.5f,
              width, height);
  check(frame.state.selected_id == "hero_mat" &&
            frame.state.last_error.empty() &&
            contains(frame.state.last_status, "hero.wfmat"),
        "injected Refs click selected hero_mat");
  render_frame137(frame, ui, {}, width, height);
  (void)capture("assetrefs137_en_selected.png");

  // Removing hero_tex leaves its references
  // standing as named dangling rows in a frame.
  check(ar::remove_node137(&frame.state.graph, "hero_tex")
            .empty(),
        "frame remove hero_tex");
  render_frame137(frame, ui, {}, width, height);
  check(contains(frame.probe.footer, "dangling=3") &&
            frame.probe.rows.size() == 8,
        "dangling rows drawn named after removal");
  (void)capture("assetrefs137_en_dangling.png");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance137-20261227";
  test_verdict_and_queries();
  test_cycles();
  test_transactions();
  test_sync();
  test_serialization();
  test_frames(dir);
  std::printf("editor137 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
