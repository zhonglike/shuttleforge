// Fifty-sixth cut: editor step 6 data layers --
// blueprint node graph (typed exec/data pins, link type
// validation with Int->Float promotion, single-input
// occupancy, cycle refusal, deterministic topological
// execution order, AICL .aicl/.aijs script node mapping
// with AiPolicy offline always denying and A3 online
// unauthorized), material graph editing over the existing
// render::MaterialGraph (editor document rebuilds it for
// validate/evaluate/GLSL), Sequencer panel over the M10
// milestone Sequencer (tracks/clips/keyframes/playhead,
// caller-driven advance, muted-track build exclusion).
// Own main, single TU, header-only. Real-window GUI /
// real GPU / real playback / in-engine AICL execution
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor56.cpp -o /tmp/t56editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_material_graph56.h"
#include "weftforge/editor/editor_node_graph56.h"
#include "weftforge/editor/editor_sequencer_panel56.h"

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
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}

// ---- blueprint node graph -------------------------------------
using namespace wf::editor::blueprint56;

GraphNode var_get(std::uint64_t id, const std::string& title,
                  PinType type) {
  GraphNode n;
  n.id = id;
  n.title = title;
  n.kind = NodeKind::VariableGet;
  n.pins = {{"Value", PinDirection::Output, type}};
  return n;
}

NodeGraph make_blueprint() {
  NodeGraph g;
  (void)g.add_node(make_event_node(1, "BeginPlay"));
  (void)g.add_node(make_branch_node(2));
  (void)g.add_node(make_function_node(
      3, "Print",
      {{"Count", PinDirection::Input, PinType::Float}}));
  (void)g.add_node(var_get(4, "IsReady", PinType::Bool));
  GraphNode ret;
  ret.id = 5;
  ret.title = "Return";
  ret.kind = NodeKind::Return;
  ret.pins = {{"In", PinDirection::Input, PinType::Exec}};
  (void)g.add_node(ret);
  (void)g.add_node(var_get(6, "Score", PinType::Int));
  auto script = make_aicl_script_node(
      7, "scripts/think.aicl", "THINK \"plan\"\n");
  (void)g.add_node(script.node);
  (void)g.add_node(make_function_node(
      8, "Log",
      {{"Message", PinDirection::Input, PinType::String}}));
  (void)g.add_link({1, "Out", 2, "In"});
  (void)g.add_link({4, "Value", 2, "Condition"});
  (void)g.add_link({2, "True", 3, "In"});
  (void)g.add_link({2, "False", 5, "In"});
  (void)g.add_link({6, "Value", 3, "Count"});  // Int->Float
  (void)g.add_link({3, "Out", 7, "In"});
  (void)g.add_link({7, "Out", 8, "In"});
  (void)g.add_link({7, "Result", 8, "Message"});
  return g;
}

