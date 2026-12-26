// Fifty-second cut: editor GUI step 2 -- ImGui docking branch,
// panel adapters over real ECS/document/manifest/console data,
// headless DockSpace frame, font atlas anti-aliasing evidence.
// Own main, single TU. Real-window GUI NOT_VERIFIED (no DISPLAY);
// the ImGui frame below is CPU draw-data only, no GPU present.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"
#include "weftforge/editor/editor_panels_data.h"
#include "weftforge/editor/editor_shell.h"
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
bool has_row(const std::vector<wf::editor::shell::PropertyRow>& rows,
             const std::string& category, const std::string& name,
             const std::string& value_part) {
  for (const auto& r : rows)
    if (r.category == category && r.name == name &&
        r.value.find(value_part) != std::string::npos)
      return true;
  return false;
}

// Software-rasterize ImDrawData triangles sampling the font
// atlas alpha (bilinear), white text on black. Returns
// {covered pixels, intermediate-gray pixels}.
struct RasterStats {
  long covered = 0;
  long intermediate = 0;
};
RasterStats rasterize_text(ImDrawData* dd, const unsigned char* atlas,
                           int atlas_w, int atlas_h, int fb_w,
                           int fb_h) {
  std::vector<float> fb(static_cast<std::size_t>(fb_w * fb_h), 0.0f);
  auto sample = [&](float u, float v) {
    const float x = std::clamp(u * atlas_w - 0.5f, 0.0f,
                               static_cast<float>(atlas_w - 1));
    const float y = std::clamp(v * atlas_h - 0.5f, 0.0f,
                               static_cast<float>(atlas_h - 1));
    const int x0 = static_cast<int>(x), y0 = static_cast<int>(y);
    const int x1 = std::min(x0 + 1, atlas_w - 1);
    const int y1 = std::min(y0 + 1, atlas_h - 1);
    const float fx = x - x0, fy = y - y0;
    auto alpha = [&](int px, int py) {
      return atlas[(static_cast<std::size_t>(py * atlas_w + px)) * 4 +
                   3] /
             255.0f;
    };
    return (alpha(x0, y0) * (1 - fx) + alpha(x1, y0) * fx) * (1 - fy) +
           (alpha(x0, y1) * (1 - fx) + alpha(x1, y1) * fx) * fy;
  };
  for (int n = 0; n < dd->CmdListsCount; ++n) {
    const ImDrawList* list = dd->CmdLists[n];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      for (unsigned int i = 0; i + 2 < cmd.ElemCount; i += 3) {
        const ImDrawVert* v[3];
        for (int k = 0; k < 3; ++k)
          v[k] = &list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + i +
                                                  k] +
                                  cmd.VtxOffset];
        const float minx = std::min({v[0]->pos.x, v[1]->pos.x, v[2]->pos.x});
        const float maxx = std::max({v[0]->pos.x, v[1]->pos.x, v[2]->pos.x});
        const float miny = std::min({v[0]->pos.y, v[1]->pos.y, v[2]->pos.y});
        const float maxy = std::max({v[0]->pos.y, v[1]->pos.y, v[2]->pos.y});
        const float denom =
            (v[1]->pos.y - v[2]->pos.y) * (v[0]->pos.x - v[2]->pos.x) +
            (v[2]->pos.x - v[1]->pos.x) * (v[0]->pos.y - v[2]->pos.y);
        if (std::fabs(denom) < 1e-9f) continue;
        for (int py = std::max(0, static_cast<int>(miny));
             py <= std::min(fb_h - 1, static_cast<int>(maxy)); ++py) {
          for (int px = std::max(0, static_cast<int>(minx));
               px <= std::min(fb_w - 1, static_cast<int>(maxx)); ++px) {
            const float cx = px + 0.5f, cy = py + 0.5f;
            const float w0 = ((v[1]->pos.y - v[2]->pos.y) * (cx - v[2]->pos.x) +
                              (v[2]->pos.x - v[1]->pos.x) * (cy - v[2]->pos.y)) /
                             denom;
            const float w1 = ((v[2]->pos.y - v[0]->pos.y) * (cx - v[2]->pos.x) +
                              (v[0]->pos.x - v[2]->pos.x) * (cy - v[2]->pos.y)) /
                             denom;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
            const float u = w0 * v[0]->uv.x + w1 * v[1]->uv.x + w2 * v[2]->uv.x;
            const float vv = w0 * v[0]->uv.y + w1 * v[1]->uv.y + w2 * v[2]->uv.y;
            float& dst = fb[static_cast<std::size_t>(py * fb_w + px)];
            dst = std::max(dst, sample(u, vv));
          }
        }
      }
    }
  }
  RasterStats s;
  for (float a : fb) {
    if (a > 0.04f) ++s.covered;
    if (a > 0.06f && a < 0.94f) ++s.intermediate;
  }
  return s;
}

