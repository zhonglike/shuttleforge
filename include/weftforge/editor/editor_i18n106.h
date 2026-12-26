#pragma once

// Shuttleforge editor, 106th cut B group
// (2026-12-27): editor Chinese UI copy layer.
// Cuts 102-105 built the CJK data layer, the
// real cmap read, CFF rasterisation and the
// ImGui atlas merge (headless). This cut gives
// that pipeline real editor copy to carry:
//
//   1. A bilingual (en / zh-CN) string table for
//      the editor chrome: the top menus and menu
//      items that actually exist today (EditorApp
//      build_menu_bar File/Edit/View plus the
//      actions54 builtin menu paths File/Edit/
//      Play/Window; there is no Help menu in the
//      shell today, so none is invented here),
//      all 65 registry73 panel titles and all 14
//      registry categories. Validation is 1:1
//      against the registry, the window75
//      category display names and the actions54
//      builtin labels: a missing translation, a
//      duplicate key, an unknown id, an English
//      mismatch or an empty translation is a
//      named refusal, never a silent gap.
//   2. A language-switch data layer: Language
//      enum (en / zh-CN), switch state with
//      counters, title resolution and strict
//      serialization round-trips for both the
//      state and the table. A missing zh string
//      at resolve time falls back to English
//      ONLY with fallback=true on the result and
//      the fallback counter incremented, so a
//      fallback can never masquerade as a real
//      translation.
//   3. CJK atlas coverage: every codepoint used
//      by the zh copy is collected, deduplicated
//      and checked against the real cmap of the
//      system Noto Sans CJK SC face via cut 103
//      (read-only, in place, never copied or
//      bundled). Missing glyphs are listed by
//      name (U+XXXX); nothing is silently
//      dropped.
//   4. A headless Chinese menu frame: the zh
//      menu titles and a selection of zh panel
//      titles are rasterised by cut 104, merged
//      into a real ImGui atlas by cut 105, drawn
//      in one ImGui NewFrame (menu strip over
//      two panel-title rows) and CPU-rasterised
//      from the draw data, with ink compared
//      against the source glyph bitmaps.
//
// Honest limits: no real window and no GPU
// texture upload are claimed (NOT_VERIFIED);
// the atlas TexID is a dummy handle and pixels
// stay on CPU. The system font is never copied
// into the repo. A3 is not authorised and is
// not done here; AiPolicy is not relaxed; no
// claim of surpassing UE is made. Including
// this header needs the vendored ImGui include
// path and sources at link time (cut-105 route).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/editor_actions54.h"
#include "weftforge/editor/editor_cjk105.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::i18n106 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kFontCopied = false;
inline constexpr bool kFontBundled = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kAiPolicyRelaxed = false;
inline constexpr bool kBeyondUeClaimed = false;

inline constexpr std::size_t kExpectedMenus = 5;
inline constexpr std::size_t kExpectedMenuItems = 27;
inline constexpr std::size_t kExpectedPanels = 65;
inline constexpr std::size_t kExpectedCategories = 14;
inline constexpr std::size_t kMaxEntries = 512;
inline constexpr std::size_t kMaxKeyLength = 96;
inline constexpr std::size_t kMaxTextLength = 192;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("I18n106:") + name + ":" + ctx;
}
inline std::string cp_name(std::uint32_t cp) {
  const char* hex = "0123456789ABCDEF";
  std::string digits;
  std::uint32_t v = cp;
  if (v == 0) digits = "0";
  while (v != 0) {
    digits += hex[v & 0x0f];
    v >>= 4;
  }
  std::reverse(digits.begin(), digits.end());
  while (digits.size() < 4) digits = "0" + digits;
  return "U+" + digits;
}
}  // namespace detail

// ---- UTF-8 ---------------------------------------
// Strict decoder: overlong forms, surrogates,
// codepoints above U+10FFFF and truncated
// sequences are named refusals with byte offset.
inline std::string decode_utf8(
    const std::string& text,
    std::vector<std::uint32_t>* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "decode_utf8");
  std::vector<std::uint32_t> cps;
  std::size_t i = 0;
  while (i < text.size()) {
    const unsigned char lead =
        static_cast<unsigned char>(text[i]);
    std::uint32_t cp = 0;
    std::size_t len = 0;
    std::uint32_t min_cp = 0;
    if (lead < 0x80) {
      cp = lead;
      len = 1;
    } else if (lead >= 0xC2 && lead <= 0xDF) {
      cp = lead & 0x1F;
      len = 2;
      min_cp = 0x80;
    } else if (lead >= 0xE0 && lead <= 0xEF) {
      cp = lead & 0x0F;
      len = 3;
      min_cp = 0x800;
    } else if (lead >= 0xF0 && lead <= 0xF4) {
      cp = lead & 0x07;
      len = 4;
      min_cp = 0x10000;
    } else {
      return detail::err(
          "Utf8InvalidLead",
          "offset=" + std::to_string(i));
    }
    if (i + len > text.size())
      return detail::err(
          "Utf8Truncated", "offset=" + std::to_string(i));
    for (std::size_t k = 1; k < len; ++k) {
      const unsigned char cont =
          static_cast<unsigned char>(text[i + k]);
      if ((cont & 0xC0) != 0x80)
        return detail::err(
            "Utf8InvalidContinuation",
            "offset=" + std::to_string(i + k));
      cp = (cp << 6) | (cont & 0x3F);
    }
    if (cp < min_cp)
      return detail::err("Utf8Overlong",
                         "offset=" + std::to_string(i) +
                             " cp=" + detail::cp_name(cp));
    if (cp >= 0xD800 && cp <= 0xDFFF)
      return detail::err("Utf8Surrogate",
                         "offset=" + std::to_string(i) +
                             " cp=" + detail::cp_name(cp));
    if (cp > 0x10FFFF)
      return detail::err("Utf8OutOfRange",
                         "offset=" + std::to_string(i) +
                             " cp=" + detail::cp_name(cp));
    cps.push_back(cp);
    i += len;
  }
  *out = std::move(cps);
  return "";
}

inline bool is_cjk_codepoint(std::uint32_t cp) {
  return (cp >= 0x4E00 && cp <= 0x9FFF) ||
         (cp >= 0x3400 && cp <= 0x4DBF) ||
         (cp >= 0x20000 && cp <= 0x2A6DF);
}

// ---- String table --------------------------------
enum class EntryKind { Menu, MenuItem, Panel, Category };

inline const char* entry_kind_name(EntryKind kind) {
  switch (kind) {
    case EntryKind::Menu: return "menu";
    case EntryKind::MenuItem: return "menu_item";
    case EntryKind::Panel: return "panel";
    case EntryKind::Category: return "category";
  }
  return "unknown";
}

struct Entry {
  std::string key;  // "menu.file", "panel.shell", ...
  EntryKind kind = EntryKind::Menu;
  std::string en;
  std::string zh;
  bool operator==(const Entry& other) const {
    return key == other.key && kind == other.kind &&
           en == other.en && zh == other.zh;
  }
};

struct Table {
  std::vector<Entry> entries;
  bool window_open = false;  // report only
  bool operator==(const Table& other) const {
    return entries == other.entries &&
           window_open == other.window_open;
  }
  const Entry* find(const std::string& key) const {
    for (const Entry& e : entries)
      if (e.key == key) return &e;
    return nullptr;
  }
  std::size_t count_kind(EntryKind kind) const {
    std::size_t n = 0;
    for (const Entry& e : entries)
      if (e.kind == kind) ++n;
    return n;
  }
};

namespace detail {
inline bool valid_key(const std::string& key) {
  if (key.empty() || key.size() > kMaxKeyLength)
    return false;
  bool segment_start = true;
  for (char c : key) {
    if (c == '.') {
      if (segment_start) return false;
      segment_start = true;
      continue;
    }
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
    if (segment_start && c >= '0' && c <= '9')
      return false;
    segment_start = false;
  }
  return !segment_start;
}
inline std::string kind_prefix(EntryKind kind) {
  return std::string(entry_kind_name(kind)) + ".";
}
}  // namespace detail

