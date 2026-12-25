// Script bytecode VM + mod sandbox tests (2026-12-25).
// Software layer only: in-memory chunks from the text assembler,
// no external code files loaded, no security audit claimed,
// engine/editor wiring NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "weftforge/framework/script_vm.h"

using namespace wf::script;

namespace {

Chunk must_assemble(const std::string& src) {
  auto r = assemble(src);
  if (!r.ok())
    FAIL("assemble failed line " << r.error.line << " "
                                 << to_string(r.error.kind) << ": "
                                 << r.error.message);
  return *r.chunk;
}

Value must_run(Vm& vm, const Chunk& c, const std::string& entry = "main",
               const std::vector<Value>& args = {}) {
  auto r = vm.run(c, entry, args);
  if (!r.ok())
    FAIL("run trapped " << to_string(r.trap.kind) << ": " << r.trap.message);
  return *r.value;
}

}  // namespace

TEST_CASE("script vm arithmetic, control flow, recursion, globals",
          "[script][vm]") {
  Chunk c = must_assemble(R"(
.global counter
.fn fib 1 1
  load_local 0
  const 2
  lt
  jump_if_false rec
  load_local 0
  ret
rec:
  load_local 0
  const 1
  sub
  call fib 1
  load_local 0
  const 2
  sub
  call fib 1
  add
  ret
.end
.fn main 0 3
  const 0
  store_local 0
  const 1
  store_local 1
loop:
  load_local 1
  const 100
  le
  jump_if_false done
  load_local 0
  load_local 1
  add
  store_local 0
  load_local 1
  const 1
  add
  store_local 1
  jump loop
done:
  load_global counter
  const 1
  add
  dup
  store_global counter
  const 10000
  mul
  load_local 0
  add
  const 15
  call fib 1
  add
  ret
.end
)");
  Vm vm;
  vm.set_global("counter", Value(std::int64_t{0}));
  // counter=1 -> 10000 + 5050 + fib(15)=610
  REQUIRE(must_run(vm, c).as_int() == 15660);
  // globals persist across runs in the same VM instance
  REQUIRE(must_run(vm, c).as_int() == 25660);
  REQUIRE(vm.get_global("counter")->as_int() == 2);

  Chunk s = must_assemble(R"(
.fn main 0 0
  const "rain"
  const "fall"
  add
  const "rainfall"
  eq
  const 7
  const 2
  div
  const 3
  eq
  and
  const 7.0
  const 2
  div
  const 3.5
  eq
  and
  const nil
  not
  and
  ret
.end
)");
  REQUIRE(must_run(vm, s).as_bool() == true);
}

TEST_CASE("script vm arrays and tables", "[script][vm]") {
  Chunk c = must_assemble(R"(
.fn main 0 2
  const 10
  const 20
  const 30
  array_new 3
  store_local 0
  load_local 0
  const 3
  const 40
  array_set
  store_local 0
  load_local 0
  array_len
  const 4
  eq
  jump_if_false bad
  load_local 0
  const 2
  array_get
  const 30
  eq
  jump_if_false bad
  table_new
  const "hp"
  const 100
  table_set
  store_local 1
  load_local 1
  const "mp"
  table_get
  const nil
  eq
  jump_if_false bad
  load_local 1
  const "hp"
  table_get
  ret
bad:
  const -1
  ret
.end
)");
  Vm vm;
  REQUIRE(must_run(vm, c).as_int() == 100);

  // aliasing: arrays/tables are references, equality is structural
  Value a = Value::array({Value(std::int64_t{1}), Value(std::int64_t{2})});
  Value b = a;
  b.as_array()->push_back(Value(std::int64_t{3}));
  REQUIRE(a.as_array()->size() == 3);
  REQUIRE(values_equal(a, Value::array({Value(std::int64_t{1}),
                                        Value(std::int64_t{2}),
                                        Value(std::int64_t{3})})));
  // self-referential table: equality/stringify terminate
  Value t = Value::table();
  (*t.as_table())["self"] = t;
  REQUIRE(!values_equal(t, Value::table()));
  REQUIRE(value_to_string(t).find("...") != std::string::npos);
  t.as_table()->erase("self");  // no cycle collector: break it ourselves
}