// One headless text frame with the given atlas raster size;
// text drawn at the logical 13px size in both cases.
RasterStats text_frame(float atlas_px, int* atlas_w, int* atlas_h) {
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2(640, 120);
  io.DeltaTime = 1.0f / 60.0f;
  ImFontConfig config;
  config.SizePixels = atlas_px;
  config.OversampleH = 2;
  config.OversampleV = 1;
  config.PixelSnapH = false;
  ImFont* font = io.Fonts->AddFontDefault(&config);
  unsigned char* pixels = nullptr;
  io.Fonts->GetTexDataAsRGBA32(&pixels, atlas_w, atlas_h);
  io.Fonts->SetTexID(static_cast<ImTextureID>(1));
  ImGui::NewFrame();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  dl->AddText(font, wf::editor::kFontBaseSizePx, ImVec2(8, 8),
              IM_COL32_WHITE, "Hierarchy Inspector Asset Browser AICL");
  dl->AddText(font, wf::editor::kFontBaseSizePx, ImVec2(8, 32),
              IM_COL32_WHITE, "Outliner Details ContentBrowser Viewport");
  ImGui::Render();
  RasterStats s = rasterize_text(ImGui::GetDrawData(), pixels, *atlas_w,
                                 *atlas_h, 640, 120);
  ImGui::DestroyContext();
  return s;
}
}  // namespace

struct EdName {
  std::string value;
};
struct EdHealth {
  int hp = 100;
};