inline std::string validate_entry(const Entry& entry) {
  if (!detail::valid_key(entry.key))
    return detail::err("KeyInvalid", "key=" + entry.key);
  const std::string prefix =
      detail::kind_prefix(entry.kind);
  if (entry.key.compare(0, prefix.size(), prefix) != 0)
    return detail::err("KeyKindMismatch",
                       "key=" + entry.key + " kind=" +
                           entry_kind_name(entry.kind));
  if (entry.en.empty())
    return detail::err("EnglishEmptyRefused",
                       "key=" + entry.key);
  if (entry.en.size() > kMaxTextLength ||
      entry.zh.size() > kMaxTextLength)
    return detail::err("TextTooLong", "key=" + entry.key);
  if (entry.en.front() == ' ' || entry.en.back() == ' ')
    return detail::err("EnglishPaddingRefused",
                       "key=" + entry.key);
  for (unsigned char c : entry.en)
    if (c < 0x20 || c > 0x7E)
      return detail::err("EnglishNotAscii",
                         "key=" + entry.key);
  if (entry.zh.empty())
    return detail::err("ChineseEmptyRefused",
                       "key=" + entry.key);
  if (entry.zh.front() == ' ' || entry.zh.back() == ' ')
    return detail::err("ChinesePaddingRefused",
                       "key=" + entry.key);
  std::vector<std::uint32_t> cps;
  const std::string error = decode_utf8(entry.zh, &cps);
  if (!error.empty())
    return error + ":key=" + entry.key;
  bool has_cjk = false;
  for (std::uint32_t cp : cps)
    if (is_cjk_codepoint(cp)) has_cjk = true;
  if (!has_cjk)
    return detail::err("ChineseWithoutCjkRefused",
                       "key=" + entry.key + " zh=" + entry.zh);
  return "";
}

// Internal table shape only; source 1:1 checks
// live in validate_against_sources below.
inline std::string validate_table(const Table& table) {
  if (table.window_open)
    return detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
  if (table.entries.empty())
    return detail::err("TableEmptyRefused", "entries=0");
  if (table.entries.size() > kMaxEntries)
    return detail::err(
        "TableTooLarge",
        "entries=" + std::to_string(table.entries.size()));
  for (const Entry& entry : table.entries) {
    const std::string error = validate_entry(entry);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < table.entries.size(); ++i)
    for (std::size_t j = i + 1; j < table.entries.size();
         ++j) {
      const Entry& a = table.entries[i];
      const Entry& b = table.entries[j];
      if (a.key == b.key)
        return detail::err("DuplicateKeyRefused",
                           "key=" + a.key);
      if (a.kind == b.kind && a.en == b.en)
        return detail::err(
            "DuplicateEnglishRefused",
            "kind=" + std::string(entry_kind_name(a.kind)) +
                " en=" + a.en + " keys=" + a.key + "," +
                b.key);
    }
  return "";
}

// ---- The shipped copy ----------------------------
// English strings are copied from their sources
// (EditorApp menu bar, actions54 builtin labels,
// registry73 panel titles, window75 category
// display names) and validate_against_sources
// proves they still match. Chinese strings use
// common characters only, aiming at full cmap
// coverage of the system face (checked for real
// in the coverage section below).
inline Table default_table() {
  Table table;
  const auto add = [&table](EntryKind kind, const char* id,
                            const char* en, const char* zh) {
    Entry entry;
    entry.key = detail::kind_prefix(kind) + id;
    entry.kind = kind;
    entry.en = en;
    entry.zh = zh;
    table.entries.push_back(std::move(entry));
  };
  // Top menus: EditorApp File/Edit/View plus the
  // Play/Window menu paths of actions54 builtins.
  add(EntryKind::Menu, "file", "File", "文件");
  add(EntryKind::Menu, "edit", "Edit", "编辑");
  add(EntryKind::Menu, "view", "View", "视图");
  add(EntryKind::Menu, "play", "Play", "运行");
  add(EntryKind::Menu, "window", "Window", "窗口");
  // Menu items from EditorApp::build_menu_bar.
  add(EntryKind::MenuItem, "new_project", "New Project",
      "新建项目");
  add(EntryKind::MenuItem, "open_project", "Open Project",
      "打开项目");
  add(EntryKind::MenuItem, "save_project", "Save Project",
      "保存项目");
  add(EntryKind::MenuItem, "quit", "Quit", "退出");
  add(EntryKind::MenuItem, "undo", "Undo", "撤销");
  add(EntryKind::MenuItem, "redo", "Redo", "重做");
  add(EntryKind::MenuItem, "delete_selected",
      "Delete Selected", "删除所选");
  add(EntryKind::MenuItem, "create_object", "Create Object",
      "创建对象");
  add(EntryKind::MenuItem, "history_panel", "History Panel",
      "历史面板");
  add(EntryKind::MenuItem, "aicl_panel", "AICL Panel",
      "AICL面板");
  add(EntryKind::MenuItem, "debug_minimap", "Debug Minimap",
      "调试小地图");
  add(EntryKind::MenuItem, "physics_observatory",
      "Physics Observatory", "物理观测台");
  add(EntryKind::MenuItem, "viewport", "Viewport", "视口");
  add(EntryKind::MenuItem, "panels", "Panels", "面板");
  add(EntryKind::MenuItem, "gizmo_translate",
      "Gizmo: Translate", "平移工具");
  add(EntryKind::MenuItem, "gizmo_rotate", "Gizmo: Rotate",
      "旋转工具");
  add(EntryKind::MenuItem, "gizmo_scale", "Gizmo: Scale",
      "缩放工具");
  add(EntryKind::MenuItem, "gizmo_space_world",
      "Gizmo Space: World", "世界空间");
  add(EntryKind::MenuItem, "gizmo_space_local",
      "Gizmo Space: Local", "本地空间");
  add(EntryKind::MenuItem, "frame_all", "Frame All",
      "框住全部");
  // Menu items from actions54 builtin_action_descs
  // (undo/redo above are the same items).
  add(EntryKind::MenuItem, "save_scene", "Save Scene",
      "保存场景");
  add(EntryKind::MenuItem, "delete_selection", "Delete",
      "删除");
  add(EntryKind::MenuItem, "play", "Play", "运行");
  add(EntryKind::MenuItem, "pause", "Pause", "暂停");
  add(EntryKind::MenuItem, "stop", "Stop", "停止");
  add(EntryKind::MenuItem, "save_layout", "Save Layout",
      "保存布局");
  add(EntryKind::MenuItem, "reset_layout", "Reset Layout",
      "重置布局");
  // The 14 registry categories (window75 display
  // names are the English source).
  add(EntryKind::Category, "core", "Core", "核心");
  add(EntryKind::Category, "scene", "Scene", "场景");
  add(EntryKind::Category, "viewport", "Viewport", "视口");
  add(EntryKind::Category, "content", "Content", "内容");
  add(EntryKind::Category, "rendering", "Rendering",
      "渲染");
  add(EntryKind::Category, "animation", "Animation",
      "动画");
  add(EntryKind::Category, "world", "World", "世界");
  add(EntryKind::Category, "gameplay", "Gameplay", "玩法");
  add(EntryKind::Category, "systems", "Systems", "系统");
  add(EntryKind::Category, "scripting", "Scripting",
      "脚本");
  add(EntryKind::Category, "ai", "AI", "人工智能");
  add(EntryKind::Category, "interface", "Interface",
      "界面");
  add(EntryKind::Category, "platform", "Platform", "平台");
  add(EntryKind::Category, "tools", "Tools", "工具");
  // The 65 registry73 panel titles, registry
  // order; key suffix is the panel id.
  add(EntryKind::Panel, "shell", "Editor shell layout",
      "编辑器外壳布局");
  add(EntryKind::Panel, "panels_data",
      "Panel data adapters", "面板数据适配");
  add(EntryKind::Panel, "cjk_font", "CJK font gap plan",
      "中文字体缺口计划");
  add(EntryKind::Panel, "details_extract",
      "Details field extractor", "详情字段提取");
  add(EntryKind::Panel, "layout_persist",
      "Layout persistence", "布局持久化");
  add(EntryKind::Panel, "viewport_scene",
      "Viewport scene wiring", "视口场景接线");
  add(EntryKind::Panel, "actions", "Menu toolbar actions",
      "菜单工具栏动作");
  add(EntryKind::Panel, "content_thumb",
      "Content thumbnails", "内容缩略图");
  add(EntryKind::Panel, "selection_details",
      "Selection details link", "选择详情关联");
  add(EntryKind::Panel, "viewport_panel",
      "Viewport panel texture", "视口面板纹理");
  add(EntryKind::Panel, "content_import",
      "Content import queue", "内容导入队列");
  add(EntryKind::Panel, "details_writeback",
      "Details writeback undo", "详情写回撤销");
  add(EntryKind::Panel, "outliner_drag",
      "Outliner drag reorder", "大纲拖动排序");
  add(EntryKind::Panel, "viewport_camera",
      "Viewport camera", "视口相机");
  add(EntryKind::Panel, "material_graph", "Material graph",
      "材质图");
  add(EntryKind::Panel, "node_graph", "Blueprint node graph",
      "蓝图节点图");
  add(EntryKind::Panel, "sequencer", "Sequencer timeline",
      "序列器时间线");
  add(EntryKind::Panel, "anim_blueprint",
      "Animation blueprint", "动画蓝图");
  add(EntryKind::Panel, "particle", "Particle system",
      "粒子系统");
  add(EntryKind::Panel, "terrain_brush", "Terrain brush",
      "地形笔刷");
  add(EntryKind::Panel, "console_log", "Output log console",
      "输出日志控制台");
  add(EntryKind::Panel, "multi_viewport",
      "Multi viewport layout", "多视口布局");
  add(EntryKind::Panel, "plugin", "Plugin manifests",
      "插件清单");
  add(EntryKind::Panel, "lighting", "Lighting", "光照");
  add(EntryKind::Panel, "prefab", "Prefab", "预制体");
  add(EntryKind::Panel, "scene_doc", "Scene document",
      "场景文档");
  add(EntryKind::Panel, "audio", "Audio mixer",
      "音频混音器");
  add(EntryKind::Panel, "input", "Input mapping",
      "输入映射");
  add(EntryKind::Panel, "physics", "Physics colliders",
      "物理碰撞体");
  add(EntryKind::Panel, "build", "Build packaging",
      "构建打包");
  add(EntryKind::Panel, "profiler", "Profiler",
      "性能分析器");
  add(EntryKind::Panel, "vcs", "Version control",
      "版本控制");
  add(EntryKind::Panel, "ai_assist", "AI assistant",
      "人工智能助手");
  add(EntryKind::Panel, "localization", "Localization",
      "本地化");
  add(EntryKind::Panel, "ui_editor", "UI editor canvas",
      "界面编辑器画布");
  add(EntryKind::Panel, "navmesh", "Navmesh bake",
      "导航网格烘焙");
  add(EntryKind::Panel, "network", "Network session",
      "网络会话");
  add(EntryKind::Panel, "save", "Save slots", "存档槽位");
  add(EntryKind::Panel, "quest", "Quest dialogue",
      "任务对话");
  add(EntryKind::Panel, "vehicle", "Vehicle", "载具");
  add(EntryKind::Panel, "weather", "Weather environment",
      "天气环境");
  add(EntryKind::Panel, "building", "Building components",
      "建筑组件");
  add(EntryKind::Panel, "ecology", "Ecology vegetation",
      "生态植被");
  add(EntryKind::Panel, "replay", "Replay photo mode",
      "回放拍照模式");
  add(EntryKind::Panel, "character_skeleton",
      "Character skeleton", "角色骨骼");
  add(EntryKind::Panel, "cloth", "Cloth rope", "布料绳索");
  add(EntryKind::Panel, "destruction",
      "Destruction fragments", "破坏碎块");
  add(EntryKind::Panel, "pcg", "PCG scatter",
      "程序化散布");
  add(EntryKind::Panel, "script_vm", "Script VM",
      "脚本虚拟机");
  add(EntryKind::Panel, "streaming", "World streaming",
      "世界流式加载");
  add(EntryKind::Panel, "postfx", "Post processing",
      "后期处理");
  add(EntryKind::Panel, "terrain", "Terrain erosion",
      "地形侵蚀");
  add(EntryKind::Panel, "water", "Water bodies", "水体");
  add(EntryKind::Panel, "accessibility", "Accessibility",
      "无障碍");
  add(EntryKind::Panel, "achievement",
      "Achievements profile", "成就档案");
  add(EntryKind::Panel, "text_font", "Font text",
      "字体文本");
  add(EntryKind::Panel, "cloud_save", "Cloud save",
      "云存档");
  add(EntryKind::Panel, "mobile", "Mobile touch layout",
      "移动端触摸布局");
  add(EntryKind::Panel, "xr", "XR comfort display",
      "扩展现实舒适显示");
  add(EntryKind::Panel, "hot_reload", "Hot update packages",
      "热更新包");
  add(EntryKind::Panel, "mod", "Mod manifests", "模组清单");
  add(EntryKind::Panel, "telemetry", "Telemetry crash",
      "遥测崩溃");
  add(EntryKind::Panel, "adnl", "ADNL character",
      "ADNL角色");
  add(EntryKind::Panel, "behaviour_tree", "Behaviour tree",
      "行为树");
  add(EntryKind::Panel, "character_asset",
      "Character assets VRM", "角色VRM资产");
  return table;
}

