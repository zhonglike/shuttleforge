"""Shuttleforge LLDB formatters and breakpoint presets (X2).

Plan: docs/design/MAC_XCODE_METAL_PLAN.md (X2 debug linkage).
Load from LLDB / the Xcode console with:

    command script import <repo>/tools/mac-xcode/lldb/weftforge_lldb.py

Importing registers `type summary` formatters (category
`weftforge`) and the `wf-breakpoints` / `wf-formatters`
commands. See README.md in this directory for the Xcode scheme
setup, the load-cwd-lldbinit safety note and the crash-log
symbolication flow.

Every type name and field name below was checked against the
repository headers cited in FORMATTERS / BREAKPOINTS; the
static verifier (verify_lldb_x2.py, runs on any OS) re-greps
those headers so a rename breaks the check instead of silently
rotting the formatters. There is no repository string-view
type: the tree uses std::string_view directly (core/config.h,
render/debug_draw.h), so no custom printer is registered for
it -- libc++'s built-in LLDB formatter owns that type, and
inventing a layout-dependent printer here would be a fake.

Mac truth stays NOT_VERIFIED until this is loaded in LLDB /
Xcode on a real Mac and a breakpoint hits the editor main
loop there. This module importing cleanly under a plain
python3 (no lldb module) proves nothing about Mac; it only
lets the static verifier exercise the summary functions.
"""

try:
    import lldb  # noqa: F401  (provided by LLDB's embedded Python)
except ImportError:  # plain python3: static checks only
    lldb = None

CATEGORY = "weftforge"

# uint32_t max is the invalid index for every generational
# handle in the tree (valid() == index != numeric_limits max).
_INVALID_INDEX = 0xFFFFFFFF


# ---------------------------------------------------------------------------
# SBValue helpers (only the documented LLDB Python API surface)
# ---------------------------------------------------------------------------

def _child(valobj, name):
    """Named child SBValue, or None when absent/invalid."""
    if valobj is None:
        return None
    child = valobj.GetChildMemberWithName(name)
    if child is None or not child.IsValid():
        return None
    return child


def _float_field(valobj, name):
    child = _child(valobj, name)
    if child is None:
        return None
    raw = child.GetValue()
    if raw is None:
        return None
    try:
        return float(raw)
    except ValueError:
        return None


def _unsigned_field(valobj, name):
    child = _child(valobj, name)
    if child is None:
        return None
    return child.GetValueAsUnsigned()


def _fmt_float(value):
    if value is None:
        return "?"
    return "%g" % value


def _vec_summary(valobj, fields, label):
    parts = [_fmt_float(_float_field(valobj, f)) for f in fields]
    return "%s(%s)" % (label, ", ".join(parts))


def _generational_summary(valobj, label):
    index = _unsigned_field(valobj, "index")
    generation = _unsigned_field(valobj, "generation")
    if index is None or generation is None:
        return "%s(<unreadable>)" % label
    if index == _INVALID_INDEX:
        return "%s(invalid, generation=%d)" % (label, generation)
    return "%s(index=%d, generation=%d)" % (label, index, generation)


# ---------------------------------------------------------------------------
# Summary functions: func(SBValue, internal_dict) -> str
# (LLDB "type summary add -F" Python function form.)
# ---------------------------------------------------------------------------

def vec2_summary(valobj, internal_dict):
    """wf::Vec2 {float x, y} -- core/math.h."""
    return _vec_summary(valobj, ("x", "y"), "Vec2")


def vec3_summary(valobj, internal_dict):
    """wf::Vec3 / wf::adnl::Vec3 {float x, y, z} and
    wf::editor_ext::Vec3 {double x, y, z} -- same field names,
    GetValue() renders either width."""
    return _vec_summary(valobj, ("x", "y", "z"), "Vec3")


def vec3f_summary(valobj, internal_dict):
    """wf::net::Vec3f {float x, y, z} -- net/replication.h."""
    return _vec_summary(valobj, ("x", "y", "z"), "Vec3f")


def vec4_summary(valobj, internal_dict):
    """wf::Vec4 {float x, y, z, w} -- core/math.h."""
    return _vec_summary(valobj, ("x", "y", "z", "w"), "Vec4")


def quat_summary(valobj, internal_dict):
    """wf::Quat {float x, y, z, w=1} -- core/math.h;
    wf::net::Quatf has the same fields (net/replication.h)."""
    return _vec_summary(valobj, ("x", "y", "z", "w"), "Quat")