void test_blueprint() {
  check(!kRealWindowVerified && !kAiclExecutionVerified &&
            !kA3OnlineAuthorized && !kAiPolicyWidened,
        "blueprint56 not verified / A3 flags");
  check(pin_types_compatible(PinType::Exec, PinType::Exec) &&
            !pin_types_compatible(PinType::Exec, PinType::Bool) &&
            !pin_types_compatible(PinType::Float, PinType::Int),
        "pin type compatibility basics");
  bool promoted = false;
  check(pin_types_compatible(PinType::Int, PinType::Float,
                             &promoted) &&
            promoted,
        "int promotes to float");

  NodeGraph g = make_blueprint();
  check(g.nodes().size() == 8 && g.links().size() == 8,
        "blueprint built");
  check(g.validate().empty(), "blueprint validates");
  check(g.entry_points() == std::vector<std::uint64_t>({1}),
        "entry point is the event");
  const OrderResult ord = g.execution_order();
  check(ord.ok() &&
            ord.order ==
                std::vector<std::uint64_t>({1, 4, 2, 5, 6, 3, 7, 8}),
        "deterministic topo execution order");
  const OrderResult chain = g.exec_chain_from(1);
  check(chain.ok() &&
            chain.order ==
                std::vector<std::uint64_t>({1, 2, 3, 7, 8, 5}),
        "exec chain DFS order");
  check(contains(g.exec_chain_from(99).error,
                 "NodeGraphNodeMissing"),
        "exec chain missing entry named");
  check(g.input_link(2, "Condition") != nullptr &&
            g.input_link(2, "Condition")->from_node == 4,
        "input link lookup");
  check(g.input_link(8, "In") != nullptr &&
            g.output_links(2, "True").size() == 1,
        "output links lookup");

  // Same graph, shuffled insertion: identical schedule.
  NodeGraph shuffled;
  (void)shuffled.add_node(var_get(6, "Score", PinType::Int));
  (void)shuffled.add_node(make_branch_node(2));
  (void)shuffled.add_node(make_event_node(1, "BeginPlay"));
  (void)shuffled.add_node(var_get(4, "IsReady", PinType::Bool));
  (void)shuffled.add_link({6, "Value", 2, "Condition"});
  // (that link is a type error on purpose? no: Int->Bool)
  check(shuffled.links().empty(),
        "int into bool refused in shuffled graph");
  (void)shuffled.add_link({4, "Value", 2, "Condition"});
  (void)shuffled.add_link({1, "Out", 2, "In"});
  NodeGraph ordered;
  (void)ordered.add_node(make_event_node(1, "BeginPlay"));
  (void)ordered.add_node(make_branch_node(2));
  (void)ordered.add_node(var_get(4, "IsReady", PinType::Bool));
  (void)ordered.add_node(var_get(6, "Score", PinType::Int));
  (void)ordered.add_link({1, "Out", 2, "In"});
  (void)ordered.add_link({4, "Value", 2, "Condition"});
  check(shuffled.execution_order().order ==
            ordered.execution_order().order,
        "schedule independent of insertion order");

  // Node refusals.
  NodeGraph h;
  check(contains(h.add_node(make_event_node(0, "X")),
                 "NodeGraphNodeIdZero"),
        "node id zero named");
  check(h.add_node(make_event_node(1, "BeginPlay")).empty(),
        "add event ok");
  check(contains(h.add_node(make_event_node(1, "Again")),
                 "NodeGraphDuplicateNodeId"),
        "duplicate node id named");
  GraphNode bad = make_event_node(2, "");
  check(contains(h.add_node(bad), "NodeGraphNodeTitleEmpty"),
        "empty title named");
  bad = make_event_node(2, "E");
  bad.x = std::numeric_limits<double>::quiet_NaN();
  check(contains(h.add_node(bad),
                 "NodeGraphNodePositionNotFinite"),
        "NaN position named");
  bad = make_function_node(
      2, "F",
      {{"In", PinDirection::Input, PinType::Float}});
  check(contains(h.add_node(bad), "NodeGraphPinDuplicate"),
        "duplicate pin name named");
  bad = make_function_node(
      2, "F", {{"", PinDirection::Input, PinType::Float}});
  check(contains(h.add_node(bad), "NodeGraphPinNameEmpty"),
        "empty pin name named");
  bad = make_function_node(2, "F");
  bad.script_path = "scripts/x.aicl";
  check(contains(h.add_node(bad),
                 "NodeGraphScriptPathOnNonScriptNode"),
        "script path on function named");
  bad = make_aicl_script_node(2, "scripts/x.aicl", "LOG 1\n").node;
  bad.script_path = "scripts/x.lua";
  check(contains(h.add_node(bad),
                 "NodeGraphScriptExtensionInvalid"),
        "bad script extension named at add");
  check(h.nodes().size() == 1 && h.revision() == 1,
        "refusals leave graph untouched");

  // Link refusals.
  (void)h.add_node(make_branch_node(2));
  (void)h.add_node(var_get(3, "Flag", PinType::Bool));
  (void)h.add_node(var_get(4, "Ratio", PinType::Float));
  (void)h.add_node(make_function_node(
      5, "Use",
      {{"Count", PinDirection::Input, PinType::Int}}));
  check(contains(h.add_link({99, "Out", 2, "In"}).error,
                 "NodeGraphLinkFromNodeMissing"),
        "link from missing node named");
  check(contains(h.add_link({1, "Out", 99, "In"}).error,
                 "NodeGraphLinkToNodeMissing"),
        "link to missing node named");
  check(contains(h.add_link({1, "Nope", 2, "In"}).error,
                 "NodeGraphLinkFromPinMissing"),
        "link from missing pin named");
  check(contains(h.add_link({1, "Out", 2, "Nope"}).error,
                 "NodeGraphLinkToPinMissing"),
        "link to missing pin named");
  check(contains(h.add_link({2, "True", 2, "In"}).error,
                 "NodeGraphSelfLink"),
        "self link named");
  check(contains(h.add_link({2, "In", 5, "In"}).error,
                 "NodeGraphLinkDirectionInvalid"),
        "input as source named");
  check(contains(h.add_link({1, "Out", 2, "True"}).error,
                 "NodeGraphLinkDirectionInvalid"),
        "output as target named");
  check(contains(h.add_link({1, "Out", 2, "Condition"}).error,
                 "NodeGraphPinTypeMismatch"),
        "exec into bool named");
  check(contains(h.add_link({4, "Value", 5, "Count"}).error,
                 "NodeGraphPinTypeMismatch"),
        "float into int named (no narrowing)");
  check(contains(h.add_link({3, "Value", 5, "Count"}).error,
                 "NodeGraphPinTypeMismatch"),
        "bool into int named");
  check(h.add_link({1, "Out", 2, "In"}).ok(), "exec link ok");
  check(contains(h.add_link({1, "Out", 2, "In"}).error,
                 "NodeGraphLinkDuplicate"),
        "duplicate link named");
  check(h.add_link({3, "Value", 2, "Condition"}).ok(),
        "bool link ok");
  (void)h.add_node(var_get(6, "Other", PinType::Bool));
  check(contains(h.add_link({6, "Value", 2, "Condition"}).error,
                 "NodeGraphInputPinOccupied"),
        "single data input occupancy named");
  check(contains(h.add_link({2, "True", 2, "In"}).error,
                 "NodeGraphSelfLink"),
        "exec self link still named");
  (void)h.add_node(make_function_node(7, "Next"));
  check(h.add_link({2, "True", 7, "In"}).ok(),
        "branch true link ok");
  (void)h.add_node(make_function_node(8, "Alt"));
  check(contains(h.add_link({8, "Out", 7, "In"}).error,
                 "NodeGraphInputPinOccupied"),
        "single exec input occupancy named");
  // Output fan-out is allowed.
  check(h.add_link({2, "True", 8, "In"}).ok(),
        "exec output fan-out ok");
  check(h.output_links(2, "True").size() == 2,
        "fan-out links listed");

  // Cycle refusal (exec and data).
  NodeGraph cyc;
  (void)cyc.add_node(make_function_node(1, "A"));
  (void)cyc.add_node(make_function_node(2, "B"));
  check(cyc.add_link({1, "Out", 2, "In"}).ok(), "A->B ok");
  check(contains(cyc.add_link({2, "Out", 1, "In"}).error,
                 "NodeGraphCycleWouldForm"),
        "exec cycle named");
  check(cyc.links().size() == 1, "cycle link not added");
  NodeGraph dcyc;
  (void)dcyc.add_node(make_function_node(
      1, "A",
      {{"X", PinDirection::Input, PinType::Float},
       {"Y", PinDirection::Output, PinType::Float}}));
  (void)dcyc.add_node(make_function_node(
      2, "B",
      {{"X", PinDirection::Input, PinType::Float},
       {"Y", PinDirection::Output, PinType::Float}}));
  check(dcyc.add_link({1, "Y", 2, "X"}).ok(), "data A->B ok");
  check(contains(dcyc.add_link({2, "Y", 1, "X"}).error,
                 "NodeGraphCycleWouldForm"),
        "data cycle named");

  // Promotion reported on the link result.
  NodeGraph promo;
  (void)promo.add_node(var_get(1, "Score", PinType::Int));
  (void)promo.add_node(make_function_node(
      2, "Show",
      {{"Value", PinDirection::Input, PinType::Float}}));
  const LinkResult pr = promo.add_link({1, "Value", 2, "Value"});
  check(pr.ok() && pr.promoted, "promotion reported");

  // Remove / disconnect / move.
  NodeGraph g2 = make_blueprint();
  const RemoveResult rm = g2.remove_node(2);
  check(rm.ok() && rm.removed_links == 4 &&
            g2.nodes().size() == 7 && g2.links().size() == 4,
        "remove node drops incident links");
  check(contains(g2.remove_node(2).error, "NodeGraphNodeMissing"),
        "remove missing node named");
  check(g2.disconnect_input(8, "Message").ok(),
        "disconnect input ok");
  check(contains(g2.disconnect_input(8, "Message").error,
                 "NodeGraphInputNotConnected"),
        "disconnect unconnected named");
  check(contains(g2.disconnect_input(8, "Out").error,
                 "NodeGraphDisconnectNotInput"),
        "disconnect output pin named");
  check(contains(g2.disconnect_input(8, "Nope").error,
                 "NodeGraphPinMissing"),
        "disconnect missing pin named");
  check(contains(g2.remove_link({1, "Out", 2, "In"}).error,
                 "NodeGraphLinkMissing"),
        "remove missing link named");
  check(g2.move_node(1, 10.0, -5.0).empty() &&
            g2.find_node(1)->x == 10.0,
        "move node ok");
  check(contains(g2.move_node(1, std::numeric_limits<double>::
                                     infinity(),
                              0.0),
                 "NodeGraphNodePositionNotFinite"),
        "move inf named");

  // AICL script node mapping.
  const auto a1 = make_aicl_script_node(1, "a/b.aicl", "LOG 1\n");
  const auto a2 = make_aicl_script_node(1, "a/b.aijs", "LOG 1\n");
  check(a1.ok() && a2.ok() && !a1.node.script_uses_ai &&
            a1.node.pins.size() == 4 &&
            a2.node.pins.size() == a1.node.pins.size(),
        ".aicl/.aijs same node mapping");
  check(a1.node.find_pin("In")->type == PinType::Exec &&
            a1.node.find_pin("Result")->type == PinType::String,
        "script node pin types");
  const auto a3 = make_aicl_script_node(1, "a/b.AICL", "ASK \"x\"\n");
  check(a3.ok() && a3.node.script_uses_ai,
        "uppercase ext accepted, uses_ai recorded");
  check(contains(make_aicl_script_node(1, "a/b.lua", "LOG 1\n")
                     .error,
                 "AICL_BAD_EXTENSION"),
        "bad ext maps host error name");
  check(contains(make_aicl_script_node(1, "a/b.aicl", "").error,
                 "AICL_EMPTY_SOURCE"),
        "empty source maps host error name");
  check(contains(make_aicl_script_node(
                     1, "a/b.aicl", std::string("LO\0G", 4))
                     .error,
                 "AICL_BINARY_SOURCE"),
        "binary source maps host error name");
  const AiclMapping map = aicl_node_mapping(a3.node);
  check(map.ok() && map.extension == ".aicl" && map.uses_ai &&
            !map.ai_policy_widened,
        "aicl mapping descriptor");
  check(contains(aicl_node_mapping(make_event_node(1, "E")).error,
                 "NodeGraphNotAiclScriptNode"),
        "mapping non-script named");

  // AiPolicy: offline always denies, widened refused,
  // non-AI script and plain nodes pass.
  const wf::aicl_host::AiPolicy offline;  // default offline
  check(!offline.online_allowed, "policy default offline");
  const std::string denied =
      authorize_node_execution(a3.node, offline);
  check(contains(denied, "NodeGraphAiOnlineDenied") &&
            contains(denied, "A3=unauthorized") &&
            contains(denied, "AICL_AI_ONLINE_DENIED"),
        "offline AI script denied by name");
  wf::aicl_host::AiPolicy widened;
  widened.online_allowed = true;
  check(contains(authorize_node_execution(a3.node, widened),
                 "NodeGraphAiPolicyWideningRefused"),
        "widened policy refused, A3 not editor's to grant");
  check(authorize_node_execution(a1.node, offline).empty(),
        "non-AI script runs offline");
  check(authorize_node_execution(make_event_node(1, "E"), offline)
            .empty(),
        "plain node needs no AI authorization");
  check(contains(describe_graph(g), "NOT_VERIFIED") &&
            contains(describe_graph(g), "ai_policy_widened=false"),
        "describe graph honesty");
}