// ---- 1:1 source validation -----------------------
// Expected menu/menu-item English copy that lives
// only in EditorApp::build_menu_bar today (the
// View-menu category and panel submenu labels are
// covered by the category/panel entries). If the
// app menu changes, this list and the table must
// change together or validation refuses by name.
struct ExpectedCopy {
  const char* key;
  const char* en;
};
inline constexpr ExpectedCopy kAppMenus[] = {
    {"menu.file", "File"},
    {"menu.edit", "Edit"},
    {"menu.view", "View"}};
inline constexpr ExpectedCopy kAppMenuItems[] = {
    {"menu_item.new_project", "New Project"},
    {"menu_item.open_project", "Open Project"},
    {"menu_item.save_project", "Save Project"},
    {"menu_item.quit", "Quit"},
    {"menu_item.undo", "Undo"},
    {"menu_item.redo", "Redo"},
    {"menu_item.delete_selected", "Delete Selected"},
    {"menu_item.create_object", "Create Object"},
    {"menu_item.history_panel", "History Panel"},
    {"menu_item.aicl_panel", "AICL Panel"},
    {"menu_item.debug_minimap", "Debug Minimap"},
    {"menu_item.physics_observatory",
     "Physics Observatory"},
    {"menu_item.viewport", "Viewport"},
    {"menu_item.panels", "Panels"},
    {"menu_item.gizmo_translate", "Gizmo: Translate"},
    {"menu_item.gizmo_rotate", "Gizmo: Rotate"},
    {"menu_item.gizmo_scale", "Gizmo: Scale"},
    {"menu_item.gizmo_space_world", "Gizmo Space: World"},
    {"menu_item.gizmo_space_local", "Gizmo Space: Local"},
    {"menu_item.frame_all", "Frame All"}};

namespace detail {
inline std::string lower_ascii(std::string text) {
  for (char& c : text)
    if (c >= 'A' && c <= 'Z')
      c = static_cast<char>(c - 'A' + 'a');
  return text;
}
// One expected key must exist exactly once (the
// duplicate check already ran) with matching en.
inline std::string expect_entry(const Table& table,
                                const std::string& key,
                                const std::string& en,
                                const char* source) {
  const Entry* entry = table.find(key);
  if (entry == nullptr)
    return err("MissingTranslationRefused",
               "key=" + key + " source=" + source);
  if (entry->en != en)
    return err("EnglishMismatchRefused",
               "key=" + key + " table_en=" + entry->en +
                   " source_en=" + en +
                   " source=" + source);
  return "";
}
}  // namespace detail