def transform_summary(valobj, internal_dict):
    """wf::Transform {Vec3 position, Quat rotation, Vec3 scale}
    -- core/math.h. Nested children are read directly so the
    summary does not depend on formatter recursion order."""
    position = _child(valobj, "position")
    rotation = _child(valobj, "rotation")
    scale = _child(valobj, "scale")
    pos = _vec_summary(position, ("x", "y", "z"), "Vec3") \
        if position is not None else "Vec3(?)"
    rot = _vec_summary(rotation, ("x", "y", "z", "w"), "Quat") \
        if rotation is not None else "Quat(?)"
    scl = _vec_summary(scale, ("x", "y", "z"), "Vec3") \
        if scale is not None else "Vec3(?)"
    return "Transform(position=%s, rotation=%s, scale=%s)" % (pos, rot, scl)


def entity_summary(valobj, internal_dict):
    """wf::ecs::Entity {uint32_t index, generation}
    -- framework/ecs.h. index == UINT32_MAX is kNullEntity."""
    return _generational_summary(valobj, "Entity")


def entity_id_summary(valobj, internal_dict):
    """wf::framework::EntityId {uint32_t index, generation}
    -- framework/logic.h."""
    return _generational_summary(valobj, "EntityId")


def handle_summary(valobj, internal_dict):
    """wf::Handle<T> {uint32_t index, generation}
    -- core/resource_handle.h (registered by regex, any T)."""
    return _generational_summary(valobj, "Handle")


def resource_handle_summary(valobj, internal_dict):
    """wf::assets::ResourceHandle {uint32_t index, generation}
    -- assets/resource_manager.h."""
    return _generational_summary(valobj, "ResourceHandle")


def weak_resource_handle_summary(valobj, internal_dict):
    """wf::assets::WeakResourceHandle {uint32_t index,
    generation, std::string id} -- assets/resource_manager.h.
    The id string uses the std::string child's own summary
    (libc++ formatter) when available."""
    base = _generational_summary(valobj, "WeakResourceHandle")
    id_child = _child(valobj, "id")
    if id_child is not None:
        text = id_child.GetSummary() or id_child.GetValue()
        if text:
            return "%s id=%s" % (base, text)
    return base


def job_handle_summary(valobj, internal_dict):
    """wf::JobHandle {uint64_t id}, valid() == id != 0
    -- core/job_system.h."""
    job_id = _unsigned_field(valobj, "id")
    if job_id is None:
        return "JobHandle(<unreadable>)"
    if job_id == 0:
        return "JobHandle(invalid)"
    return "JobHandle(id=%d)" % job_id


def shape_handle_summary(valobj, internal_dict):
    """wf::physics::ShapeHandle {array<uint8_t,32> content_hash,
    uint32_t version}, valid() == version != 0 and hash nonzero
    -- physics/physics_types.h. Shows version plus the first
    four hash bytes when the array children are readable;
    degrades to version-only instead of guessing a layout."""
    version = _unsigned_field(valobj, "version")
    if version is None:
        return "ShapeHandle(<unreadable>)"
    if version == 0:
        return "ShapeHandle(invalid, version=0)"
    hash_child = _child(valobj, "content_hash")
    prefix = ""
    if hash_child is not None and hash_child.GetNumChildren() >= 4:
        try:
            first = [hash_child.GetChildAtIndex(i).GetValueAsUnsigned()
                     for i in range(4)]
            prefix = " hash=%02x%02x%02x%02x..." % tuple(first)
        except Exception:
            prefix = ""
    return "ShapeHandle(version=%d%s)" % (version, prefix)


def removed_record_summary(valobj, internal_dict):
    """wf::ecs::RemovedRecord {Entity entity,
    ComponentId component, uint64_t tick} -- framework/ecs.h."""
    entity = _child(valobj, "entity")
    ent = _generational_summary(entity, "Entity") \
        if entity is not None else "Entity(?)"
    component = _unsigned_field(valobj, "component")
    tick = _unsigned_field(valobj, "tick")
    comp = "?" if component is None else (
        "invalid" if component == _INVALID_INDEX else str(component))
    tick_text = "?" if tick is None else str(tick)
    return "RemovedRecord(entity=%s, component=%s, tick=%s)" % (
        ent, comp, tick_text)


# ---------------------------------------------------------------------------
# Formatter registry. `header`/`needle`/`fields` exist so the
# static verifier can re-check every entry against the source
# tree; keep them accurate when adding a formatter.
# ---------------------------------------------------------------------------