// ---- material graph editor ------------------------------------
using namespace wf::editor::material56;

EditorMatNode mat_node(std::uint32_t id, MatNodeKind kind) {
  EditorMatNode n;
  n.id = id;
  n.kind = kind;
  return n;
}
EditorMatNode const_node(std::uint32_t id, MatType type, float a,
                         float b = 0.0f, float c = 0.0f,
                         float d = 0.0f) {
  EditorMatNode n = mat_node(id, MatNodeKind::Constant);
  n.params.const_type = type;
  n.params.const_value = {a, b, c, d};
  return n;
}

MaterialEditorDoc make_material() {
  MaterialEditorDoc doc;
  (void)doc.add_node(const_node(1, MatType::Vec3, 1.0f, 0.5f, 0.25f));
  (void)doc.add_node(const_node(2, MatType::Scalar, 0.4f));
  EditorMatNode tex = mat_node(3, MatNodeKind::TextureSample);
  tex.params.texture_name = "albedo";
  tex.params.pattern = wf::render::MatTexPattern::Solid;
  tex.params.color_a = {0.2f, 0.4f, 0.6f, 1.0f};
  (void)doc.add_node(tex);
  (void)doc.add_node(mat_node(4, MatNodeKind::Rgb));
  (void)doc.add_node(mat_node(5, MatNodeKind::Multiply));
  (void)doc.add_node(mat_node(6, MatNodeKind::PbrOutput));
  (void)doc.connect(3, 4, 0);
  (void)doc.connect(4, 5, 0);
  (void)doc.connect(1, 5, 1);
  (void)doc.connect(5, 6, 0);
  (void)doc.connect(2, 6, 1);
  return doc;
}