// Full 1:1 check: every source string has exactly
// one table entry with identical English, and
// every table entry is claimed by a source (an
// unknown id is refused by name).
inline std::string validate_against_sources(
    const Table& table,
    const registry73::PanelRegistry& registry) {
  std::string error = validate_table(table);
  if (!error.empty()) return error;
  error = registry73::validate_registry(registry);
  if (!error.empty())
    return detail::err("RegistryInvalid", error);

  std::vector<std::string> claimed;
  const auto claim = [&claimed](const std::string& key) {
    claimed.push_back(key);
  };

  for (const ExpectedCopy& want : kAppMenus) {
    error = detail::expect_entry(table, want.key, want.en,
                                 "editor_app_menu_bar");
    if (!error.empty()) return error;
    claim(want.key);
  }
  for (const ExpectedCopy& want : kAppMenuItems) {
    error = detail::expect_entry(table, want.key, want.en,
                                 "editor_app_menu_bar");
    if (!error.empty()) return error;
    claim(want.key);
  }
  // actions54 builtins: menu path heads are top
  // menus, labels are menu items (undo/redo are
  // shared with the app menu above).
  for (const actions54::ActionDesc& action :
       actions54::builtin_action_descs()) {
    const std::size_t slash = action.menu_path.find('/');
    if (slash == std::string::npos)
      return detail::err("ActionMenuPathInvalid",
                         "id=" + action.id +
                             " path=" + action.menu_path);
    const std::string head =
        action.menu_path.substr(0, slash);
    const std::string menu_key =
        "menu." + detail::lower_ascii(head);
    error = detail::expect_entry(table, menu_key, head,
                                 "actions54_menu_path");
    if (!error.empty()) return error;
    claim(menu_key);
    const std::string item_key = "menu_item." + action.id;
    error = detail::expect_entry(table, item_key,
                                 action.label,
                                 "actions54_builtin_label");
    if (!error.empty()) return error;
    claim(item_key);
  }
  for (registry73::PanelCategory category :
       registry73::kAllCategories) {
    const std::string key =
        std::string("category.") +
        registry73::panel_category_name(category);
    error = detail::expect_entry(
        table, key,
        window75::category_display_name(category),
        "window75_category_display_name");
    if (!error.empty()) return error;
    claim(key);
  }
  for (const registry73::PanelEntry& panel :
       registry.panels) {
    const std::string key = "panel." + panel.panel_id;
    error = detail::expect_entry(table, key, panel.title,
                                 "registry73_panel_title");
    if (!error.empty()) return error;
    claim(key);
  }
  for (const Entry& entry : table.entries) {
    bool known = false;
    for (const std::string& key : claimed)
      if (key == entry.key) known = true;
    if (!known)
      return detail::err("UnknownIdRefused",
                         "key=" + entry.key);
  }
  if (table.count_kind(EntryKind::Menu) != kExpectedMenus ||
      table.count_kind(EntryKind::MenuItem) !=
          kExpectedMenuItems ||
      table.count_kind(EntryKind::Panel) !=
          registry.panels.size() ||
      table.count_kind(EntryKind::Category) !=
          kExpectedCategories)
    return detail::err(
        "EntryCountMismatch",
        "menus=" +
            std::to_string(table.count_kind(EntryKind::Menu)) +
            " menu_items=" +
            std::to_string(
                table.count_kind(EntryKind::MenuItem)) +
            " panels=" +
            std::to_string(
                table.count_kind(EntryKind::Panel)) +
            " categories=" +
            std::to_string(
                table.count_kind(EntryKind::Category)));
  return "";
}

struct TableReport {
  std::string error;
  std::size_t entries = 0;
  std::size_t menus = 0;
  std::size_t menu_items = 0;
  std::size_t panels = 0;
  std::size_t categories = 0;
  bool window_open = false;
  bool ok() const { return error.empty(); }
};

inline TableReport report_table(
    const Table& table,
    const registry73::PanelRegistry& registry) {
  TableReport report;
  report.error = validate_against_sources(table, registry);
  if (!report.error.empty()) return report;
  report.entries = table.entries.size();
  report.menus = table.count_kind(EntryKind::Menu);
  report.menu_items = table.count_kind(EntryKind::MenuItem);
  report.panels = table.count_kind(EntryKind::Panel);
  report.categories = table.count_kind(EntryKind::Category);
  return report;
}

inline std::string describe_table(const TableReport& r) {
  if (!r.ok()) return "I18n106Table error=" + r.error;
  return "I18n106Table entries=" +
         std::to_string(r.entries) +
         " menus=" + std::to_string(r.menus) +
         " menu_items=" + std::to_string(r.menu_items) +
         " panels=" + std::to_string(r.panels) +
         " categories=" + std::to_string(r.categories) +
         " languages=en,zh-CN window_open=false"
         " real_window=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED font_copied=false";
}

// ---- Language switching --------------------------
enum class Language { En, ZhCn };

inline const char* language_tag(Language language) {
  switch (language) {
    case Language::En: return "en";
    case Language::ZhCn: return "zh-CN";
  }
  return "unknown";
}

inline std::string parse_language_tag(
    const std::string& tag, Language* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "parse_language_tag");
  if (tag == "en") {
    *out = Language::En;
    return "";
  }
  if (tag == "zh-CN") {
    *out = Language::ZhCn;
    return "";
  }
  return detail::err("LanguageTagRefused", "tag=" + tag +
                                               " supported=en,zh-CN");
}

struct I18nState {
  Language current = Language::En;
  std::uint64_t switch_count = 0;
  std::uint64_t fallback_count = 0;
  bool window_open = false;  // report only
  bool operator==(const I18nState& other) const {
    return current == other.current &&
           switch_count == other.switch_count &&
           fallback_count == other.fallback_count &&
           window_open == other.window_open;
  }
};

inline Language current_language(const I18nState& state) {
  return state.current;
}

// Switching to the already-current language is a
// no-op and does not inflate the counter; an
// out-of-range enum value is refused by name and
// leaves the state untouched.
inline std::string set_language(I18nState* state,
                                Language language) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_language");
  if (language != Language::En && language != Language::ZhCn)
    return detail::err(
        "LanguageValueRefused",
        "value=" +
            std::to_string(static_cast<int>(language)));
  if (state->window_open)
    return detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
  if (state->current == language) return "";
  state->current = language;
  ++state->switch_count;
  return "";
}

struct ResolveResult {
  std::string error;
  std::string key;
  std::string text;
  Language language = Language::En;  // language of text
  bool fallback = false;  // true: en shown for zh
  bool ok() const { return error.empty(); }
};

// Resolve one title in the current language. An
// unknown key is a named refusal. In zh-CN a
// missing/empty zh string falls back to English
// only with fallback=true and the state counter
// incremented (explicit, counted, never silent);
// validate_table refuses such a table up front,
// so a fallback means the caller bypassed it.
inline ResolveResult resolve(const Table& table,
                             I18nState* state,
                             const std::string& key) {
  ResolveResult result;
  result.key = key;
  if (state == nullptr) {
    result.error = detail::err("NullTarget", "resolve");
    return result;
  }
  const Entry* entry = table.find(key);
  if (entry == nullptr) {
    result.error =
        detail::err("UnknownKeyRefused", "key=" + key);
    return result;
  }
  if (entry->en.empty()) {
    result.error = detail::err("EnglishEmptyRefused",
                               "key=" + key);
    return result;
  }
  result.language = state->current;
  if (state->current == Language::En) {
    result.text = entry->en;
    return result;
  }
  if (!entry->zh.empty()) {
    std::vector<std::uint32_t> cps;
    const std::string error = decode_utf8(entry->zh, &cps);
    if (!error.empty()) {
      result.error = error + ":key=" + key;
      return result;
    }
    result.text = entry->zh;
    return result;
  }
  result.text = entry->en;
  result.language = Language::En;
  result.fallback = true;
  ++state->fallback_count;
  return result;
}

// ---- Serialization -------------------------------
// Deterministic line formats, strict parsers,
// transactional targets (a refused parse leaves
// the target untouched).
namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool kind_from_name(const std::string& name,
                           EntryKind* out) {
  const EntryKind kinds[] = {EntryKind::Menu,
                             EntryKind::MenuItem,
                             EntryKind::Panel,
                             EntryKind::Category};
  for (EntryKind kind : kinds)
    if (name == entry_kind_name(kind)) {
      *out = kind;
      return true;
    }
  return false;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_state(
    const I18nState& state) {
  SerializeResult result;
  if (state.window_open) {
    result.error = detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
    return result;
  }
  if (state.current != Language::En &&
      state.current != Language::ZhCn) {
    result.error = detail::err(
        "LanguageValueRefused",
        "value=" +
            std::to_string(static_cast<int>(state.current)));
    return result;
  }
  result.text = "i18n106-state v1\n";
  result.text +=
      std::string("language=") + language_tag(state.current) +
      "\n";
  result.text +=
      "switches=" + std::to_string(state.switch_count) + "\n";
  result.text += "fallbacks=" +
                 std::to_string(state.fallback_count) + "\n";
  result.text += "window_open=false\n";
  return result;
}

inline std::string deserialize_state(const std::string& text,
                                     I18nState* state) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  const auto fail = [](std::size_t line, const char* reason) {
    return detail::err("StateDeserializeInvalid",
                       "line=" + std::to_string(line + 1) +
                           " reason=" + reason);
  };
  if (state == nullptr) return fail(0, "null_target");
  if (lines.size() != 5) return fail(0, "line_count");
  if (lines[0] != "i18n106-state v1") return fail(0, "header");
  std::string raw;
  if (!detail::field_value(detail::split_fields(lines[1]), 0,
                           "language", &raw))
    return fail(1, "language");
  I18nState candidate;
  const std::string lang_error =
      parse_language_tag(raw, &candidate.current);
  if (!lang_error.empty())
    return fail(1, "language_tag") + ":" + lang_error;
  if (!detail::field_value(detail::split_fields(lines[2]), 0,
                           "switches", &raw) ||
      !detail::parse_u64(raw, &candidate.switch_count))
    return fail(2, "switches");
  if (!detail::field_value(detail::split_fields(lines[3]), 0,
                           "fallbacks", &raw) ||
      !detail::parse_u64(raw, &candidate.fallback_count))
    return fail(3, "fallbacks");
  if (lines[4] != "window_open=false")
    return fail(4, "window_open");
  *state = candidate;
  return "";
}