FORMATTERS = [
    # type name (or regex when regex=True), function, header,
    # declaration needle in that header, field names read.
    ("wf::Vec2", vec2_summary, False,
     "include/weftforge/core/math.h", "struct Vec2", ("x", "y")),
    ("wf::Vec3", vec3_summary, False,
     "include/weftforge/core/math.h", "struct Vec3", ("x", "y", "z")),
    ("wf::Vec4", vec4_summary, False,
     "include/weftforge/core/math.h", "struct Vec4",
     ("x", "y", "z", "w")),
    ("wf::Quat", quat_summary, False,
     "include/weftforge/core/math.h", "struct Quat",
     ("x", "y", "z", "w")),
    ("wf::Transform", transform_summary, False,
     "include/weftforge/core/math.h", "struct Transform",
     ("position", "rotation", "scale")),
    ("wf::editor_ext::Vec3", vec3_summary, False,
     "include/weftforge/editor/editor_core_ext.h", "struct Vec3",
     ("x", "y", "z")),
    ("wf::adnl::Vec3", vec3_summary, False,
     "include/weftforge/runtime/adnl_bridge.h", "struct Vec3",
     ("x", "y", "z")),
    ("wf::net::Vec3f", vec3f_summary, False,
     "include/weftforge/net/replication.h", "struct Vec3f",
     ("x", "y", "z")),
    ("wf::net::Quatf", quat_summary, False,
     "include/weftforge/net/replication.h", "struct Quatf",
     ("x", "y", "z", "w")),
    ("wf::ecs::Entity", entity_summary, False,
     "include/weftforge/framework/ecs.h", "struct Entity",
     ("index", "generation")),
    ("wf::ecs::RemovedRecord", removed_record_summary, False,
     "include/weftforge/framework/ecs.h", "struct RemovedRecord",
     ("entity", "component", "tick")),
    ("wf::framework::EntityId", entity_id_summary, False,
     "include/weftforge/framework/logic.h", "struct EntityId",
     ("index", "generation")),
    (r"^wf::Handle<.+>$", handle_summary, True,
     "include/weftforge/core/resource_handle.h", "struct Handle",
     ("index", "generation")),
    ("wf::assets::ResourceHandle", resource_handle_summary, False,
     "include/weftforge/assets/resource_manager.h",
     "struct ResourceHandle", ("index", "generation")),
    ("wf::assets::WeakResourceHandle", weak_resource_handle_summary,
     False, "include/weftforge/assets/resource_manager.h",
     "struct WeakResourceHandle", ("index", "generation", "id")),
    ("wf::JobHandle", job_handle_summary, False,
     "include/weftforge/core/job_system.h", "struct JobHandle",
     ("id",)),
    ("wf::physics::ShapeHandle", shape_handle_summary, False,
     "include/weftforge/physics/physics_types.h",
     "struct ShapeHandle", ("content_hash", "version")),
]

# Deliberately NOT registered (documented gap, not an oversight):
# - std::string_view: no repository string-view type exists;
#   libc++'s built-in LLDB formatter covers it.
# - wf::rhi::*Handle (BufferHandle/ImageHandle/SwapchainHandle/
#   PipelineHandle/DescriptorSetHandle): plain uint64_t aliases
#   (rhi/rhi.h), kInvalidHandle == 0; LLDB already prints the
#   integer, a summary on an alias would fight every uint64_t.


# ---------------------------------------------------------------------------
# Breakpoint presets. Every symbol was grep-checked against the
# cited source; `needle` is the exact text the verifier looks
# for. Inline/header-only functions are marked inline=True:
# LLDB may resolve them only where the compiler emitted an
# out-of-line copy or inlined-frame debug info, so a preset
# that resolves to 0 locations there is reported, not hidden.
# ---------------------------------------------------------------------------

BREAKPOINTS = [
    # group, symbol, source, needle, inline, enabled_by_default, why
    ("core", "main", "apps/editor/main.cpp", "int main(", False, True,
     "editor entry; backend-flag parsing and the named "
     "--cocoa refusals happen right after this"),
    ("core", "wf::editor::EditorApp::init",
     "src/editor/editor_app.cpp", "Status EditorApp::init",
     False, True, "editor bring-up (device + format)"),
    ("core", "wf::editor::EditorApp::frame",
     "src/editor/editor_app.cpp", "Status EditorApp::frame",
     False, False,
     "editor main loop, one hit per frame: created disabled, "
     "enable when you want the per-frame stop (X2 acceptance "
     "screenshot is this breakpoint hit on a Mac)"),
    ("core", "wf::editor::EditorApp::render_ui",
     "src/editor/editor_app.cpp", "Status EditorApp::render_ui",
     False, True, "UI render pass entry"),
    ("core", "wf::create_window",
     "src/platform/window_headless.cpp",
     "Result<std::unique_ptr<Window>> create_window",
     False, True,
     "window factory; Cocoa refusals "
     "(CocoaBackendRequiresApple / CocoaBackendNotRegistered) "
     "are decided on this path"),
    ("refusals", "wf::decide_window_factory",
     "include/weftforge/platform/window.h",
     "WindowFactoryDecision decide_window_factory",
     True, True,
     "pure factory decision incl. every named Cocoa refusal; "
     "header-inline, may resolve to 0 locations"),
    ("refusals", "wf::select_window_backend",
     "include/weftforge/platform/window.h",
     "WindowBackendSelection select_window_backend",
     True, True,
     "--win32/--x11/--cocoa selection; CocoaBackendConflict / "
     "CocoaBackendRequiresApple; header-inline"),
    ("refusals", "wf::editor::cocoa90::select_editor_backend",
     "include/weftforge/editor/editor_cocoa_wiring90.h",
     "WindowBackendSelection select_editor_backend",
     True, True, "editor backend selection wrapper; header-inline"),
    ("refusals", "wf::editor::cocoa90::register_cocoa_window_bridge",
     "src/editor/cocoa_window.mm",
     "std::string register_cocoa_window_bridge",
     False, True,
     "APPLE-only bridge registration; symbol exists only in a "
     "Mac build (cocoa_window.mm), 0 locations elsewhere is "
     "expected, not a failure"),
    ("refusals", "wf::rhi::Device::create",
     "src/rhi/vulkan_backend.cpp",
     "Result<std::unique_ptr<Device>> Device::create",
     False, True, "RHI device creation entry"),
    ("refusals", "wf::rhi::VulkanDevice::create_swapchain",
     "src/rhi/vulkan_backend.cpp",
     "Result<SwapchainHandle> VulkanDevice::create_swapchain",
     False, True,
     "swapchain creation; the Cocoa surface path refuses by "
     "name (CocoaMetalSurfaceNotWired) inside here until X3"),
]