void test_material() {
  check(!wf::editor::material56::kRealWindowVerified && !kRealGpuVerified,
        "material56 not verified flags");
  MaterialEditorDoc doc = make_material();
  check(doc.nodes().size() == 6 && doc.links().size() == 5 &&
            doc.output_id() == 6,
        "material doc built");
  check(doc.validate().empty(), "material doc validates");
  check(doc.find_node(6)->label == "PbrOutput",
        "label defaults to kind name");
  const MatEvalResult ev = doc.evaluate(MatEvalContext{});
  check(ev.ok() && near(ev.pbr.basecolor.x, 0.2, 1e-6) &&
            near(ev.pbr.basecolor.y, 0.2, 1e-6) &&
            near(ev.pbr.basecolor.z, 0.15, 1e-6) &&
            near(ev.pbr.roughness, 0.4, 1e-6),
        "evaluate through rebuilt render graph");
  const MatCodeResult code = doc.generate_glsl();
  check(code.ok() && contains(code.code, "wf_material_eval") &&
            contains(code.code, "u_tex_albedo"),
        "glsl text through render graph");

  // Slot rows for the panel.
  const std::vector<SlotInfo> slots = doc.input_slots(6);
  check(slots.size() == 6 && slots[0].name == "BaseColor" &&
            slots[0].expected_components == 3 &&
            slots[0].required && slots[0].connected_from == 5 &&
            slots[1].name == "Roughness" &&
            slots[1].expected_components == 1 &&
            !slots[2].required && slots[2].connected_from == 0,
        "pbr output slot info");
  check(doc.input_slots(99).empty(), "slot info missing node");
  check(std::string(mat_slot_name(MatNodeKind::Mix, 2)) ==
                "Alpha" &&
            std::string(mat_slot_name(MatNodeKind::Clamp, 1)) ==
                "Min",
        "slot names");

  // Deterministic rebuild: insertion order does not
  // change generated code.
  MaterialEditorDoc shuffled;
  (void)shuffled.add_node(mat_node(6, MatNodeKind::PbrOutput));
  (void)shuffled.add_node(mat_node(5, MatNodeKind::Multiply));
  (void)shuffled.add_node(mat_node(4, MatNodeKind::Rgb));
  EditorMatNode tex = mat_node(3, MatNodeKind::TextureSample);
  tex.params.texture_name = "albedo";
  tex.params.pattern = wf::render::MatTexPattern::Solid;
  tex.params.color_a = {0.2f, 0.4f, 0.6f, 1.0f};
  (void)shuffled.add_node(tex);
  (void)shuffled.add_node(const_node(2, MatType::Scalar, 0.4f));
  (void)shuffled.add_node(
      const_node(1, MatType::Vec3, 1.0f, 0.5f, 0.25f));
  (void)shuffled.connect(2, 6, 1);
  (void)shuffled.connect(5, 6, 0);
  (void)shuffled.connect(1, 5, 1);
  (void)shuffled.connect(4, 5, 0);
  (void)shuffled.connect(3, 4, 0);
  check(shuffled.generate_glsl().code == code.code,
        "glsl independent of insertion order");

  // Node / param refusals.
  MaterialEditorDoc h;
  check(contains(h.add_node(mat_node(0, MatNodeKind::Uv)),
                 "MaterialEditorNodeIdZero"),
        "mat node id zero named");
  check(h.add_node(mat_node(1, MatNodeKind::PbrOutput)).empty(),
        "add output ok");
  check(contains(h.add_node(mat_node(1, MatNodeKind::Uv)),
                 "MaterialEditorDuplicateNodeId"),
        "mat duplicate id named");
  check(contains(h.add_node(mat_node(2, MatNodeKind::PbrOutput)),
                 "MaterialEditorDuplicateOutput"),
        "second output named");
  EditorMatNode bad = mat_node(2, MatNodeKind::Uv);
  bad.y = std::numeric_limits<double>::quiet_NaN();
  check(contains(h.add_node(bad),
                 "MaterialEditorNodePositionNotFinite"),
        "mat NaN position named");
  bad = mat_node(2, MatNodeKind::TextureSample);  // no name
  check(contains(h.add_node(bad),
                 "MaterialEditorTextureNameEmpty"),
        "texture name empty named");
  bad.params.texture_name = "t";
  bad.params.uv_scale = 0.0f;
  check(contains(h.add_node(bad), "MaterialEditorParamInvalid"),
        "uv_scale named");
  bad = mat_node(2, MatNodeKind::Fresnel);
  bad.params.fresnel_exponent = -1.0f;
  check(contains(h.add_node(bad), "MaterialEditorParamInvalid"),
        "fresnel exponent named");
  bad = const_node(2, MatType::Scalar,
                   std::numeric_limits<float>::infinity());
  check(contains(h.add_node(bad),
                 "MaterialEditorParamNotFinite"),
        "const inf named");
  check(h.nodes().size() == 1, "mat refusals untouched");

  // set_params edits + refusals.
  (void)h.add_node(const_node(2, MatType::Scalar, 0.5f));
  MatNodeParams p;
  p.const_type = MatType::Scalar;
  p.const_value = {0.9f, 0.0f, 0.0f, 0.0f};
  check(h.set_params(2, p).empty() &&
            h.find_node(2)->params.const_value[0] == 0.9f,
        "set_params ok");
  p.const_value = {std::numeric_limits<float>::quiet_NaN(), 0, 0, 0};
  check(contains(h.set_params(2, p),
                 "MaterialEditorParamNotFinite") &&
            h.find_node(2)->params.const_value[0] == 0.9f,
        "set_params refusal untouched");
  check(contains(h.set_params(99, p),
                 "MaterialEditorNodeMissing"),
        "set_params missing named");
  check(h.move_node(2, 3.0, 4.0).empty() &&
            h.find_node(2)->x == 3.0,
        "mat move ok");

  // Connect refusals.
  MaterialEditorDoc c;
  (void)c.add_node(const_node(1, MatType::Vec2, 0.1f, 0.2f));
  (void)c.add_node(const_node(2, MatType::Scalar, 0.5f));
  EditorMatNode ctex = mat_node(3, MatNodeKind::TextureSample);
  ctex.params.texture_name = "t";
  (void)c.add_node(ctex);
  (void)c.add_node(mat_node(4, MatNodeKind::PbrOutput));
  check(contains(c.connect(99, 4, 0),
                 "MaterialEditorLinkFromNodeMissing"),
        "connect from missing named");
  check(contains(c.connect(1, 99, 0),
                 "MaterialEditorLinkToNodeMissing"),
        "connect to missing named");
  check(contains(c.connect(4, 4, 0), "MaterialEditorSelfLink"),
        "mat self link named");
  (void)c.add_node(mat_node(5, MatNodeKind::Add));
  check(contains(c.connect(4, 5, 0),
                 "MaterialEditorOutputHasNoValue"),
        "output as source named");
  check(contains(c.connect(1, 4, 6),
                 "MaterialEditorSlotOutOfRange"),
        "slot out of range named");
  check(contains(c.connect(1, 4, 0),
                 "MaterialEditorPinTypeMismatch"),
        "vec2 into basecolor named early");
  check(contains(c.connect(3, 4, 1),
                 "MaterialEditorPinTypeMismatch"),
        "vec4 into roughness named early");
  check(c.connect(2, 4, 0).empty(),
        "scalar broadcast into basecolor allowed");
  check(contains(c.connect(2, 4, 0),
                 "MaterialEditorSlotOccupied"),
        "slot occupied named");
  check(c.disconnect(4, 0).ok(), "disconnect slot ok");
  check(contains(c.disconnect(4, 0).error,
                 "MaterialEditorSlotNotConnected"),
        "disconnect unconnected named");
  check(contains(c.disconnect(4, 9).error,
                 "MaterialEditorSlotOutOfRange"),
        "disconnect bad slot named");
  check(contains(c.disconnect(99, 0).error,
                 "MaterialEditorNodeMissing"),
        "disconnect missing node named");

  // Cycle through promotion nodes.
  MaterialEditorDoc cyc;
  (void)cyc.add_node(mat_node(1, MatNodeKind::Add));
  (void)cyc.add_node(mat_node(2, MatNodeKind::Add));
  check(cyc.connect(1, 2, 0).empty(), "add A->B ok");
  check(contains(cyc.connect(2, 1, 0),
                 "MaterialEditorCycleWouldForm"),
        "mat cycle named");

  // Validate-level refusals from the render graph.
  MaterialEditorDoc no_out;
  (void)no_out.add_node(const_node(1, MatType::Scalar, 0.5f));
  check(contains(no_out.validate(), "NoOutput"),
        "no output named at validate");
  MaterialEditorDoc missing;
  (void)missing.add_node(mat_node(1, MatNodeKind::PbrOutput));
  check(contains(missing.validate(), "MissingInput"),
        "missing required input named at validate");
  check(contains(missing.evaluate(MatEvalContext{}).error,
                 "MissingInput"),
        "evaluate missing input named");
  MaterialEditorDoc promo;
  (void)promo.add_node(const_node(1, MatType::Vec2, 0.1f, 0.2f));
  (void)promo.add_node(
      const_node(2, MatType::Vec3, 0.1f, 0.2f, 0.3f));
  (void)promo.add_node(mat_node(3, MatNodeKind::Add));
  (void)promo.add_node(const_node(4, MatType::Scalar, 0.5f));
  (void)promo.add_node(mat_node(5, MatNodeKind::PbrOutput));
  (void)promo.connect(1, 3, 0);
  (void)promo.connect(2, 3, 1);
  (void)promo.connect(3, 5, 0);
  (void)promo.connect(4, 5, 1);
  check(contains(promo.validate(), "TypeMismatch"),
        "vec2+vec3 promotion mismatch named at validate");

  // Remove node drops links; output removal revalidates.
  MaterialEditorDoc d2 = make_material();
  const MatRemoveResult rm = d2.remove_node(5);
  check(rm.ok() && rm.removed_links == 3 &&
            d2.links().size() == 2,
        "mat remove node drops links");
  check(contains(d2.remove_node(5).error,
                 "MaterialEditorNodeMissing"),
        "mat remove missing named");
  check(contains(d2.validate(), "MissingInput"),
        "validate after remove names missing input");
  check(contains(describe_doc(doc), "NOT_VERIFIED"),
        "describe doc honesty");
}