TEST_CASE("script vm traps are named and host survives", "[script][vm]") {
  Vm vm;
  auto trap_of = [&](const std::string& src, VmLimits limits = {}) {
    Chunk c = must_assemble(src);
    Vm v(limits);
    auto r = v.run(c);
    REQUIRE(!r.ok());
    return r.trap.kind;
  };
  REQUIRE(trap_of(".fn main 0 0\n const 1\n const 0\n div\n ret\n.end\n") ==
          TrapKind::DivisionByZero);
  REQUIRE(trap_of(".fn main 0 0\n const 1.0\n const 0.0\n div\n ret\n.end\n") ==
          TrapKind::DivisionByZero);
  REQUIRE(trap_of(".fn main 0 0\n const 9223372036854775807\n const 1\n add\n"
                  " ret\n.end\n") == TrapKind::IntegerOverflow);
  REQUIRE(trap_of(".fn main 0 0\n const 1\n array_new 1\n const 5\n"
                  " array_get\n ret\n.end\n") == TrapKind::IndexOutOfRange);
  REQUIRE(trap_of(".fn main 0 0\n const true\n const 1\n add\n ret\n.end\n") ==
          TrapKind::TypeError);
  REQUIRE(trap_of(".fn main 0 0\nloop:\n jump loop\n.end\n",
                  VmLimits{1000, 64, 4096}) == TrapKind::BudgetExceeded);
  REQUIRE(trap_of(".fn main 0 0\n call main 0\n ret\n.end\n",
                  VmLimits{1000000, 16, 4096}) ==
          TrapKind::CallDepthExceeded);
  REQUIRE(trap_of(".fn main 0 0\n const 1\nloop:\n dup\n jump loop\n.end\n",
                  VmLimits{1000000, 64, 32}) == TrapKind::StackOverflow);
  REQUIRE(trap_of(".fn main 0 0\n const 1\n.end\n") ==
          TrapKind::FellOffFunction);
  REQUIRE(trap_of(".fn main 0 0\n pop\n ret\n.end\n") ==
          TrapKind::StackUnderflow);

  Chunk c = must_assemble(".fn main 0 0\n const 42\n ret\n.end\n");
  auto r = vm.run(c, "nope");
  REQUIRE(!r.ok());
  REQUIRE(r.trap.kind == TrapKind::UnknownFunction);
  // host still fine after traps
  REQUIRE(must_run(vm, c).as_int() == 42);
}

TEST_CASE("script assembler errors are named with line numbers",
          "[script][asm]") {
  auto err_of = [](const std::string& src) {
    auto r = assemble(src);
    REQUIRE(!r.ok());
    return r.error;
  };
  auto e1 = err_of(".fn main 0 0\n frobnicate\n.end\n");
  REQUIRE(e1.kind == AsmErrorKind::UnknownInstruction);
  REQUIRE(e1.line == 2);
  REQUIRE(err_of(".fn main 0 0\n jump nowhere\n ret\n.end\n").kind ==
          AsmErrorKind::UnknownLabel);
  REQUIRE(err_of(".fn main 0 0\n load_global x\n ret\n.end\n").kind ==
          AsmErrorKind::UndeclaredGlobal);
  REQUIRE(err_of(".fn main 0 0\n ret\n.end\n.fn main 0 0\n ret\n.end\n")
              .kind == AsmErrorKind::DuplicateFunction);
  REQUIRE(err_of(".fn main 0 0\na:\na:\n ret\n.end\n").kind ==
          AsmErrorKind::DuplicateLabel);
  REQUIRE(err_of(".fn main 0 0\n const 1.2.3\n ret\n.end\n").kind ==
          AsmErrorKind::BadLiteral);
  REQUIRE(err_of(".fn main 0 1\n load_local 5\n ret\n.end\n").kind ==
          AsmErrorKind::LocalOutOfRange);
  REQUIRE(err_of(".fn f 2 2\n ret\n.end\n.fn main 0 0\n const 1\n call f 1\n"
                 " ret\n.end\n")
              .kind == AsmErrorKind::ArityMismatch);
  REQUIRE(err_of(".fn main 0 0\n call ghost 0\n ret\n.end\n").kind ==
          AsmErrorKind::UnknownFunction);
  REQUIRE(err_of(".fn main 0 0\n ret\n").kind ==
          AsmErrorKind::UnterminatedFunction);
  REQUIRE(err_of("const 1\n").kind == AsmErrorKind::OutsideFunction);
  REQUIRE(err_of(".global x\n.global x\n").kind ==
          AsmErrorKind::DuplicateGlobal);
}

