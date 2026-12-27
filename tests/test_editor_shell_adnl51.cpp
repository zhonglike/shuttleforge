// Fifty-first cut: editor GUI shell layout/panel models +
// ADNL bridge interface/mock. Single TU, own main, header-only
// data layer (no ImGui/GPU/real window: GUI window NOT_VERIFIED
// headless, no real ADNL brain, no training).
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"
#include "weftforge/runtime/adnl_bridge.h"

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
bool near(float a, float b) { return std::fabs(a - b) < 0.6f; }
}  // namespace

int main() {
  using namespace wf::editor::shell;
  namespace adnl = wf::adnl;

  // Vendored ImGui facts.
  check(kImGuiVendored, "imgui vendored");
  check(std::string(kImGuiVendoredVersion) == "1.91.9b-docking", "imgui version");
  check(kImGuiDockingBranch, "imgui docking branch (52nd cut)");
  check(kImGuiTables && kImGuiWidgets, "imgui tables/widgets present");

  // UE layout solves at common resolutions, no overlap, viewport
  // is the largest panel, right column stacks Outliner/Details,
  // bottom row Content+AICL.
  for (auto [w, h] : std::vector<std::pair<float, float>>{
           {1920.0f, 1080.0f}, {2560.0f, 1440.0f},
           {1280.0f, 720.0f}, {1024.0f, 768.0f}}) {
    const auto r = solve_layout(ue_default_layout(), w, h);
    if(!r.ok()) std::printf("layout %gx%g err %s\n", (double)w,(double)h, r.errors.empty()?"":r.errors[0].c_str());
    check(r.ok(), "ue layout ok");
    check(r.rects.count(PanelId::Viewport) == 1, "viewport placed");
    check(r.rects.count(PanelId::Outliner) == 1, "outliner placed");
    check(r.rects.count(PanelId::Details) == 1, "details placed");
    check(r.rects.count(PanelId::ContentBrowser) == 1, "content placed");
    check(r.rects.count(PanelId::AiclPanel) == 1, "aicl placed");
    check(r.rects.count(PanelId::History) == 0, "floating not placed");
    const Rect& vp = r.rects.at(PanelId::Viewport);
    const Rect& out = r.rects.at(PanelId::Outliner);
    const Rect& det = r.rects.at(PanelId::Details);
    check(out.y < det.y && near(out.x, det.x), "right column stack");
    check(vp.right() <= out.x + 0.6f, "viewport left of right column");
    check(vp.area() > out.area() && vp.area() > det.area(),
          "viewport largest");
    check(near(r.rects.at(PanelId::MenuBar).y, 0.0f), "menubar top");
    check(near(r.rects.at(PanelId::StatusBar).bottom(), h),
          "statusbar bottom");
  }
  // DPI scaling keeps layout valid.
  check(solve_layout(ue_default_layout(), 1920, 1080, 1.5f).ok(),
        "dpi 1.5 ok");
  check(solve_layout(ue_default_layout(), 2560, 1440, 2.0f).ok(),
        "dpi 2 ok");
  // Too-small window is a named error, not a silent clamp.
  check(!solve_layout(ue_default_layout(), 320, 240).ok(),
        "tiny window rejected");
  // Current Shuttleforge preset: Outliner left, AICL bottom (52nd cut).
  {
    const auto r = solve_layout(shuttleforge_current_layout(), 1600, 900);
    check(r.ok(), "current layout ok");
    check(near(r.rects.at(PanelId::Outliner).x, 0.0f), "outliner left");
    check(r.rects.count(PanelId::AiclPanel) == 1, "aicl panel visible (52nd cut)");
    check(r.rects.count(PanelId::Toolbar) == 0, "no toolbar yet");
  }
  // Hiding panels reclaims space for the viewport.
  {
    DockLayout l = ue_default_layout();
    const float before =
        solve_layout(l, 1920, 1080).rects.at(PanelId::Viewport).w;
    l.set_visible(PanelId::Outliner, false);
    l.set_visible(PanelId::Details, false);
    const auto r = solve_layout(l, 1920, 1080);
    check(r.ok() && r.rects.at(PanelId::Viewport).w > before,
          "hide reclaims viewport");
  }
  // Menu/Status bars cannot be re-docked.
  {
    DockLayout l = ue_default_layout();
    check(!l.move_panel(PanelId::MenuBar, DockZone::Left),
          "menubar fixed");
    check(l.move_panel(PanelId::Outliner, DockZone::Left),
          "outliner movable");
  }
  // Layout text round-trip + strict rejects.
  {
    const DockLayout l = ue_default_layout();
    const std::string text = serialize_layout(l);
    std::string err;
    const auto back = deserialize_layout(text, &err);
    check(back.has_value(), "layout roundtrip parses");
    check(back && serialize_layout(*back) == text, "layout roundtrip exact");
    check(!deserialize_layout("nope\n", &err) && err == "bad_header",
          "bad header named");
    check(!deserialize_layout(
              "wf-editor-layout v1\nNope Right 1\n", &err) &&
              err.rfind("unknown_panel", 0) == 0,
          "unknown panel named");
    check(!deserialize_layout(
              "wf-editor-layout v1\nOutliner Sideways 1\n", &err) &&
              err.rfind("unknown_zone", 0) == 0,
          "unknown zone named");
    check(!deserialize_layout(
              "wf-editor-layout v1\nOutliner Right 1\nOutliner Left 0\n",
              &err) &&
              err.rfind("duplicate_panel", 0) == 0,
          "duplicate named");
  }

  // Outliner: DFS, expansion, filter keeps ancestors, selection.
  {
    const std::vector<OutlinerNode> nodes = {
        {1, 0, "World", "Folder"}, {2, 1, "Rock", "StaticMesh"},
        {3, 1, "Lamp", "PointLight"}, {4, 0, "PlayerStart", "Marker"},
        {5, 2, "RockLOD", "StaticMesh"},
    };
    auto rows = build_outliner_rows(nodes, {1}, {3});
    check(rows.size() == 4, "collapsed child hidden");
    check(rows[0].id == 1 && rows[0].depth == 0, "root first");
    check(rows[2].selected && rows[2].id == 3, "selection marked");
    rows = build_outliner_rows(nodes, {1, 2}, {});
    check(rows.size() == 5 && rows[2].depth == 2, "expanded depth");
    rows = build_outliner_rows(nodes, {}, {}, "rocklod");
    check(rows.size() == 3, "filter keeps ancestors");
    check(rows.back().id == 5, "filter match last");
    rows = build_outliner_rows(nodes, {}, {}, "pointlight");
    check(rows.size() == 2 && rows.back().id == 3, "filter by kind");
    rows = build_outliner_rows(nodes, {}, {}, "zzz");
    check(rows.empty(), "filter no match empty");
    // Orphan parent falls back to root, never dropped.
    rows = build_outliner_rows({{9, 77, "Orphan", "Object"}}, {}, {});
    check(rows.size() == 1 && rows[0].depth == 0, "orphan at root");
  }

  // Details rows + edit validation.
  {
    ObjectSnapshot o;
    o.name = "Rock";
    o.kind = "StaticMesh";
    o.position[0] = 1.5f;
    o.has_mesh = true;
    o.mesh_asset = "assets/rock.glb";
    o.has_material = true;
    o.metallic = 0.2f;
    const auto rows = build_details_rows(o);
    check(rows.size() == 11, "details row count");
    check(rows[0].category == "Actor" && rows[4].category == "Transform",
          "details categories");
    check(!rows[1].editable, "kind read-only");
    check(validate_property_edit(rows[4], "1,2,3").empty(), "vec3 ok");
    check(validate_property_edit(rows[4], "1,2") == "not_vec3",
          "vec3 arity");
    check(validate_property_edit(rows[4], "1,x,3") == "not_vec3",
          "vec3 nan text");
    check(validate_property_edit(rows[2], "true").empty(), "bool ok");
    check(validate_property_edit(rows[2], "yes") == "not_bool", "bool bad");
    check(validate_property_edit(rows[1], "X") == "read_only",
          "read-only edit denied");
    const PropertyRow flt{"Material", "Metallic", PropertyType::Float,
                          "0.2", true};
    check(validate_property_edit(flt, "0.5").empty(), "float ok");
    check(validate_property_edit(flt, "inf") == "not_float", "inf denied");
    const PropertyRow col{"Material", "BaseColor", PropertyType::Color,
                          "1,1,1,1", true};
    check(validate_property_edit(col, "1,0,0,1").empty(), "color ok");
    check(validate_property_edit(col, "1,0,0") == "not_color",
          "color arity");
  }

  // Content Browser: classify, folders, browse, search, breadcrumb.
  {
    check(classify_asset("a/rock.GLB") == AssetKind2::Mesh, "classify mesh");
    check(classify_asset("a/brain.aicl") == AssetKind2::Script,
          "classify aicl");
    check(classify_asset("a/brain.aijs") == AssetKind2::Script,
          "classify aijs same");
    check(classify_asset("a/tex.png") == AssetKind2::Texture,
          "classify texture");
    check(classify_asset("a/main.wfscene") == AssetKind2::Scene,
          "classify scene");
    const std::vector<ContentEntry> entries = {
        {"assets/rock.glb", AssetKind2::Mesh, 10, true},
        {"assets/props/lamp.glb", AssetKind2::Mesh, 10, false},
        {"assets/props/tex.png", AssetKind2::Texture, 10, true},
        {"scripts/npc.aicl", AssetKind2::Script, 10, true},
    };
    const auto folders = content_folders(entries);
    check(folders.size() == 4, "folders derived incl root");
    check(browse_content(entries, "assets").size() == 1,
          "browse non-recursive");
    check(browse_content(entries, "assets/props").size() == 2,
          "browse subfolder");
    check(browse_content(entries, "", "lamp").size() == 1,
          "search recursive");
    check(browse_content(entries, "", ".glb", AssetKind2::Mesh).size() == 2,
          "kind filter");
    check(breadcrumb("assets/props").size() == 3, "breadcrumb depth");
    check(parent_folder("rock.glb").empty(), "root parent empty");
  }

  // Viewport play-state machine.
  {
    ViewportState v;
    check(v.play == PlayMode::Edit, "starts edit");
    check(!v.set_play(PlayMode::Paused), "edit->paused illegal");
    check(v.set_play(PlayMode::PlayInEditor), "edit->pie");
    check(v.set_play(PlayMode::Paused), "pie->paused");
    check(!v.set_play(PlayMode::Simulate), "paused->simulate illegal");
    check(v.set_play(PlayMode::Edit), "paused->edit");
    check(v.set_play(PlayMode::Simulate), "edit->simulate");
    check(v.set_play(PlayMode::Edit), "simulate->edit");
    check(v.set_camera_speed(8.0f), "camera speed ok");
    check(!v.set_camera_speed(0.0f), "camera speed floor");
    check(!v.set_camera_speed(1000.0f), "camera speed cap");
  }

  // AICL panel model; A3 online denied.
  {
    AiclPanelModel m;
    check(m.add_script("scripts/npc.aicl"), "aicl add");
    check(m.add_script("scripts/npc2.aijs"), "aijs add");
    check(!m.add_script("scripts/npc.aicl"), "duplicate denied");
    check(!m.add_script("assets/rock.glb"), "non-script denied");
    for (int i = 0; i < 250; ++i) m.push_log("line");
    check(m.log.size() == m.log_cap, "log ring capped");
    check(!AiclPanelModel::kA3OnlineAuthorized, "a3 not authorized");
    check(m.authorize_online() == "AiOnlineDenied", "online denied");
  }

  // Headless window abstraction: honest caps, frame counting.
  {
    HeadlessEditorWindow win;
    const WindowCaps caps = win.caps();
    check(!caps.real_window && caps.software_rendering,
          "headless caps honest");
    check(!win.present(), "present before open fails");
    check(win.open("Shuttleforge Editor", 1600, 900), "open ok");
    check(win.present() && win.present(), "present frames");
    check(win.frames_presented() == 2, "frames counted");
    EditorWindowEvent close;
    close.type = EditorWindowEvent::Type::Close;
    win.inject(close);
    check(win.poll().size() == 1 && !win.is_open(), "close event");
    check(!win.open("x", 0, 900), "zero size denied");
  }

  // ---- ADNL bridge ------------------------------------------------
  // Provenance red lines.
  {
    adnl::Provenance p;
    p.kind = adnl::SourceKind::ImportedBase;
    check(p.validate() == "imported_base_model_missing",
          "imported needs base");
    p.base_model = "some-base";
    check(p.validate() == "imported_license_missing",
          "imported needs license");
    p.license = "MIT";
    check(p.validate().empty(), "imported complete ok");
    p.checkpoint_public = true;
    check(p.validate() == "checkpoint_must_never_be_public",
          "public checkpoint denied");
    adnl::Provenance n;
    n.kind = adnl::SourceKind::Native;
    n.base_model = "x";
    check(n.validate() == "native_must_not_claim_base_model",
          "native cannot claim base");
    check(adnl::authorize_export(adnl::ExportPurpose::PublicRelease,
                                 true) ==
              "denied_checkpoint_memory_never_public",
          "public export denied");
    check(adnl::authorize_export(adnl::ExportPurpose::ResearchShare,
                                 true) ==
              "denied_checkpoint_memory_never_public",
          "research export denied");
    check(adnl::authorize_export(adnl::ExportPurpose::PrivateBackup,
                                 true)
              .empty(),
          "private backup allowed");
    check(adnl::authorize_export(adnl::ExportPurpose::PublicRelease,
                                 false)
              .empty(),
          "public code export allowed");
  }
  // Session config: training postponed.
  {
    adnl::AdnlSessionConfig c;
    c.agent_id = "agent-1";
    check(c.validate().empty(), "session ok interface-only");
    c.personalized_training_enabled = true;
    check(c.validate() ==
              "training_postponed_interface_only_this_cut",
          "personalized training postponed");
    adnl::AdnlSessionConfig empty;
    check(empty.validate() == "agent_id_empty", "agent id required");
  }
  // Perception + mock agent + sink + memory round-trip.
  {
    adnl::ScenePercept scene;
    scene.tick = 7;
    scene.time_seconds = 1.5;
    scene.scene_id = "beach";
    scene.agent_entity = 1;
    scene.agent_position = {0, 0, 0};
    scene.provenance.kind = adnl::SourceKind::Mock;
    adnl::EntityPercept self;
    self.id = 1;
    self.kind = adnl::EntityKind::Agent;
    adnl::EntityPercept door;
    door.id = 2;
    door.kind = adnl::EntityKind::Door;
    door.label = "door";
    door.position = {5, 0, 0};
    door.interactable = true;
    adnl::EntityPercept rock;
    rock.id = 3;
    rock.position = {1, 0, 0};
    scene.entities = {self, door, rock};
    check(scene.validate().empty(), "scene valid");
    check(scene.nearest_interactable() &&
              scene.nearest_interactable()->id == 2,
          "nearest interactable skips self/non-interactable");

    adnl::InMemoryMemoryStore memory;
    adnl::MockAdnlAgent agent;
    check(agent.provenance().kind == adnl::SourceKind::Mock,
          "mock provenance labelled");
    adnl::RecordingActionSink sink;
    adnl::ActionIntent a = agent.step(scene, memory);
    check(a.kind == adnl::ActionKind::MoveTo && a.target_entity == 2,
          "mock moves to door");
    check(sink.submit(a, scene).empty(), "sink accepts");
    scene.agent_position = {4.5f, 0, 0};
    a = agent.step(scene, memory);
    check(a.kind == adnl::ActionKind::Interact, "mock interacts in reach");
    check(sink.submit(a, scene).empty(), "sink accepts interact");
    // Speech event -> dialogue intent + episodic memory write.
    adnl::PerceptEvent ev;
    ev.kind = adnl::PerceptEventKind::Speech;
    ev.source_entity = 3;
    ev.text = "hello \"there\"\n";
    scene.events = {ev};
    a = agent.step(scene, memory);
    check(a.kind == adnl::ActionKind::Speak && !a.text.empty(),
          "mock speak intent");
    check(memory.size() == 1, "memory written");
    adnl::MemoryQuery q;
    q.keyword = "hello";
    const auto hits = memory.read(q);
    check(hits.size() == 1 && hits[0].kind == adnl::MemoryKind::Episodic,
          "memory read back");
    check(sink.accepted().size() == 2, "sink recorded");
    // Empty scene -> Wait.
    adnl::ScenePercept empty_scene = scene;
    empty_scene.entities = {self};
    empty_scene.events.clear();
    check(agent.step(empty_scene, memory).kind == adnl::ActionKind::Wait,
          "mock waits when nothing perceived");
    // Invalid actions named.
    adnl::ActionIntent bad;
    bad.kind = adnl::ActionKind::Interact;
    check(bad.validate(&scene) == "target_entity_required",
          "interact needs target");
    bad.target_entity = 999;
    check(bad.validate(&scene) == "target_entity_not_in_scene",
          "unknown target named");
    bad.kind = adnl::ActionKind::Speak;
    bad.target_entity = 0;
    check(bad.validate() == "speak_text_empty", "speak needs text");
    bad.text = "hi";
    bad.confidence = 2.0f;
    check(bad.validate() == "confidence_range", "confidence range");
    // Invalid percept named.
    adnl::ScenePercept bad_scene = scene;
    bad_scene.entities[1].position.x = std::nanf("");
    check(bad_scene.validate() == "entity_position_not_finite",
          "nan percept named");
  }
  // Memory store: no silent eviction, duplicate ids, query order.
  {
    adnl::InMemoryMemoryStore store(2);
    std::string err;
    adnl::MemoryRecord r;
    r.text = "first";
    r.importance = 0.3f;
    r.provenance.kind = adnl::SourceKind::Mock;
    check(store.write(r, &err) == 1, "write assigns id");
    r.text = "second";
    r.importance = 0.9f;
    check(store.write(r, &err) == 2, "second write");
    r.text = "third";
    check(store.write(r, &err) == 0 &&
              err == "memory_store_full_no_silent_eviction",
          "full store rejects, never evicts");
    check(store.size() == 2, "nothing dropped");
    adnl::MemoryQuery q;
    const auto all = store.read(q);
    check(all.size() == 2 && all[0].text == "second",
          "read sorted by importance");
    q.limit = 1;
    check(store.read(q).size() == 1, "read limit");
    adnl::InMemoryMemoryStore store2;
    adnl::MemoryRecord dup;
    dup.id = 5;
    dup.text = "x";
    dup.provenance.kind = adnl::SourceKind::Mock;
    check(store2.write(dup, &err) == 5, "explicit id");
    check(store2.write(dup, &err) == 0 && err == "memory_id_duplicate",
          "duplicate id named");
    adnl::MemoryRecord empty_rec;
    empty_rec.provenance.kind = adnl::SourceKind::Mock;
    check(store2.write(empty_rec, &err) == 0 &&
              err == "memory_text_empty",
          "empty memory named");
  }
  // Trajectory log: JSONL escaping + hash chain verify/tamper.
  {
    adnl::TrajectoryLog log;
    log.append(1, "percept", "scene=beach entities=3");
    log.append(1, "action", "move_to target=2 \"door\"\n");
    log.append(2, "memory_write", "id=1 kind=episodic");
    check(adnl::TrajectoryLog::verify(log.events()).empty(),
          "trajectory chain intact");
    const std::string jsonl = log.to_jsonl();
    check(jsonl.find("\\\"door\\\"") != std::string::npos,
          "jsonl escapes quotes");
    check(jsonl.find("\\n") != std::string::npos, "jsonl escapes newline");
    int lines = 0;
    for (char c : jsonl)
      if (c == '\n') ++lines;
    check(lines == 3, "jsonl line count");
    auto tampered = log.events();
    tampered[1].summary = "forged";
    check(adnl::TrajectoryLog::verify(tampered) == "hash_mismatch",
          "tamper detected");
    auto reordered = log.events();
    std::swap(reordered[0], reordered[1]);
    check(!adnl::TrajectoryLog::verify(reordered).empty(),
          "reorder detected");
    check(adnl::json_escape("a\tb") == "a\\tb", "escape tab");
  }

  std::printf("editor_shell_adnl51 checks=%d failures=%d\n", g_checks,
              g_fail);
  std::printf("carrier=0/4 template=0/7 READY=NONE formal=0 "
              "real_gpu=NOT_VERIFIED gui_window=NOT_VERIFIED "
              "adnl_brain=NOT_CONNECTED\n");
  return g_fail == 0 ? 0 : 1;
}
