// Headless Dear ImGui integration checks (ADR-0008): UI logic must produce
// draw data without a window or GPU so editor panels stay testable in CI.
// Pixel-level verification arrives with the RHI UI renderer (WF-M3-005/006).

#include "catch_amalgamated.hpp"
#include "imgui.h"

namespace {

struct ImGuiFixture {
  ImGuiFixture() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(960.0f, 540.0f);
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;  // no settings file in tests
    // Build the font atlas so text widgets can emit vertices.
    unsigned char* pixels = nullptr;
    int width = 0;
    int height = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    REQUIRE(pixels != nullptr);
    REQUIRE(width > 0);
    REQUIRE(height > 0);
  }
  ~ImGuiFixture() { ImGui::DestroyContext(); }
};

}  // namespace

TEST_CASE("imgui produces draw data headlessly", "[unit]") {
  ImGuiFixture fixture;
  // ImGui settles window layout on the second frame; the first frame of a
  // fresh context legitimately produces no draw lists.
  for (int frame = 0; frame < 2; ++frame) {
    ImGui::NewFrame();
    ImGui::Begin("Hierarchy");
    ImGui::Text("Root");
    if (ImGui::TreeNode("Child")) {
      ImGui::Text("Leaf");
      ImGui::TreePop();
    }
    ImGui::End();
    ImGui::Begin("Inspector");
    float position[3] = {1.0f, 2.0f, 3.0f};
    ImGui::DragFloat3("Position", position);
    bool visible = true;
    ImGui::Checkbox("Visible", &visible);
    ImGui::End();
    ImGui::Render();
  }

  ImDrawData* draw_data = ImGui::GetDrawData();
  REQUIRE(draw_data != nullptr);
  REQUIRE(draw_data->TotalVtxCount > 0);
  REQUIRE(draw_data->TotalIdxCount > 0);
  REQUIRE(draw_data->CmdListsCount >= 1);
  REQUIRE(draw_data->DisplaySize.x == 960.0f);
  REQUIRE(draw_data->DisplaySize.y == 540.0f);
}

TEST_CASE("imgui consumes injected input state", "[unit]") {
  ImGuiFixture fixture;
  ImGuiIO& io = ImGui::GetIO();
  io.AddMousePosEvent(100.0f, 120.0f);
  io.AddMouseButtonEvent(0, true);
  ImGui::NewFrame();
  REQUIRE(ImGui::IsMouseDown(0));
  REQUIRE(io.MousePos.x == 100.0f);
  REQUIRE(io.MousePos.y == 120.0f);
  ImGui::Render();
  io.AddMouseButtonEvent(0, false);
  ImGui::NewFrame();
  REQUIRE_FALSE(ImGui::IsMouseDown(0));
  ImGui::Render();
}

TEST_CASE("imgui keyboard navigation can be enabled", "[unit]") {
  ImGuiFixture fixture;
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  for (int frame = 0; frame < 2; ++frame) {
    ImGui::NewFrame();
    ImGui::Begin("Panel");
    ImGui::Button("Apply");
    ImGui::End();
    ImGui::Render();
  }
  REQUIRE((io.ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard) != 0);
  REQUIRE(ImGui::GetDrawData()->TotalVtxCount > 0);
}