TEST_CASE("script host api registration and signature checks",
          "[script][host]") {
  Vm vm;
  HostFunction clamp;
  clamp.name = "clamp01";
  clamp.params = {ValueType::Number};
  clamp.fn = [](const std::vector<Value>& a) {
    double x = a[0].as_double();
    return Value(x < 0 ? 0.0 : x > 1 ? 1.0 : x);
  };
  REQUIRE(vm.register_host(clamp) == RegisterError::None);
  REQUIRE(vm.register_host(clamp) == RegisterError::DuplicateHostFunction);
  HostFunction bad;
  bad.name = "not a name";
  bad.fn = clamp.fn;
  REQUIRE(vm.register_host(bad) == RegisterError::BadName);
  HostFunction empty;
  empty.name = "empty";
  REQUIRE(vm.register_host(empty) == RegisterError::NoCallable);
  HostFunction boom;
  boom.name = "boom";
  boom.fn = [](const std::vector<Value>&) -> Value {
    throw std::runtime_error("kaboom");
  };
  REQUIRE(vm.register_host(boom) == RegisterError::None);

  Chunk ok = must_assemble(
      ".fn main 0 0\n const 1.7\n host clamp01 1\n ret\n.end\n");
  REQUIRE(must_run(vm, ok).as_double() == 1.0);

  auto trap_of = [&](const std::string& src) {
    Chunk c = must_assemble(src);
    auto r = vm.run(c);
    REQUIRE(!r.ok());
    return r.trap;
  };
  REQUIRE(trap_of(".fn main 0 0\n const \"x\"\n host clamp01 1\n ret\n.end\n")
              .kind == TrapKind::HostTypeMismatch);
  REQUIRE(trap_of(".fn main 0 0\n host clamp01 0\n ret\n.end\n").kind ==
          TrapKind::HostArityMismatch);
  REQUIRE(trap_of(".fn main 0 0\n host ghost 0\n ret\n.end\n").kind ==
          TrapKind::UnknownHostFunction);
  Trap t = trap_of(".fn main 0 0\n host boom 0\n ret\n.end\n");
  REQUIRE(t.kind == TrapKind::HostError);
  REQUIRE(t.message.find("kaboom") != std::string::npos);
}

TEST_CASE("script permission and host-group gate", "[script][sandbox]") {
  auto make_vm = [] {
    Vm vm;
    HostFunction read;
    read.name = "fs_read";
    read.group = "fs";
    read.permission = Permission::FileRead;
    read.params = {ValueType::String};
    read.fn = [](const std::vector<Value>&) { return Value("data"); };
    REQUIRE(vm.register_host(read) == RegisterError::None);
    HostFunction rain;
    rain.name = "weather_rain";
    rain.group = "weather";
    rain.fn = [](const std::vector<Value>&) { return Value(0.5); };
    REQUIRE(vm.register_host(rain) == RegisterError::None);
    return vm;
  };
  Chunk fs = must_assemble(
      ".fn main 0 0\n const \"save.dat\"\n host fs_read 1\n ret\n.end\n");
  Chunk wx = must_assemble(
      ".fn main 0 0\n host weather_rain 0\n ret\n.end\n");

  Vm denied = make_vm();
  REQUIRE(denied.run(fs).trap.kind == TrapKind::PermissionDenied);
  REQUIRE(denied.run(wx).trap.kind == TrapKind::PermissionDenied);

  Vm group_only = make_vm();
  group_only.allow_group("fs");  // group without permission still denied
  REQUIRE(group_only.run(fs).trap.kind == TrapKind::PermissionDenied);

  Vm granted = make_vm();
  granted.allow_group("fs");
  granted.grant(Permission::FileRead);
  granted.allow_group("weather");
  REQUIRE(must_run(granted, fs).as_string() == "data");
  REQUIRE(must_run(granted, wx).as_double() == 0.5);
  // file_write was not granted: a write host stays denied
  HostFunction write;
  write.name = "fs_write";
  write.group = "fs";
  write.permission = Permission::FileWrite;
  write.params = {ValueType::String, ValueType::String};
  write.fn = [](const std::vector<Value>&) { return Value(true); };
  REQUIRE(granted.register_host(write) == RegisterError::None);
  Chunk wr = must_assemble(
      ".fn main 0 0\n const \"a\"\n const \"b\"\n host fs_write 2\n ret\n"
      ".end\n");
  REQUIRE(granted.run(wr).trap.kind == TrapKind::PermissionDenied);
}