inline SerializeResult serialize_table(const Table& table) {
  SerializeResult result;
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "i18n106-table v1\n";
  out += "window_open=false\n";
  out += "count=" + std::to_string(table.entries.size()) +
         "\n";
  for (const Entry& entry : table.entries) {
    out += "entry kind=";
    out += entry_kind_name(entry.kind);
    out += " key=" + detail::escape(entry.key);
    out += " en=" + detail::escape(entry.en);
    out += " zh=" + detail::escape(entry.zh);
    out += "\n";
  }
  return result;
}

inline std::string deserialize_table(const std::string& text,
                                     Table* table) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return detail::err("TableDeserializeInvalid",
                       "line=" + std::to_string(cursor + 1) +
                           " reason=" + reason);
  };
  if (table == nullptr) return fail("null_target");
  if (lines.size() < 3 || lines[0] != "i18n106-table v1")
    return fail("header");
  cursor = 1;
  if (lines[1] != "window_open=false")
    return fail("window_open");
  cursor = 2;
  std::string raw;
  std::uint64_t count = 0;
  if (!detail::field_value(detail::split_fields(lines[2]), 0,
                           "count", &raw) ||
      !detail::parse_u64(raw, &count) || count < 1 ||
      count > kMaxEntries)
    return fail("count");
  if (lines.size() != 3 + static_cast<std::size_t>(count))
    return fail(lines.size() > 3 + static_cast<std::size_t>(count)
                    ? "trailing_lines"
                    : "truncated");
  Table candidate;
  for (std::uint64_t i = 0; i < count; ++i) {
    cursor = 3 + static_cast<std::size_t>(i);
    const std::vector<std::string> fields =
        detail::split_fields(lines[cursor]);
    if (fields.size() != 5 || fields[0] != "entry")
      return fail("entry_fields");
    std::string kind_name;
    Entry entry;
    if (!detail::field_value(fields, 1, "kind", &kind_name) ||
        !detail::kind_from_name(kind_name, &entry.kind))
      return fail("kind");
    std::string esc_key, esc_en, esc_zh;
    if (!detail::field_value(fields, 2, "key", &esc_key) ||
        !detail::field_value(fields, 3, "en", &esc_en) ||
        !detail::field_value(fields, 4, "zh", &esc_zh) ||
        !detail::unescape(esc_key, &entry.key) ||
        !detail::unescape(esc_en, &entry.en) ||
        !detail::unescape(esc_zh, &entry.zh))
      return fail("entry_values");
    candidate.entries.push_back(std::move(entry));
  }
  const std::string error = validate_table(candidate);
  if (!error.empty()) return fail("validation") + ":" + error;
  *table = std::move(candidate);
  return "";
}

// ---- CJK coverage --------------------------------
// Every codepoint the zh copy uses, deduplicated
// and sorted. ASCII letters inside zh strings
// (AICL, VRM, ADNL) are included and counted
// separately; they still need cmap coverage.
struct CodepointSet {
  std::string error;
  std::vector<std::uint32_t> codepoints;  // sorted, unique
  std::size_t ascii_count = 0;
  std::size_t cjk_count = 0;
  std::size_t other_count = 0;
  bool ok() const { return error.empty(); }
};

inline CodepointSet collect_zh_codepoints(
    const Table& table) {
  CodepointSet set;
  set.error = validate_table(table);
  if (!set.error.empty()) return set;
  for (const Entry& entry : table.entries) {
    std::vector<std::uint32_t> cps;
    const std::string error = decode_utf8(entry.zh, &cps);
    if (!error.empty()) {
      set.error = error + ":key=" + entry.key;
      set.codepoints.clear();
      return set;
    }
    for (std::uint32_t cp : cps)
      set.codepoints.push_back(cp);
  }
  std::sort(set.codepoints.begin(), set.codepoints.end());
  set.codepoints.erase(
      std::unique(set.codepoints.begin(),
                  set.codepoints.end()),
      set.codepoints.end());
  for (std::uint32_t cp : set.codepoints) {
    if (cp < 0x80)
      ++set.ascii_count;
    else if (is_cjk_codepoint(cp))
      ++set.cjk_count;
    else
      ++set.other_count;
  }
  return set;
}

struct CoverageReport {
  std::string error;
  std::string font_family;
  std::size_t total = 0;
  std::size_t covered = 0;
  std::vector<std::uint32_t> missing;  // named, sorted
  std::size_t ascii_count = 0;
  std::size_t cjk_count = 0;
  std::size_t other_count = 0;
  bool font_copied = false;
  bool ok() const { return error.empty(); }
  bool full() const {
    return ok() && missing.empty() && covered == total;
  }
};

// Real cmap lookup per codepoint (cut 103): a
// codepoint is covered only when the face maps
// it to a nonzero glyph id.
inline CoverageReport coverage_for_codepoints(
    const cjk103::ParsedFont& font,
    const std::vector<std::uint32_t>& codepoints) {
  CoverageReport report;
  if (!font.ok()) {
    report.error =
        detail::err("FontNotUsable", font.error);
    return report;
  }
  if (codepoints.empty()) {
    report.error =
        detail::err("CodepointSetEmptyRefused", "count=0");
    return report;
  }
  report.font_family = font.family;
  std::vector<std::uint32_t> sorted = codepoints;
  std::sort(sorted.begin(), sorted.end());
  sorted.erase(std::unique(sorted.begin(), sorted.end()),
               sorted.end());
  report.total = sorted.size();
  for (std::uint32_t cp : sorted) {
    if (cp < 0x80)
      ++report.ascii_count;
    else if (is_cjk_codepoint(cp))
      ++report.cjk_count;
    else
      ++report.other_count;
    if (font.glyph_id(cp) != 0)
      ++report.covered;
    else
      report.missing.push_back(cp);
  }
  return report;
}

inline CoverageReport coverage_for_table(
    const cjk103::ParsedFont& font, const Table& table) {
  const CodepointSet set = collect_zh_codepoints(table);
  if (!set.ok()) {
    CoverageReport report;
    report.error = set.error;
    return report;
  }
  return coverage_for_codepoints(font, set.codepoints);
}

// "" only on full coverage; otherwise the missing
// glyphs are named, never silently dropped.
inline std::string require_full_coverage(
    const CoverageReport& report) {
  if (!report.ok()) return report.error;
  if (report.missing.empty()) return "";
  std::string list;
  for (std::size_t i = 0; i < report.missing.size(); ++i) {
    if (i != 0) list += ",";
    list += detail::cp_name(report.missing[i]);
  }
  return detail::err(
      "MissingGlyphsRefused",
      "missing=" + std::to_string(report.missing.size()) +
          "/" + std::to_string(report.total) +
          " codepoints=" + list);
}

inline std::string describe_coverage(
    const CoverageReport& report) {
  if (!report.ok())
    return "I18n106Coverage error=" + report.error;
  std::string out =
      "I18n106Coverage font=" + report.font_family +
      " total=" + std::to_string(report.total) +
      " covered=" + std::to_string(report.covered) +
      " missing=" + std::to_string(report.missing.size()) +
      " ascii=" + std::to_string(report.ascii_count) +
      " cjk=" + std::to_string(report.cjk_count) +
      " other=" + std::to_string(report.other_count);
  if (!report.missing.empty()) {
    out += " missing_codepoints=";
    for (std::size_t i = 0; i < report.missing.size(); ++i) {
      if (i != 0) out += ",";
      out += detail::cp_name(report.missing[i]);
    }
  }
  out += " font_copied=false cmap=real_cut103";
  return out;
}