// ---- sequencer panel ------------------------------------------
using namespace wf::editor::sequencer56;

PanelClip make_clip(std::uint64_t id, std::uint64_t track,
                    TrackKind kind, const std::string& name,
                    double start, double end) {
  PanelClip c;
  c.id = id;
  c.track_id = track;
  c.clip.name = name;
  c.clip.kind = kind;
  c.clip.start_s = start;
  c.clip.end_s = end;
  return c;
}
SeqKey key(double t, double v, Ease ease = Ease::Linear) {
  SeqKey k;
  k.t = t;
  k.value = v;
  k.ease_to_next = ease;
  return k;
}

SequencerPanel make_panel() {
  SequencerPanel p(10.0, 30.0);
  (void)p.add_track({1, TrackKind::Camera, "Camera", false, false});
  (void)p.add_track(
      {2, TrackKind::Transform, "Hero", false, false});
  (void)p.add_track(
      {3, TrackKind::Subtitle, "Subs", false, false});
  (void)p.add_track(
      {4, TrackKind::AudioEvent, "Audio", false, false});
  PanelClip cam = make_clip(10, 1, TrackKind::Camera, "CamA",
                            0.0, 10.0);
  cam.clip.channels["pos.x"] = {key(0, 0), key(10, 10)};
  cam.clip.channels["fov_deg"] = {key(0, 40, Ease::EaseInOut),
                                  key(10, 60)};
  (void)p.add_clip(cam);
  PanelClip hero = make_clip(11, 2, TrackKind::Transform,
                             "HeroMove", 2.0, 6.0);
  hero.clip.channels["pos.y"] = {key(0, 0), key(4, 4)};
  (void)p.add_clip(hero);
  PanelClip subs = make_clip(12, 3, TrackKind::Subtitle, "SubsA",
                             0.0, 10.0);
  subs.clip.events = {{1.0, 2.0, "hello"}, {5.0, 1.0, "world"}};
  (void)p.add_clip(subs);
  PanelClip audio = make_clip(13, 4, TrackKind::AudioEvent,
                              "AudioA", 0.0, 10.0);
  audio.clip.events = {{3.0, 0.0, "ding"}};
  (void)p.add_clip(audio);
  return p;
}