TEST_CASE("mod manifest parsing", "[script][mod]") {
  auto r = parse_manifest(R"(
# a comment
id = cozy_weather
version = 1.2.0
engine_min = 0.6.0
engine_max = 1.0.0
depends = core_lib >=2.0.0 <3.0.0
depends = audio_pack
permissions = file_read, network
host_groups = weather, audio
)");
  REQUIRE(r.ok());
  REQUIRE(r.manifest->id == "cozy_weather");
  REQUIRE(r.manifest->version == SemVer{1, 2, 0});
  REQUIRE(r.manifest->dependencies.size() == 2);
  REQUIRE(r.manifest->dependencies[0].min_version == SemVer{2, 0, 0});
  REQUIRE(r.manifest->permissions.count(Permission::FileRead) == 1);
  REQUIRE(r.manifest->permissions.count(Permission::FileWrite) == 0);
  REQUIRE(r.manifest->host_groups.count("weather") == 1);

  REQUIRE(parse_manifest("version = 1.0.0\n").error ==
          ManifestErrorKind::MissingId);
  REQUIRE(parse_manifest("id = x\n").error ==
          ManifestErrorKind::MissingVersion);
  REQUIRE(parse_manifest("id = x\nversion = 1.0.0\nbogus = 1\n").error ==
          ManifestErrorKind::UnknownKey);
  REQUIRE(parse_manifest("id = x\nversion = one.two\n").error ==
          ManifestErrorKind::BadVersion);
  REQUIRE(parse_manifest("id = x\nversion = 1.0.0\npermissions = root\n")
              .error == ManifestErrorKind::BadPermission);
  REQUIRE(parse_manifest("id = x\nid = y\nversion = 1.0.0\n").error ==
          ManifestErrorKind::DuplicateKey);
  REQUIRE(parse_manifest("id = bad id!\nversion = 1.0.0\n").error ==
          ManifestErrorKind::BadId);
}

TEST_CASE("mod dependency resolution", "[script][mod]") {
  auto manifest = [](const std::string& text) {
    auto r = parse_manifest(text);
    REQUIRE(r.ok());
    return *r.manifest;
  };
  std::vector<ModManifest> mods = {
      manifest("id = top\nversion = 1.0.0\ndepends = mid >=1.0.0\n"),
      manifest("id = base\nversion = 1.0.0\n"),
      manifest("id = mid\nversion = 1.1.0\ndepends = base\n"),
  };
  auto ok = resolve_mods(mods, SemVer{0, 6, 0});
  REQUIRE(ok.ok());
  REQUIRE(ok.load_order ==
          std::vector<std::string>({"base", "mid", "top"}));

  auto missing = resolve_mods(
      {manifest("id = a\nversion = 1.0.0\ndepends = ghost\n")},
      SemVer{0, 6, 0});
  REQUIRE(missing.error == ResolveErrorKind::MissingDependency);

  auto mismatch = resolve_mods(
      {manifest("id = a\nversion = 1.0.0\ndepends = b >=2.0.0\n"),
       manifest("id = b\nversion = 1.5.0\n")},
      SemVer{0, 6, 0});
  REQUIRE(mismatch.error == ResolveErrorKind::DependencyVersionMismatch);

  auto engine = resolve_mods(
      {manifest("id = a\nversion = 1.0.0\nengine_min = 0.7.0\n")},
      SemVer{0, 6, 0});
  REQUIRE(engine.error == ResolveErrorKind::EngineVersionMismatch);
  auto engine_max = resolve_mods(
      {manifest("id = a\nversion = 1.0.0\nengine_max = 0.6.0\n")},
      SemVer{0, 6, 0});
  REQUIRE(engine_max.error == ResolveErrorKind::EngineVersionMismatch);

  auto cycle = resolve_mods(
      {manifest("id = a\nversion = 1.0.0\ndepends = b\n"),
       manifest("id = b\nversion = 1.0.0\ndepends = a\n")},
      SemVer{0, 6, 0});
  REQUIRE(cycle.error == ResolveErrorKind::DependencyCycle);
  REQUIRE(cycle.message.find("a -> b -> a") != std::string::npos);

  auto dup = resolve_mods(
      {manifest("id = a\nversion = 1.0.0\n"),
       manifest("id = a\nversion = 2.0.0\n")},
      SemVer{0, 6, 0});
  REQUIRE(dup.error == ResolveErrorKind::DuplicateMod);
}