// ---- Headless Chinese menu frame -----------------
// Menu strip (the five top menus) over two rows
// of panel titles: the five implemented-window
// panels, then seven more registry panels. The
// deduplicated glyph set stays inside the
// cut-105 atlas cap; exceeding it is refused by
// name by the merge, not truncated.
inline constexpr const char* kFrameMenuKeys[] = {
    "menu.file", "menu.edit", "menu.view", "menu.play",
    "menu.window"};
inline constexpr const char* kFramePanelRow1Keys[] = {
    "panel.outliner_drag", "panel.details_extract",
    "panel.viewport_panel", "panel.content_thumb",
    "panel.script_vm"};
inline constexpr const char* kFramePanelRow2Keys[] = {
    "panel.material_graph", "panel.particle",
    "panel.terrain_brush", "panel.lighting",
    "panel.prefab", "panel.audio", "panel.input"};

struct ZhFrame {
  std::string error;
  cjk105::AtlasMerge merge;
  int width = 0, height = 0;
  std::vector<std::uint8_t> ink;  // 255 - gray
  std::uint64_t nonzero_pixels = 0;   // whole canvas
  std::uint64_t alpha_sum = 0;        // whole canvas
  std::uint64_t text_nonzero = 0;     // separator excluded
  std::uint64_t text_alpha_sum = 0;   // separator excluded
  std::uint64_t source_nonzero = 0;   // per occurrence
  std::uint64_t source_alpha_sum = 0; // per occurrence
  int separator_y = -1;
  int glyph_quads = 0;
  int draw_cmds = 0;
  int total_vtx = 0;
  int total_idx = 0;
  std::size_t atlas_glyphs = 0;
  std::vector<std::string> menu_titles_zh;
  std::vector<std::string> panel_titles_zh;
  bool ok() const { return error.empty() && width > 0; }
};

namespace detail {
inline std::string frame_titles(
    const Table& table, const char* const* keys,
    std::size_t count, std::vector<std::string>* titles,
    std::vector<std::vector<std::uint32_t>>* decoded) {
  for (std::size_t i = 0; i < count; ++i) {
    const Entry* entry = table.find(keys[i]);
    if (entry == nullptr)
      return err("FrameKeyUnknownRefused",
                 std::string("key=") + keys[i]);
    if (entry->zh.empty())
      return err("FrameChineseEmptyRefused",
                 std::string("key=") + keys[i] +
                     " fallback=refused_in_frame");
    std::vector<std::uint32_t> cps;
    const std::string error = decode_utf8(entry->zh, &cps);
    if (!error.empty())
      return error + ":key=" + keys[i];
    titles->push_back(entry->zh);
    decoded->push_back(std::move(cps));
  }
  return "";
}
}  // namespace detail