void test_sequencer() {
  check(!wf::editor::sequencer56::kRealWindowVerified && !kRealPlaybackVerified,
        "sequencer56 not verified flags");
  SequencerPanel p = make_panel();
  check(p.validate_panel().empty() && p.tracks().size() == 4 &&
            p.clips().size() == 4,
        "panel built");
  const BuildResult built = p.build();
  check(built.ok() && built.clips_included == 4 &&
            built.clips_muted_out == 0,
        "build includes all clips");

  // M10 evaluation through the panel.
  EvalResult ev = p.evaluate_at(5.0, 4.9);
  check(ev.ok() && near(ev.snapshot.camera_pos.x, 5.0, 1e-6) &&
            near(ev.snapshot.camera_fov_deg, 50.0, 1e-6),
        "camera channels evaluated");
  check(near(ev.snapshot.transform_pos.y, 3.375, 1e-6),
        "transform channel hermite evaluated");
  check(ev.snapshot.subtitle == "world" &&
            ev.snapshot.audio_events_fired.empty(),
        "subtitle active, no audio crossed");
  ev = p.evaluate_at(3.1, 2.9);
  check(ev.ok() && ev.snapshot.audio_events_fired.size() == 1 &&
            ev.snapshot.audio_events_fired[0] == "ding" &&
            ev.snapshot.subtitle.empty(),
        "audio event crossed, subtitle gap");
  check(contains(p.evaluate_at(11.0, 0.0).error,
                 "SequencerPanelEvaluateTimeInvalid"),
        "evaluate outside duration named");
  check(contains(p.evaluate_at(
                     std::numeric_limits<double>::quiet_NaN(), 0.0)
                     .error,
                 "SequencerPanelEvaluateTimeInvalid"),
        "evaluate NaN named");

  // Muted track excluded from build and evaluation.
  check(p.set_track_muted(2, true).empty(), "mute hero track");
  const BuildResult muted = p.build();
  check(muted.clips_included == 3 && muted.clips_muted_out == 1,
        "muted clip excluded from build");
  ev = p.evaluate_at(5.0, 4.9);
  check(ev.ok() && near(ev.snapshot.transform_pos.y, 0.0, 1e-6),
        "muted transform back to default");
  check(p.set_track_muted(2, false).empty(), "unmute hero");
  check(contains(p.set_track_muted(99, true),
                 "SequencerPanelTrackMissing"),
        "mute missing track named");

  // Deterministic build regardless of insertion order.
  SequencerPanel q(10.0, 30.0);
  (void)q.add_track({4, TrackKind::AudioEvent, "Audio", false,
                     false});
  (void)q.add_track({3, TrackKind::Subtitle, "Subs", false,
                     false});
  (void)q.add_track({2, TrackKind::Transform, "Hero", false,
                     false});
  (void)q.add_track({1, TrackKind::Camera, "Camera", false,
                     false});
  PanelClip audio = make_clip(13, 4, TrackKind::AudioEvent,
                              "AudioA", 0.0, 10.0);
  audio.clip.events = {{3.0, 0.0, "ding"}};
  PanelClip subs = make_clip(12, 3, TrackKind::Subtitle, "SubsA",
                             0.0, 10.0);
  subs.clip.events = {{1.0, 2.0, "hello"}, {5.0, 1.0, "world"}};
  PanelClip hero = make_clip(11, 2, TrackKind::Transform,
                             "HeroMove", 2.0, 6.0);
  hero.clip.channels["pos.y"] = {key(0, 0), key(4, 4)};
  PanelClip cam = make_clip(10, 1, TrackKind::Camera, "CamA",
                            0.0, 10.0);
  cam.clip.channels["pos.x"] = {key(0, 0), key(10, 10)};
  cam.clip.channels["fov_deg"] = {key(0, 40, Ease::EaseInOut),
                                  key(10, 60)};
  (void)q.add_clip(audio);
  (void)q.add_clip(subs);
  (void)q.add_clip(hero);
  (void)q.add_clip(cam);
  check(q.evaluate_at(5.0, 4.9).snapshot.hash ==
            p.evaluate_at(5.0, 4.9).snapshot.hash,
        "snapshot hash insertion-order independent");

  // Playhead / transport.
  SequencerPanel t(10.0, 30.0);
  check(contains(t.advance(1.0).error,
                 "SequencerPanelAdvanceWhilePaused"),
        "advance while paused named");
  SeekResult sr = t.seek(2.5);
  check(sr.ok() && !sr.clamped && near(t.playhead_s(), 2.5),
        "seek ok");
  sr = t.seek(99.0);
  check(sr.ok() && sr.clamped && near(t.playhead_s(), 10.0),
        "seek clamps high reported");
  sr = t.seek(-1.0);
  check(sr.ok() && sr.clamped && near(t.playhead_s(), 0.0),
        "seek clamps low reported");
  check(contains(t.seek(std::numeric_limits<double>::quiet_NaN())
                     .error,
                 "SequencerPanelSeekNotFinite"),
        "seek NaN named");
  sr = t.seek_frame(45);
  check(sr.ok() && near(t.playhead_s(), 1.5) &&
            t.playhead_frame() == 45,
        "seek frame exact");
  sr = t.step_frames(15);
  check(sr.ok() && near(t.playhead_s(), 2.0) &&
            t.playhead_frame() == 60,
        "step frames");
  sr = t.step_frames(-1000);
  check(sr.ok() && sr.clamped && near(t.playhead_s(), 0.0),
        "step frames clamp reported");
  check(t.play().empty() && t.playing(), "play");
  AdvanceResult ar = t.advance(3.0);
  check(ar.ok() && ar.moved && !ar.ended &&
            near(t.playhead_s(), 3.0),
        "advance moves playhead");
  check(contains(t.advance(-1.0).error,
                 "SequencerPanelAdvanceDtInvalid"),
        "advance negative dt named");
  ar = t.advance(100.0);
  check(ar.ok() && ar.ended && !t.playing() &&
            near(t.playhead_s(), 10.0),
        "advance parks at end, pauses");
  check(t.play().empty() && near(t.playhead_s(), 0.0),
        "play at end restarts range");
  check(t.pause().empty() && !t.playing(), "pause");
  (void)t.seek(4.0);
  check(t.stop().empty() && near(t.playhead_s(), 0.0) &&
            !t.playing(),
        "stop returns to range start");

  // Work range + loop + rate.
  check(contains(t.set_range(5.0, 5.0),
                 "SequencerPanelRangeInvalid"),
        "empty range named");
  check(contains(t.set_range(-1.0, 5.0),
                 "SequencerPanelRangeInvalid"),
        "range below zero named");
  check(contains(t.set_range(0.0, 11.0),
                 "SequencerPanelRangeInvalid"),
        "range past duration named");
  check(t.set_range(2.0, 4.0).empty() && t.has_range(),
        "set range ok");
  (void)t.set_loop(true);
  (void)t.seek(3.5);
  (void)t.play();
  ar = t.advance(1.0);  // 3.5+1 wraps in [2,4] -> 2.5
  check(ar.ok() && ar.loops == 1 && near(t.playhead_s(), 2.5) &&
            t.playing(),
        "loop wraps in work range");
  ar = t.advance(5.0);  // 2.5+5: two full spans + 1 -> 3.5? span2
  check(ar.ok() && ar.loops == 2 && near(t.playhead_s(), 3.5),
        "loop multiple wraps counted");
  check(contains(t.set_rate(0.0), "SequencerPanelRateInvalid"),
        "zero rate named");
  check(contains(t.set_rate(9.0), "SequencerPanelRateInvalid"),
        "rate too large named");
  check(t.set_rate(-1.0).empty(), "reverse rate ok");
  ar = t.advance(1.0);  // 3.5-1 wraps -> 3.5? [2,4]: 2.5 no wrap
  check(ar.ok() && ar.loops == 0 && near(t.playhead_s(), 2.5),
        "reverse advance");
  ar = t.advance(1.0);  // 2.5-1=1.5 wraps to 3.5
  check(ar.ok() && ar.loops == 1 && near(t.playhead_s(), 3.5),
        "reverse loop wraps");
  (void)t.set_loop(false);
  ar = t.advance(10.0);
  check(ar.ok() && ar.ended && near(t.playhead_s(), 2.0) &&
            !t.playing(),
        "reverse parks at range start");
  check(t.clear_range().empty() && !t.has_range(),
        "clear range ok");
  check(contains(t.set_fps(0.0), "SequencerPanelFpsInvalid"),
        "fps zero named");
  check(contains(t.set_fps(1000.0), "SequencerPanelFpsInvalid"),
        "fps too large named");
  check(t.set_fps(24.0).empty() && near(t.fps(), 24.0),
        "set fps ok");
  SequencerPanel bad_panel(-1.0, 30.0);
  check(contains(bad_panel.validate_panel(),
                 "SequencerPanelDurationInvalid"),
        "bad constructor duration named");
  check(contains(bad_panel.seek(0.0).error,
                 "SequencerPanelDurationInvalid"),
        "ops on invalid panel refused");

  // Track / clip editing refusals.
  SequencerPanel e = make_panel();
  check(contains(e.add_track({0, TrackKind::Camera, "X", false,
                              false}),
                 "SequencerPanelTrackIdZero"),
        "track id zero named");
  check(contains(e.add_track({1, TrackKind::Camera, "X", false,
                              false}),
                 "SequencerPanelDuplicateTrackId"),
        "duplicate track named");
  check(contains(e.add_track({9, TrackKind::Camera, "", false,
                              false}),
                 "SequencerPanelTrackNameEmpty"),
        "track name empty named");
  check(contains(e.add_clip(make_clip(10, 1, TrackKind::Camera,
                                      "Dup", 0.0, 1.0)),
                 "SequencerPanelDuplicateClipId"),
        "duplicate clip named");
  check(contains(e.add_clip(make_clip(20, 99, TrackKind::Camera,
                                      "Orphan", 0.0, 1.0)),
                 "SequencerPanelClipTrackMissing"),
        "clip track missing named");
  check(contains(e.add_clip(make_clip(20, 1, TrackKind::Transform,
                                      "Wrong", 0.0, 1.0)),
                 "SequencerPanelClipKindMismatch"),
        "clip kind mismatch named");
  check(contains(e.add_clip(make_clip(20, 1, TrackKind::Camera,
                                      "", 0.0, 1.0)),
                 "SequencerPanelClipNameEmpty"),
        "clip name empty named");
  check(contains(e.add_clip(make_clip(20, 1, TrackKind::Camera,
                                      "Back", 5.0, 5.0)),
                 "SequencerPanelClipRangeInvalid"),
        "clip empty range named");
  check(contains(e.add_clip(make_clip(20, 1, TrackKind::Camera,
                                      "Long", 9.0, 11.0)),
                 "SequencerPanelClipRangeInvalid"),
        "clip past duration named");
  PanelClip fade = make_clip(20, 1, TrackKind::Camera, "Fade",
                             0.0, 2.0);
  fade.clip.fade_in_s = 1.5;
  fade.clip.fade_out_s = 1.0;
  check(contains(e.add_clip(fade),
                 "SequencerPanelClipFadeInvalid"),
        "fades exceeding length named");
  PanelClip unordered = make_clip(20, 1, TrackKind::Camera,
                                  "Keys", 0.0, 4.0);
  unordered.clip.channels["pos.x"] = {key(2, 0), key(1, 1)};
  check(contains(e.add_clip(unordered),
                 "SequencerPanelKeysNotOrdered"),
        "unordered keys named");
  PanelClip key_out = make_clip(20, 1, TrackKind::Camera, "Keys",
                                0.0, 4.0);
  key_out.clip.channels["pos.x"] = {key(5, 0)};
  check(contains(e.add_clip(key_out),
                 "SequencerPanelKeyTimeOutOfClip"),
        "key outside clip named");
  PanelClip ev_out = make_clip(20, 3, TrackKind::Subtitle, "Ev",
                               0.0, 4.0);
  ev_out.clip.events = {{9.0, 1.0, "late"}};
  check(contains(e.add_clip(ev_out),
                 "SequencerPanelEventOutOfClip"),
        "event outside clip named");
  check(e.clips().size() == 4, "clip refusals untouched");

  // Move / trim.
  check(e.move_clip(11, 3.0).empty() &&
            near(e.find_clip(11)->clip.start_s, 3.0) &&
            near(e.find_clip(11)->clip.end_s, 7.0),
        "move clip keeps length");
  check(contains(e.move_clip(11, 8.0),
                 "SequencerPanelClipRangeInvalid"),
        "move past duration named");
  check(contains(e.move_clip(99, 0.0),
                 "SequencerPanelClipMissing"),
        "move missing clip named");
  check(contains(e.trim_clip(11, 3.0, 5.0),
                 "SequencerPanelKeyTimeOutOfClip"),
        "trim cutting keys named");
  check(e.trim_clip(11, 3.0, 8.0).empty() &&
            near(e.find_clip(11)->clip.end_s, 8.0),
        "trim extend ok");
  check(e.trim_clip(11, 3.0, 7.0).empty(), "trim back ok");

  // Keyframe editing.
  check(e.add_key(11, "pos.y", key(2, 1.5)).empty(),
        "add key ok");
  const auto& hero_keys =
      e.find_clip(11)->clip.channels.at("pos.y");
  check(hero_keys.size() == 3 && near(hero_keys[1].t, 2.0),
        "key inserted in time order");
  check(contains(e.add_key(11, "pos.y", key(2, 9.0)),
                 "SequencerPanelKeyDuplicateTime"),
        "duplicate key time named");
  check(contains(e.add_key(11, "pos.y", key(99, 0.0)),
                 "SequencerPanelKeyTimeOutOfClip"),
        "add key outside clip named");
  check(contains(e.add_key(11, "", key(1, 0.0)),
                 "SequencerPanelChannelNameEmpty"),
        "empty channel named");
  check(contains(e.add_key(99, "pos.y", key(1, 0.0)),
                 "SequencerPanelClipMissing"),
        "add key missing clip named");
  check(e.move_key(11, "pos.y", 2.0, 3.0).empty() &&
            near(e.find_clip(11)
                     ->clip.channels.at("pos.y")[1]
                     .t,
                 3.0),
        "move key ok, order kept");
  check(contains(e.move_key(11, "pos.y", 3.0, 4.0),
                 "SequencerPanelKeyDuplicateTime"),
        "move key onto existing named");
  check(contains(e.move_key(11, "pos.y", 1.0, 1.5),
                 "SequencerPanelKeyMissing"),
        "move missing key named");
  check(contains(e.move_key(11, "nope", 0.0, 1.0),
                 "SequencerPanelChannelMissing"),
        "move key missing channel named");
  check(e.remove_key(11, "pos.y", 3.0).empty(), "remove key ok");
  check(contains(e.remove_key(11, "pos.y", 3.0),
                 "SequencerPanelKeyMissing"),
        "remove key twice named");

  // Markers.
  const std::vector<KeyMarker> markers =
      e.keyframes_in_range(0.0, 10.0);
  check(markers.size() == 6, "all key markers listed");
  bool sorted = true;
  for (std::size_t i = 1; i < markers.size(); ++i)
    if (markers[i].global_t < markers[i - 1].global_t)
      sorted = false;
  check(sorted && near(markers.front().global_t, 0.0),
        "key markers sorted by global time");
  check(e.keyframes_in_range(0.0, 1.0).size() == 2,
        "key markers range filtered");
  const std::vector<EventMarker> events =
      e.events_in_range(0.0, 10.0);
  check(events.size() == 3 && events[0].id == "hello" &&
            events[1].id == "ding" && events[2].id == "world",
        "event markers sorted");

  // Locked track refuses edits; removal counts clips.
  check(e.set_track_locked(2, true).empty(), "lock hero track");
  check(contains(e.add_clip(make_clip(30, 2, TrackKind::Transform,
                                      "No", 0.0, 1.0)),
                 "SequencerPanelTrackLocked"),
        "add clip on locked track named");
  check(contains(e.move_clip(11, 0.0),
                 "SequencerPanelTrackLocked"),
        "move clip on locked track named");
  check(contains(e.add_key(11, "pos.y", key(1, 0.0)),
                 "SequencerPanelTrackLocked"),
        "add key on locked track named");
  check(contains(e.remove_clip(11).error,
                 "SequencerPanelTrackLocked"),
        "remove clip on locked track named");
  check(contains(e.remove_track(2).error,
                 "SequencerPanelTrackLocked"),
        "remove locked track named");
  check(e.set_track_locked(2, false).empty(), "unlock hero");
  const PanelRemoveResult rt = e.remove_track(2);
  check(rt.ok() && rt.removed_clips == 1 &&
            e.find_clip(11) == nullptr,
        "remove track drops its clips");
  check(contains(e.remove_track(2).error,
                 "SequencerPanelTrackMissing"),
        "remove track twice named");
  check(e.remove_clip(13).ok(), "remove clip ok");
  check(contains(e.remove_clip(13).error,
                 "SequencerPanelClipMissing"),
        "remove clip twice named");

  // Duration edits.
  SequencerPanel d = make_panel();
  check(contains(d.set_duration(5.0),
                 "SequencerPanelDurationShrinksBelowClips"),
        "shrink below clips named");
  check(contains(d.set_duration(0.0),
                 "SequencerPanelDurationInvalid"),
        "zero duration named");
  (void)d.seek(9.0);
  check(d.set_duration(20.0).empty() &&
            near(d.duration_s(), 20.0) &&
            near(d.playhead_s(), 9.0),
        "grow duration ok, playhead kept");
  check(contains(describe_panel(d), "NOT_VERIFIED"),
        "describe panel honesty");
}
}  // namespace

int main() {
  test_blueprint();
  test_material();
  test_sequencer();
  std::printf(
      "editor56 checks=%d fail=%d real_window=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED real_playback=NOT_VERIFIED "
      "aicl_execution=NOT_VERIFIED\n",
      g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