int main() {
  using namespace wf::editor;
  namespace shell = wf::editor::shell;
  namespace panels = wf::editor::panels;

  // --- Docking branch facts -------------------------------------
#ifdef IMGUI_HAS_DOCK
  check(true, "IMGUI_HAS_DOCK defined");
#else
  check(false, "IMGUI_HAS_DOCK defined");
#endif
  check(shell::kImGuiDockingBranch, "shell docking flag true");
  check(std::string(shell::kImGuiVendoredVersion) == "1.91.9b-docking",
        "shell imgui version docking");
  check(std::string(IMGUI_VERSION) == "1.91.9b", "imgui version 1.91.9b");
  {
    const auto layout = shell::shuttleforge_current_layout();
    const shell::PanelDesc* aicl = layout.find(shell::PanelId::AiclPanel);
    check(aicl != nullptr && aicl->visible &&
              aicl->zone == shell::DockZone::Bottom,
          "current layout AICL bottom visible");
    const auto solved = shell::solve_layout(layout, 1280, 720);
    check(solved.ok(), "current layout solves 1280x720");
    check(solved.rects.count(shell::PanelId::AiclPanel) == 1,
          "aicl rect placed");
  }

  // --- ECS -> Outliner / Details --------------------------------
  wf::ecs::World world;
  world.register_component<EdName>("EdName");
  world.register_component<EdHealth>("EdHealth");
  const auto root = world.create();
  const auto child = world.create();
  const auto leaf = world.create();
  world.emplace<EdName>(root, EdName{"Hero"});
  world.emplace<EdHealth>(root, EdHealth{80});
  world.emplace<EdName>(child, EdName{"Sword"});
  world.emplace<EdName>(leaf, EdName{"Gem"});
  check(world.set_parent(child, root) == wf::ecs::EcsError::None,
        "ecs set_parent child");
  check(world.set_parent(leaf, child) == wf::ecs::EcsError::None,
        "ecs set_parent leaf");
  auto name_fn = [](const wf::ecs::World& w, wf::ecs::Entity e) {
    const EdName* n = w.get<EdName>(e);
    return n ? n->value : std::string("?");
  };
  const auto nodes = panels::outliner_from_ecs(world, name_fn);
  check(nodes.size() == 3, "ecs outliner 3 nodes");
  check(nodes[0].name == "Hero" && nodes[0].parent == 0,
        "ecs root node");
  check(nodes[1].parent == panels::encode_entity(root),
        "ecs child parent encoded");
  check(nodes[0].kind == "EdName", "ecs kind first component");
  check(panels::decode_entity(panels::encode_entity(child)) == child,
        "entity encode/decode roundtrip");
  {
    const auto rows = shell::build_outliner_rows(
        nodes, {}, {panels::encode_entity(leaf)}, "gem");
    check(rows.size() == 3, "outliner filter keeps ancestors");
    check(rows.back().selected && rows.back().depth == 2,
          "outliner filtered leaf depth/selected");
  }
  wf::Transform transform;
  transform.position = {1.0f, 2.0f, 3.0f};
  transform.scale = {2.0f, 2.0f, 2.0f};
  const auto detail_rows =
      panels::details_from_ecs(world, root, "Hero", transform);
  check(has_row(detail_rows, "Actor", "Name", "Hero"), "details name");
  check(has_row(detail_rows, "Transform", "Location", "1,2,3"),
        "details location");
  check(has_row(detail_rows, "Transform", "RotationQuat", "0,0,0,1"),
        "details quat");
  check(has_row(detail_rows, "Components", "EdHealth", "present"),
        "details component row");
  check(has_row(detail_rows, "Actor", "EntityIndex",
                std::to_string(root.index)),
        "details entity index");
  check(world.destroy(root) == wf::ecs::EcsError::None, "ecs destroy root");
  check(has_row(panels::details_from_ecs(world, root, "Hero"), "Actor",
                "State", "stale"),
        "details stale entity named");
  {
    const auto after = panels::outliner_from_ecs(world, name_fn);
    check(after.size() == 2, "ecs outliner after destroy");
    bool orphan_at_root = false;
    for (const auto& n : after)
      if (n.name == "Sword") orphan_at_root = n.parent == 0;
    check(orphan_at_root, "orphan reparented to root not lost");
  }

  // --- Document -> Outliner / Details snapshot ------------------
  EditorDocument doc = EditorDocument::create("Gui52");
  auto hero = doc.add_object("Hero", kInvalidObjectId);
  auto sword = doc.add_object("Sword", hero.value());
  check(hero.ok() && sword.ok(), "document add objects");
  AssetManifest manifest;
  const char mesh_bytes[] = "fake-gltf";
  auto mesh_id = manifest.register_bytes("assets/meshes/hero.gltf",
                                         AssetKind::Mesh, mesh_bytes,
                                         sizeof(mesh_bytes));
  check(mesh_id.ok(), "manifest register mesh");
  Components comps;
  comps.mesh = MeshComponent{mesh_id.value()};
  comps.material = MaterialComponent{};
  comps.material->metallic = 0.25f;
  comps.material->roughness = 0.5f;
  check(doc.set_components(hero.value(), comps).ok(),
        "document set components");
  check(doc.set_hidden(sword.value(), true).ok(), "document hide sword");
  {
    const auto doc_nodes = panels::outliner_from_document(doc);
    check(doc_nodes.size() == 2, "document outliner 2 nodes");
    check(doc_nodes[0].kind == "StaticMesh", "document kind mesh");
    check(doc_nodes[1].parent == doc_nodes[0].id &&
              doc_nodes[1].hidden,
          "document child parent/hidden");
    const SceneObject* obj = doc.find(hero.value());
    check(obj != nullptr, "document find hero");
    const shell::ObjectSnapshot snap =
        panels::snapshot_from_document_object(*obj, &manifest);
    check(snap.has_mesh && snap.mesh_asset == "assets/meshes/hero.gltf",
          "snapshot mesh path from manifest");
    check(snap.has_material && std::fabs(snap.metallic - 0.25f) < 1e-6f,
          "snapshot material metallic");
    const auto rows = shell::build_details_rows(snap);
    check(has_row(rows, "Rendering", "Mesh", "hero.gltf"),
          "details mesh row");
    check(has_row(rows, "Material", "Roughness", "0.5"),
          "details roughness row");
  }

  // --- Scan + manifest -> Content Browser -----------------------
  std::vector<AssetFileInfo> scan;
  auto add_scan = [&](const char* path, AssetKind kind, bool reg) {
    AssetFileInfo info;
    info.relative_path = path;
    info.kind = kind;
    info.size_bytes = 123;
    info.registered = reg;
    scan.push_back(info);
  };
  add_scan("assets/meshes/hero.gltf", AssetKind::Mesh, true);
  add_scan("assets/scripts/brain.aicl", AssetKind::Other, false);
  add_scan("assets/scripts/alt.aijs", AssetKind::Other, false);
  add_scan("assets/scenes/main.wfscene", AssetKind::Other, false);
  add_scan("assets/audio/theme.wav", AssetKind::Other, false);
  add_scan("assets/textures/skin.png", AssetKind::Texture, false);
  {
    const auto entries = panels::content_merged(scan, manifest);
    check(entries.size() == 6, "content merged dedupes manifest path");
    int scripts = 0;
    bool hero_registered = false;
    for (const auto& e : entries) {
      if (e.kind == shell::AssetKind2::Script) ++scripts;
      if (e.path == "assets/meshes/hero.gltf")
        hero_registered = e.registered &&
                          e.kind == shell::AssetKind2::Mesh;
    }
    check(scripts == 2, "content .aicl/.aijs both Script");
    check(hero_registered, "content manifest wins registered");
    const auto found =
        shell::browse_content(entries, "", "brain", std::nullopt);
    check(found.size() == 1 &&
              found[0].path == "assets/scripts/brain.aicl",
          "content search recursive");
    const auto only_scripts = shell::browse_content(
        entries, "", "assets", shell::AssetKind2::Script);
    check(only_scripts.size() == 2, "content kind filter script");
    check(shell::content_folders(entries).size() >= 5,
          "content folders derived");
    const auto model = panels::aicl_model_from_content(entries);
    check(model.scripts.size() == 2, "aicl model from content scripts");
    check(model.authorize_online() == "AiOnlineDenied",
          "aicl online still denied");
  }

  // --- AICL console registry -> panel ---------------------------
  {
    wf::aicl_host::AiclConsoleModel console;
    check(console.add_script("brain", "assets/scripts/brain.aicl")
              .empty(),
          "console add script");
    check(console.add_script("brain", "x.aicl") ==
              "AICL_CONSOLE_DUPLICATE_SCRIPT:brain",
          "console duplicate named");
    const auto rows = panels::aicl_rows_from_console(console.rows());
    check(rows.size() == 1 &&
              rows[0].status == shell::AiclScriptStatus::Unloaded,
          "console unpolled row Unloaded");
    const shell::AiclPanelModel model =
        panels::aicl_model_from_console(console);
    check(model.scripts.size() == 1, "aicl model mirror 1 script");
    check(!model.log.empty() &&
              model.log.back().find("scripts=1") != std::string::npos,
          "aicl model summary log");
    // Crafted registry rows: outcome -> status mapping.
    std::vector<wf::aicl_host::AiclConsoleRow> crafted(3);
    crafted[0].name = "ok";
    crafted[0].script_path = "a.aicl";
    crafted[0].has_active = true;
    crafted[0].version = 3;
    crafted[0].outcome = "AICL_HOT_RELOAD_OK";
    crafted[1].name = "bad";
    crafted[1].script_path = "b.aijs";
    crafted[1].outcome = "AICL_HOT_RELOAD_LOAD_FAILED";
    crafted[1].message = "AICL_HOT_RELOAD_LOAD_FAILED: syntax";
    crafted[2].name = "gone";
    crafted[2].script_path = "c.aicl";
    crafted[2].outcome = "AICL_HOT_RELOAD_FILE_MISSING";
    const auto mapped = panels::aicl_rows_from_console(crafted);
    check(mapped[0].status == shell::AiclScriptStatus::Loaded &&
              mapped[0].version == 3 && mapped[0].healthy,
          "console ok row Loaded healthy");
    check(mapped[1].status == shell::AiclScriptStatus::Error,
          "console load-failed row Error");
    check(mapped[2].status == shell::AiclScriptStatus::Error,
          "console missing row Error");
  }

  // --- Font atlas: blocky 1x vs governed 2x raster --------------
  int old_w = 0, old_h = 0, new_w = 0, new_h = 0;
  const RasterStats old_stats =
      text_frame(wf::editor::kFontBaseSizePx, &old_w, &old_h);
  const RasterStats new_stats = text_frame(
      wf::editor::kFontBaseSizePx * wf::editor::kFontRasterScale,
      &new_w, &new_h);
  std::printf(
      "font atlas old %dx%d covered=%ld intermediate=%ld | new %dx%d "
      "covered=%ld intermediate=%ld\n",
      old_w, old_h, old_stats.covered, old_stats.intermediate, new_w,
      new_h, new_stats.covered, new_stats.intermediate);
  check(old_stats.covered > 200, "font old text covered pixels");
  check(new_stats.covered > 200, "font new text covered pixels");
  check(new_stats.intermediate > old_stats.intermediate,
        "font 2x raster more intermediate AA pixels");
  check(new_w >= old_w && new_h >= old_h, "font atlas grew");

  // --- Headless DockSpace frame with real panel data ------------
  {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(1280, 720);
    io.DeltaTime = 1.0f / 60.0f;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImFontConfig config;
    config.SizePixels =
        wf::editor::kFontBaseSizePx * wf::editor::kFontRasterScale;
    io.Fonts->AddFontDefault(&config);
    io.FontGlobalScale = 1.0f / wf::editor::kFontRasterScale;
    unsigned char* pixels = nullptr;
    int aw = 0, ah = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &aw, &ah);
    io.Fonts->SetTexID(static_cast<ImTextureID>(1));
    std::set<std::string> docked;
    long total_vertices = 0;
    for (int frame = 0; frame < 3; ++frame) {
      ImGui::NewFrame();
      ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
      ImGui::SetNextWindowSize(ImVec2(1280, 720), ImGuiCond_Always);
      ImGui::Begin("##host", nullptr,
                   ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                       ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking);
      const ImGuiID dock_id = ImGui::GetID("wf_test_dockspace");
      if (frame == 0) {
        ImGui::DockBuilderRemoveNode(dock_id);
        ImGui::DockBuilderAddNode(dock_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dock_id, ImVec2(1280, 720));
        ImGuiID center = dock_id, bottom = 0, left = 0, right = 0;
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.3f, &bottom,
                                    &center);
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.23f, &left,
                                    &center);
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.3f, &right,
                                    &center);
        ImGuiID bottom_right = 0, bottom_left = bottom;
        ImGui::DockBuilderSplitNode(bottom, ImGuiDir_Right, 0.28f,
                                    &bottom_right, &bottom_left);
        ImGui::DockBuilderDockWindow("Hierarchy", left);
        ImGui::DockBuilderDockWindow("Inspector", right);
        ImGui::DockBuilderDockWindow("Viewport", center);
        ImGui::DockBuilderDockWindow("Asset Browser", bottom_left);
        ImGui::DockBuilderDockWindow("AICL", bottom_right);
        ImGui::DockBuilderFinish(dock_id);
      }
      ImGui::DockSpace(dock_id, ImVec2(0, 0), ImGuiDockNodeFlags_None);
      ImGui::End();
      auto panel = [&](const char* title) {
        if (ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoCollapse)) {
          if (ImGui::IsWindowDocked()) docked.insert(title);
          ImGui::Text("%s panel data", title);
          check(ImGui::GetWindowWidth() > 50.0f, "docked panel width");
          check(ImGui::GetWindowHeight() > 50.0f, "docked panel height");
        }
        ImGui::End();
      };
      panel("Hierarchy");
      panel("Inspector");
      panel("Viewport");
      panel("Asset Browser");
      panel("AICL");
      ImGui::Render();
      ImDrawData* dd = ImGui::GetDrawData();
      check(dd != nullptr && dd->CmdListsCount > 0, "draw lists present");
      total_vertices = dd ? dd->TotalVtxCount : 0;
    }
    std::printf("dockspace docked=%zu vertices=%ld\n", docked.size(),
                total_vertices);
    check(docked.size() == 5, "all five panels docked");
    check(total_vertices > 500, "dockspace frame vertices");
    ImGui::DestroyContext();
  }

  std::printf("editor_gui52 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