// One real ImGui frame on the cut-105 merged
// atlas, CPU-rasterised from its draw data (the
// same vertex/index/UV stream a GPU backend
// would draw). Glyph quads sit at integer origins
// with full-width advances, so frame ink must
// reproduce the source glyph ink occurrence by
// occurrence; the separator row is excluded from
// the text ink sums. Real window / GPU upload
// NOT_VERIFIED: the TexID is a dummy handle.
inline ZhFrame render_zh_menu_frame(
    const Table& table, const cjk104::CffFont& font,
    float px_size) {
  ZhFrame out;
  std::string error = validate_table(table);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  if (!font.ok()) {
    out.error = detail::err("FontNotUsable", font.error);
    return out;
  }
  std::vector<std::vector<std::uint32_t>> menu_cps;
  std::vector<std::vector<std::uint32_t>> row1_cps;
  std::vector<std::vector<std::uint32_t>> row2_cps;
  std::vector<std::string> row1_titles;
  std::vector<std::string> row2_titles;
  error = detail::frame_titles(
      table, kFrameMenuKeys,
      sizeof(kFrameMenuKeys) / sizeof(kFrameMenuKeys[0]),
      &out.menu_titles_zh, &menu_cps);
  if (error.empty())
    error = detail::frame_titles(
        table, kFramePanelRow1Keys,
        sizeof(kFramePanelRow1Keys) /
            sizeof(kFramePanelRow1Keys[0]),
        &row1_titles, &row1_cps);
  if (error.empty())
    error = detail::frame_titles(
        table, kFramePanelRow2Keys,
        sizeof(kFramePanelRow2Keys) /
            sizeof(kFramePanelRow2Keys[0]),
        &row2_titles, &row2_cps);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  for (const std::string& t : row1_titles)
    out.panel_titles_zh.push_back(t);
  for (const std::string& t : row2_titles)
    out.panel_titles_zh.push_back(t);

  std::vector<std::uint32_t> unique_cps;
  const auto collect =
      [&unique_cps](
          const std::vector<std::vector<std::uint32_t>>&
              rows) {
        for (const std::vector<std::uint32_t>& title : rows)
          for (std::uint32_t cp : title)
            unique_cps.push_back(cp);
      };
  collect(menu_cps);
  collect(row1_cps);
  collect(row2_cps);
  std::sort(unique_cps.begin(), unique_cps.end());
  unique_cps.erase(
      std::unique(unique_cps.begin(), unique_cps.end()),
      unique_cps.end());
  if (unique_cps.size() > cjk105::kMaxAtlasGlyphs) {
    out.error = detail::err(
        "FrameGlyphCountExceedsAtlasCap",
        "glyphs=" + std::to_string(unique_cps.size()) +
            " cap=" +
            std::to_string(cjk105::kMaxAtlasGlyphs));
    return out;
  }
  out.merge =
      cjk105::merge_cjk_into_atlas(font, unique_cps, px_size);
  if (!out.merge.ok()) {
    out.error = out.merge.error;
    return out;
  }
  out.atlas_glyphs = out.merge.entries.size();

  const int margin = 24;
  const int title_gap = 28;
  const auto row_width =
      [px_size, title_gap](
          const std::vector<std::vector<std::uint32_t>>&
              rows) {
        float width = 0;
        for (std::size_t i = 0; i < rows.size(); ++i) {
          if (i != 0) width += title_gap;
          width += px_size *
                   static_cast<float>(rows[i].size());
        }
        return width;
      };
  const float widest =
      std::max({row_width(menu_cps), row_width(row1_cps),
                row_width(row2_cps)});
  out.width = margin * 2 + static_cast<int>(std::ceil(widest));
  out.height = 192;
  const float menu_baseline = 40.0f;
  out.separator_y = 54;
  const float row1_baseline = 108.0f;
  const float row2_baseline = 164.0f;

  if (ImGui::GetCurrentContext() != nullptr) {
    out.error = detail::err(
        "ImGuiContextAlreadyActive",
        "refusing to clobber caller context");
    return out;
  }
  out.merge.atlas->SetTexID(
      static_cast<ImTextureID>(0xC106));
  ImGuiContext* ctx =
      ImGui::CreateContext(out.merge.atlas.get());
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(static_cast<float>(out.width),
                          static_cast<float>(out.height));
  io.DeltaTime = 1.0f / 60.0f;
  io.IniFilename = nullptr;
  ImGui::NewFrame();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  dl->AddRectFilled(
      ImVec2(0, 0),
      ImVec2(static_cast<float>(out.width),
             static_cast<float>(out.height)),
      IM_COL32(255, 255, 255, 255));
  dl->AddRectFilled(
      ImVec2(static_cast<float>(margin),
             static_cast<float>(out.separator_y)),
      ImVec2(static_cast<float>(out.width - margin),
             static_cast<float>(out.separator_y + 2)),
      IM_COL32(64, 64, 64, 255));
  const auto draw_row =
      [this_dl = dl, &out, margin, title_gap](
          const std::vector<std::vector<std::uint32_t>>& rows,
          float baseline) {
        float x = static_cast<float>(margin);
        for (std::size_t i = 0; i < rows.size(); ++i) {
          if (i != 0) x += title_gap;
          for (std::uint32_t cp : rows[i]) {
            const cjk105::AtlasEntry* e = out.merge.find(cp);
            if (e == nullptr) continue;
            const ImVec2 p_min(x + e->bearing_x,
                               baseline - e->bearing_y);
            const ImVec2 p_max(p_min.x + e->width,
                               p_min.y + e->height);
            this_dl->AddImage(
                out.merge.atlas->TexID, p_min, p_max,
                ImVec2(e->uv_min_x, e->uv_min_y),
                ImVec2(e->uv_max_x, e->uv_max_y),
                IM_COL32(0, 0, 0, 255));
            x += e->advance_px;
            ++out.glyph_quads;
            out.source_nonzero += e->source_nonzero;
            out.source_alpha_sum += e->source_alpha_sum;
          }
        }
      };
  draw_row(menu_cps, menu_baseline);
  draw_row(row1_cps, row1_baseline);
  draw_row(row2_cps, row2_baseline);
  ImGui::Render();
  ImDrawData* dd = ImGui::GetDrawData();

  struct Tri {
    ImDrawVert v[3];
    ImVec4 clip;
  };
  std::vector<Tri> tris;
  if (dd != nullptr) {
    out.total_vtx = dd->TotalVtxCount;
    out.total_idx = dd->TotalIdxCount;
    for (int li = 0; li < dd->CmdListsCount; ++li) {
      const ImDrawList* list = dd->CmdLists[li];
      for (const ImDrawCmd& cmd : list->CmdBuffer) {
        ++out.draw_cmds;
        if (cmd.UserCallback != nullptr) continue;
        for (unsigned int i = 0; i + 2 < cmd.ElemCount;
             i += 3) {
          Tri t;
          t.clip = cmd.ClipRect;
          for (int k = 0; k < 3; ++k) {
            const unsigned int idx =
                list->IdxBuffer[static_cast<int>(cmd.IdxOffset) +
                                static_cast<int>(i) + k];
            t.v[k] = list->VtxBuffer[static_cast<int>(
                cmd.VtxOffset + idx)];
          }
          tris.push_back(t);
        }
      }
    }
  }
  ImGui::DestroyContext(ctx);
  if (tris.empty()) {
    out.error = detail::err("DrawDataEmpty",
                            "no triangles from Render");
    return out;
  }

  const std::vector<std::uint8_t> tex =
      cjk105::atlas_alpha_copy(out.merge);
  if (tex.size() != static_cast<std::size_t>(
                        out.merge.tex_width) *
                        out.merge.tex_height) {
    out.error = detail::err("AtlasPixelsUnavailable",
                            "after frame");
    return out;
  }
  std::vector<float> gray(
      static_cast<std::size_t>(out.width) * out.height,
      255.0f);
  for (const Tri& t : tris) {
    const float min_x =
        std::min({t.v[0].pos.x, t.v[1].pos.x, t.v[2].pos.x});
    const float max_x =
        std::max({t.v[0].pos.x, t.v[1].pos.x, t.v[2].pos.x});
    const float min_y =
        std::min({t.v[0].pos.y, t.v[1].pos.y, t.v[2].pos.y});
    const float max_y =
        std::max({t.v[0].pos.y, t.v[1].pos.y, t.v[2].pos.y});
    const int x0 = std::max(
        0, static_cast<int>(std::floor(std::max(min_x, t.clip.x))));
    const int x1 = std::min(
        out.width - 1,
        static_cast<int>(std::ceil(std::min(max_x, t.clip.z))));
    const int y0 = std::max(
        0, static_cast<int>(std::floor(std::max(min_y, t.clip.y))));
    const int y1 = std::min(
        out.height - 1,
        static_cast<int>(std::ceil(std::min(max_y, t.clip.w))));
    const float denom =
        (t.v[1].pos.y - t.v[2].pos.y) *
            (t.v[0].pos.x - t.v[2].pos.x) +
        (t.v[2].pos.x - t.v[1].pos.x) *
            (t.v[0].pos.y - t.v[2].pos.y);
    if (std::fabs(denom) < 1e-9f) continue;
    for (int py = y0; py <= y1; ++py)
      for (int px = x0; px <= x1; ++px) {
        const float cx = px + 0.5f, cy = py + 0.5f;
        const float w0 =
            ((t.v[1].pos.y - t.v[2].pos.y) * (cx - t.v[2].pos.x) +
             (t.v[2].pos.x - t.v[1].pos.x) *
                 (cy - t.v[2].pos.y)) /
            denom;
        const float w1 =
            ((t.v[2].pos.y - t.v[0].pos.y) * (cx - t.v[2].pos.x) +
             (t.v[0].pos.x - t.v[2].pos.x) *
                 (cy - t.v[2].pos.y)) /
            denom;
        const float w2 = 1.0f - w0 - w1;
        if (w0 < 0 || w1 < 0 || w2 < 0) continue;
        const float u = w0 * t.v[0].uv.x + w1 * t.v[1].uv.x +
                        w2 * t.v[2].uv.x;
        const float v = w0 * t.v[0].uv.y + w1 * t.v[1].uv.y +
                        w2 * t.v[2].uv.y;
        const int tx = std::clamp(
            static_cast<int>(u * out.merge.tex_width), 0,
            out.merge.tex_width - 1);
        const int ty = std::clamp(
            static_cast<int>(v * out.merge.tex_height), 0,
            out.merge.tex_height - 1);
        const float tex_a =
            tex[static_cast<std::size_t>(ty) *
                    out.merge.tex_width +
                tx] /
            255.0f;
        float col_r = 0, col_a = 0;
        const float ws[3] = {w0, w1, w2};
        for (int k = 0; k < 3; ++k) {
          col_r += ws[k] * ((t.v[k].col >> IM_COL32_R_SHIFT) &
                            0xFF);
          col_a += ws[k] * ((t.v[k].col >> IM_COL32_A_SHIFT) &
                            0xFF);
        }
        const float sa = (col_a / 255.0f) * tex_a;
        float& dst = gray[static_cast<std::size_t>(py) *
                              out.width +
                          px];
        dst = col_r * sa + dst * (1.0f - sa);
      }
  }
  out.ink.assign(gray.size(), 0);
  for (int py = 0; py < out.height; ++py)
    for (int px = 0; px < out.width; ++px) {
      const std::size_t at =
          static_cast<std::size_t>(py) * out.width + px;
      const float ink =
          std::clamp(255.0f - gray[at], 0.0f, 255.0f);
      out.ink[at] =
          static_cast<std::uint8_t>(std::lround(ink));
      if (out.ink[at] != 0) ++out.nonzero_pixels;
      out.alpha_sum += out.ink[at];
      const bool separator_row =
          py >= out.separator_y && py < out.separator_y + 2;
      if (!separator_row) {
        if (out.ink[at] != 0) ++out.text_nonzero;
        out.text_alpha_sum += out.ink[at];
      }
    }
  return out;
}

inline std::string describe_frame(const ZhFrame& frame) {
  if (!frame.ok())
    return "I18n106ZhFrame error=" + frame.error;
  std::string menus;
  for (std::size_t i = 0; i < frame.menu_titles_zh.size();
       ++i) {
    if (i != 0) menus += " ";
    menus += frame.menu_titles_zh[i];
  }
  return "I18n106ZhFrame canvas=" +
         std::to_string(frame.width) + "x" +
         std::to_string(frame.height) +
         " menus_zh=" + menus +
         " panel_titles=" +
         std::to_string(frame.panel_titles_zh.size()) +
         " atlas_glyphs=" +
         std::to_string(frame.atlas_glyphs) +
         " glyph_quads=" + std::to_string(frame.glyph_quads) +
         " draw_cmds=" + std::to_string(frame.draw_cmds) +
         " vtx=" + std::to_string(frame.total_vtx) +
         " idx=" + std::to_string(frame.total_idx) +
         " nonzero=" + std::to_string(frame.nonzero_pixels) +
         " text_nonzero=" +
         std::to_string(frame.text_nonzero) +
         " source_nonzero=" +
         std::to_string(frame.source_nonzero) +
         " text_alpha_sum=" +
         std::to_string(frame.text_alpha_sum) +
         " source_alpha_sum=" +
         std::to_string(frame.source_alpha_sum) +
         " raster=cpu_draw_data"
         " real_window=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED font_copied=false";
}