def _register_formatters(debugger):
    for type_name, func, is_regex, _header, _needle, _fields in FORMATTERS:
        command = "type summary add -w %s -F %s.%s %s%s" % (
            CATEGORY, __name__, func.__name__,
            "-x " if is_regex else "", type_name)
        debugger.HandleCommand(command)
    debugger.HandleCommand("type category enable %s" % CATEGORY)


def wf_formatters(debugger, command, result, internal_dict):
    """`wf-formatters`: list the registered Shuttleforge types."""
    lines = ["Shuttleforge LLDB formatters (category %s):" % CATEGORY]
    for type_name, func, is_regex, header, _n, fields in FORMATTERS:
        lines.append("  %-38s %s  fields=%s  (%s)%s" % (
            type_name, func.__name__, ",".join(fields), header,
            "  [regex]" if is_regex else ""))
    lines.append(
        "  std::string_view: no repository type; libc++ built-in "
        "formatter, intentionally not overridden.")
    result.PutCString("\n".join(lines) + "\n")


def wf_breakpoints(debugger, command, result, internal_dict):
    """`wf-breakpoints [core|refusals|all]` (default: core).

    Creates the preset breakpoints by symbol name on the
    selected target and reports locations resolved per symbol.
    0 locations is printed plainly (inline-only or APPLE-only
    symbols), never silently dropped. EditorApp::frame is
    created disabled because it hits every frame; enable it
    with `breakpoint enable <id>` for the main-loop stop.
    """
    group = command.strip() or "core"
    if group not in ("core", "refusals", "all"):
        result.SetError(
            "usage: wf-breakpoints [core|refusals|all]")
        return
    target = debugger.GetSelectedTarget()
    if target is None or not target.IsValid():
        result.SetError(
            "wf-breakpoints: no target selected; run under Xcode "
            "or `target create <binary>` first")
        return
    for (bp_group, symbol, _src, _needle, is_inline,
         enabled, why) in BREAKPOINTS:
        if group != "all" and bp_group != group:
            continue
        bp = target.BreakpointCreateByName(symbol)
        if bp is None or not bp.IsValid():
            result.PutCString(
                "  [unresolved] %s -- breakpoint object invalid\n"
                % symbol)
            continue
        bp.SetEnabled(enabled)
        locations = bp.GetNumLocations()
        note = "" if enabled else " (disabled: per-frame hit)"
        if locations == 0:
            note += " (0 locations%s)" % (
                ": header-inline" if is_inline else
                ": symbol absent in this build")
        result.PutCString("  [bp %d] %s -- %d location(s)%s\n"
                          "         %s\n" % (
                              bp.GetID(), symbol, locations,
                              note, why))


def __lldb_init_module(debugger, internal_dict):
    """Called by `command script import weftforge_lldb.py`."""
    if lldb is None:
        raise RuntimeError(
            "weftforge_lldb: lldb module unavailable; this file "
            "must be imported inside LLDB/Xcode, not plain python")
    _register_formatters(debugger)
    debugger.HandleCommand(
        "command script add -f %s.wf_breakpoints wf-breakpoints"
        % __name__)
    debugger.HandleCommand(
        "command script add -f %s.wf_formatters wf-formatters"
        % __name__)
    print("weftforge_lldb: %d formatters (category %s), "
          "commands wf-breakpoints / wf-formatters. "
          "Mac breakpoint hit NOT_VERIFIED until run on a Mac."
          % (len(FORMATTERS), CATEGORY))