TEST_CASE("mod sandbox end-to-end: day/night + weather -> volume",
          "[script][mod][e2e]") {
  // Host stub: weather system reports rain intensity 0..1.
  double rain = 0.8;
  auto register_api = [&](Vm& vm) {
    HostFunction wx;
    wx.name = "weather_rain";
    wx.group = "weather";
    wx.fn = [&](const std::vector<Value>&) { return Value(rain); };
    REQUIRE(vm.register_host(wx) == RegisterError::None);
  };
  // Game logic script: quieter at night, rain adds masking volume.
  // main(hour) -> volume 0..1 (clamped in script).
  const char* src = R"(
.global calls
.fn main 1 2
  load_global calls
  const 1
  add
  store_global calls
  host weather_rain 0
  const 0.3
  mul
  store_local 1
  load_local 0
  const 6
  lt
  load_local 0
  const 22
  ge
  or
  jump_if_false day
  const 0.25
  jump have_base
day:
  const 0.6
have_base:
  load_local 1
  add
  dup
  const 1.0
  gt
  jump_if_false done
  pop
  const 1.0
done:
  ret
.end
)";
  auto manifest = parse_manifest(
      "id = cozy_weather\nversion = 1.0.0\nhost_groups = weather\n");
  REQUIRE(manifest.ok());
  ModInstance mod(*manifest.manifest, must_assemble(src));
  register_api(mod.vm);
  mod.vm.set_global("calls", Value(std::int64_t{0}));

  // 23:00 night, rain 0.8 -> 0.25 + 0.24 = 0.49
  Value night = must_run(mod.vm, mod.chunk, "main",
                         {Value(std::int64_t{23})});
  REQUIRE(night.as_double() > 0.489);
  REQUIRE(night.as_double() < 0.491);
  // 12:00 day -> 0.6 + 0.24 = 0.84
  Value day = must_run(mod.vm, mod.chunk, "main",
                       {Value(std::int64_t{12})});
  REQUIRE(day.as_double() > 0.839);
  REQUIRE(day.as_double() < 0.841);
  REQUIRE(mod.vm.get_global("calls")->as_int() == 2);

  // Same script as a mod WITHOUT the weather group: denied, named.
  auto bare = parse_manifest("id = bare\nversion = 1.0.0\n");
  REQUIRE(bare.ok());
  ModInstance bare_mod(*bare.manifest, must_assemble(src));
  register_api(bare_mod.vm);
  bare_mod.vm.set_global("calls", Value(std::int64_t{0}));
  auto denied = bare_mod.vm.run(bare_mod.chunk, "main",
                                {Value(std::int64_t{12})});
  REQUIRE(!denied.ok());
  REQUIRE(denied.trap.kind == TrapKind::PermissionDenied);

  // Global isolation: bare_mod's counter is its own (it incremented
  // before the denied host call; cozy's is untouched by that).
  REQUIRE(bare_mod.vm.get_global("calls")->as_int() == 1);
  REQUIRE(mod.vm.get_global("calls")->as_int() == 2);

  // Determinism: same chunk + same host state -> same result,
  // instruction count included.
  auto r1 = mod.vm.run(mod.chunk, "main", {Value(std::int64_t{12})});
  auto r2 = mod.vm.run(mod.chunk, "main", {Value(std::int64_t{12})});
  REQUIRE(r1.ok());
  REQUIRE(r2.ok());
  REQUIRE(r1.value->as_double() == r2.value->as_double());
  REQUIRE(r1.instructions_executed == r2.instructions_executed);
}