// ---- Command palette authored zh copy -------------
// One-hundred-fifteenth cut B group: the command
// palette (cuts 114/115) carries zh copy authored
// outside the validated table above (setting
// switch titles, overlay chrome). The table stays
// the 111-entry validated set; this list is the
// single source the CJK atlas merge
// (editor_cjk112.h app_codepoints112) adds on top
// of the table codepoints, so every authored
// palette glyph is in the UiContext atlas instead
// of rendering as a missing glyph. Keep this list
// in lockstep with the strings
// editor_cmdpalette114.h / editor_cmdpalette115.h
// actually draw; test_editor115 asserts coverage.
inline const std::vector<std::string>&
authored_palette_zh_copy106() {
  static const std::vector<std::string> copy = {
      "主题：深色",   "主题：浅色",   "主题：高对比度",
      "语言：英文",   "语言：中文",   "缩放：",
      "重置快捷键",   "打开面板：",   "命令面板",
      "输入命令搜索", "上下移动（循环）", "回车运行",
      "关闭",         "无匹配命令",   "已拒绝：",
      "动作",         "面板",         "设置",
      "当前",         "可见",         "隐藏",
      "结果",
  };
  return copy;
}

// ---- Undo history authored zh copy ----------------
// One-hundred-seventeenth cut B group: the undo
// history panel (data layer cut 116, registered
// and mounted cut 117) carries zh body copy
// authored outside the validated table above
// (its panel title 撤销历史 is a table entry in
// the 117 app table; these are the body labels).
// Same contract as the palette list: the CJK
// atlas merge (editor_cjk112.h
// app_codepoints112) adds these codepoints on
// top of the table set, so every authored glyph
// is in the UiContext atlas instead of rendering
// as a missing glyph. Keep this list in lockstep
// with the strings editor_undohistory117.h
// actually draws; test_editor117 asserts
// coverage of every drawn zh string.
inline const std::vector<std::string>&
authored_undohistory_zh_copy106() {
  static const std::vector<std::string> copy = {
      "未保存的修改", "初始状态", "保存点已被分支取代",
      "保留的分支",   "个",       "条",
      "不可跳转",     "分支",     "保留",
      "状态",         "暂无编辑", "已保存",
  };
  return copy;
}

// ---- Recent files authored zh copy ----------------
// One-hundred-eighteenth cut B group: the recent
// files / project browser panel
// (editor_recent118.h) carries zh body copy
// authored outside the validated table above (its
// panel title is a table entry in the 118 app
// table; these are the body labels, title chars
// included so the merge set is table-size
// independent). Same contract as the palette and
// undo-history lists: the CJK atlas merge
// (editor_cjk112.h app_codepoints112) adds these
// codepoints on top of the table set. Keep this
// list in lockstep with the strings
// editor_recent118.h actually draws;
// test_editor118 asserts coverage of every drawn
// zh string.
inline const std::vector<std::string>&
authored_recent_zh_copy106() {
  static const std::vector<std::string> copy = {
      "最近文件与项目", "项目浏览器", "置顶",
      "已失效",         "取消置顶",   "暂无最近文件",
      "未打开项目",     "项目标记",   "已找到",
      "未找到",         "场景",       "脚本",
      "资产",           "其他",
  };
  return copy;
}

// ---- Toast overlay authored zh copy ---------------
// One-hundred-twentieth cut B group: the toast /
// notification overlay (editor_toast120.h) is an
// overlay, not a registered panel, so it adds no
// table entry; its zh level labels, close /
// retry / open-recent action labels and the
// EditorApp event titles/details are authored
// outside the validated table above. Same
// contract as the palette / undo-history /
// recent lists: the CJK atlas merge
// (editor_cjk112.h app_codepoints112) adds these
// codepoints on top of the table set. Keep this
// list in lockstep with toast120::copy120 /
// drawn_zh_copy120; test_editor120 asserts
// coverage of every drawn zh string.
inline const std::vector<std::string>&
authored_toast_zh_copy106() {
  static const std::vector<std::string> copy = {
      "信息",           "成功",   "警告",
      "错误",           "关闭",   "重试",
      "打开最近项目",   "项目已保存",
      "场景与清单已写入磁盘。", "保存失败",
      "项目已打开",     "打开失败",
      "已忽略中断的保存文件",   "主题已切换",
      "语言已切换",     "通知",
  };
  return copy;
}

// ---- Drag-drop import authored zh copy ------------
// One-hundred-twenty-first cut B group: the
// drag-and-drop file import layer
// (editor_dragdrop121.h) is a behaviour plus a
// transient hover overlay, not a registered
// panel, so it adds no table entry; its zh hover
// labels, import-result toast titles and kind
// labels are authored outside the validated
// table above. Same contract as the palette /
// undo-history / recent / toast lists: the CJK
// atlas merge (editor_cjk112.h
// app_codepoints112) adds these codepoints on
// top of the table set. Keep this list in
// lockstep with dragdrop121::copy121 /
// drawn_zh_copy121; test_editor121 asserts
// coverage of every drawn zh string.
inline const std::vector<std::string>&
authored_dragdrop_zh_copy106() {
  static const std::vector<std::string> copy = {
      "松开以导入",   "此处不能放置", "个文件",
      "导入已就绪",   "导入部分被拒绝",
      "导入失败",     "已排队",       "已就绪",
      "已失败",       "已拒绝",       "模型",
      "纹理",         "音频",         "场景",
      "脚本",         "材质",         "资源包",
      "未知",
  };
  return copy;
}

// ---- Autosave / recovery authored zh copy ---------
// One-hundred-twenty-third cut B group: the
// autosave / crash-recovery layer
// (editor_autosave123.h) is a behaviour plus a
// transient prompt overlay, not a registered
// panel, so it adds no table entry; its zh
// prompt / toast titles and labels are authored
// outside the validated table above. Same
// contract as the palette / undo-history /
// recent / toast / drag-drop lists: the CJK
// atlas merge (editor_cjk112.h
// app_codepoints112) adds these codepoints on
// top of the table set. Keep this list in
// lockstep with autosave123::copy123 /
// drawn_zh_copy123; test_editor123 asserts
// coverage of every drawn zh string.
inline const std::vector<std::string>&
authored_autosave_zh_copy106() {
  static const std::vector<std::string> copy = {
      "恢复未保存的修改",
      "自动保存比已保存的场景更新。",
      "存在自动保存，但已保存的场景更新。",
      "自动保存与已保存场景内容相同。",
      "发现上次会话的自动保存。",
      "项目",
      "自动保存时间",
      "保存时间",
      "未知",
      "恢复",
      "丢弃",
      "稍后",
      "已自动保存",
      "自动保存失败",
      "已应用恢复",
      "已丢弃恢复",
      "已推迟恢复",
      "未保存的修改",
      "已保存",
      "自动保存间隔（秒）",
      "启用自动保存",
  };
  return copy;
}

// ---- Autosave settings authored zh copy ----------
// One-hundred-twenty-fourth cut B group: the
// settings panel's Autosave section rows
// (settings110::autosave_copy110) are bilingual
// inside the otherwise-English panel body; their
// zh strings merge into the CJK atlas the same
// way. Keep in lockstep with
// settings110::drawn_zh_autosave_copy110;
// test_editor124 asserts coverage. Enabled /
// interval duplicate the 123rd cut list above
// (same wording); the merge deduplicates.
inline const std::vector<std::string>&
authored_autosave_settings_zh_copy106() {
  static const std::vector<std::string> copy = {
      "自动保存",
      "启用自动保存",
      "自动保存间隔（秒）",
      "自动保存上限（KiB）",
  };
  return copy;
}

// ---- Multidoc tabs authored zh copy --------------
// One-hundred-twenty-fifth cut B group: the
// multi-document tab bar + close-confirmation
// card copy (multidoc125::copy125) is bilingual
// chrome outside the validated table; its zh
// strings merge into the CJK atlas the same way.
// Keep in lockstep with
// multidoc125::drawn_zh_copy125; test_editor125
// asserts coverage.
inline const std::vector<std::string>&
authored_multidoc_zh_copy106() {
  static const std::vector<std::string> copy = {
      "文档",
      "未命名",
      "关闭文档？",
      "有未保存的修改。",
      "未保存",
      "保存并关闭",
      "放弃修改",
      "取消",
  };
  return copy;
}

// ---- Session / multi-slot authored zh copy ------
// One-hundred-twenty-sixth cut B group: the
// multi-slot recovery prompt-queue card and
// session-restore copy (session126::copy126) is
// bilingual chrome outside the validated table;
// its zh strings merge into the CJK atlas the
// same way. Keep in lockstep with
// session126::drawn_zh_copy126; test_editor126
// asserts coverage.
inline const std::vector<std::string>&
authored_session_zh_copy106() {
  static const std::vector<std::string> copy = {
      "恢复队列",
      "文档",
      "未命名文档",
      "会话已恢复",
      "待决定恢复",
  };
  return copy;
}

}  // namespace wf::editor::i18n106
