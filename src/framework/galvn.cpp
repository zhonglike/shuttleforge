// gal_vn runtime carrier (B13-01). See header.
#include "weftforge/framework/galvn.h"

#include <set>
#include <sstream>

#include "weftforge/core/filesystem.h"
#include "weftforge/core/serialization.h"

namespace wf::framework {
namespace {
Status bad(const char* m) {
  return make_error(ErrorCode::InvalidArgument, m);
}
std::uint64_t fnv1a(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}
bool valid_id(const std::string& s) {
  if (s.empty()) return false;
  for (char c : s)
    if (!(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9') &&
        c != '_')
      return false;
  return true;
}
}  // namespace

Status GalVnConfig::validate() const {
  if (good_end_affinity < 0 || true_end_affinity <= 0 ||
      true_end_affinity < good_end_affinity)
    return bad("galvn ending thresholds invalid");
  return ok_status();
}

const GalVnNode* GalVnStoryDesc::find(const std::string& id) const {
  for (const auto& n : nodes)
    if (n.id == id) return &n;
  return nullptr;
}

Status GalVnStoryDesc::validate() const {
  if (auto s = config.validate(); !s) return s;
  if (nodes.empty()) return bad("galvn story has no nodes");
  if (initial_vars.empty()) return bad("galvn story declares no vars");
  for (const auto& [name, v] : initial_vars) {
    (void)v;
    if (!valid_id(name)) return bad("galvn var name invalid");
  }
  std::set<std::string> ids;
  int endings = 0;
  for (const auto& n : nodes) {
    if (!valid_id(n.id) || !ids.insert(n.id).second)
      return bad("galvn node id invalid or duplicate");
    for (const auto& e : n.on_enter)
      if (!initial_vars.count(e.var))
        return bad("galvn effect var undeclared");
    switch (n.kind) {
      case GalVnNodeKind::Line:
        if (n.next.empty()) return bad("galvn line has no next");
        break;
      case GalVnNodeKind::Choice:
        if (n.choices.size() < 2)
          return bad("galvn choice needs >= 2 options");
        for (const auto& c : n.choices) {
          if (c.label.empty() || c.target.empty())
            return bad("galvn choice label/target empty");
          if (!c.condition_var.empty() &&
              !initial_vars.count(c.condition_var))
            return bad("galvn condition var undeclared");
          for (const auto& e : c.effects)
            if (!initial_vars.count(e.var))
              return bad("galvn effect var undeclared");
        }
        break;
      case GalVnNodeKind::EndingGate:
        if (!initial_vars.count(n.gate_var) || n.gate_true.empty() ||
            n.gate_good.empty() || n.gate_normal.empty())
          return bad("galvn ending gate incomplete");
        break;
      case GalVnNodeKind::Ending:
        if (!valid_id(n.ending_id))
          return bad("galvn ending id invalid");
        ++endings;
        break;
    }
  }
  if (endings == 0) return bad("galvn story has no ending");
  if (!find(start_node)) return bad("galvn start node missing");
  for (const auto& n : nodes) {
    auto need = [&](const std::string& t) {
      return t.empty() || find(t) != nullptr;
    };
    if (!need(n.next) || !need(n.gate_true) || !need(n.gate_good) ||
        !need(n.gate_normal))
      return bad("galvn node target missing");
    for (const auto& c : n.choices)
      if (!find(c.target)) return bad("galvn choice target missing");
  }
  return ok_status();
}

GalVnStoryDesc galvn_default_story() {
  GalVnStoryDesc d;
  d.initial_vars = {{"affinity", 0}, {"clues", 0}};
  auto line = [](const char* id, const char* sp, const char* tx,
                 const char* next) {
    GalVnNode n;
    n.id = id;
    n.kind = GalVnNodeKind::Line;
    n.speaker = sp;
    n.text = tx;
    n.next = next;
    return n;
  };
  d.nodes.push_back(line("intro", "narrator",
                         "Rain over the harbor station.", "meet"));
  d.nodes.push_back(
      line("meet", "rin", "You came back after all.", "choice_help"));
  GalVnNode help;
  help.id = "choice_help";
  help.kind = GalVnNodeKind::Choice;
  help.choices = {
      {"Carry her bag", "helped", "", 0, {{"affinity", 10}}},
      {"Walk past", "ignored", "", 0, {{"affinity", -5}}},
  };
  d.nodes.push_back(help);
  d.nodes.push_back(line("helped", "rin", "Still the same, huh.",
                         "archive"));
  d.nodes.push_back(line("ignored", "narrator",
                         "The platform empties.", "archive"));
  GalVnNode archive = line("archive", "narrator",
                           "A locked archive room.", "choice_archive");
  archive.on_enter = {{"clues", 1}};
  d.nodes.push_back(archive);
  GalVnNode arch;
  arch.id = "choice_archive";
  arch.kind = GalVnNodeKind::Choice;
  arch.choices = {
      {"Search together", "searched", "", 0,
       {{"affinity", 10}, {"clues", 1}}},
      {"Leave it", "left", "", 0, {}},
      {"Use the clue to open the drawer", "drawer", "clues", 2,
       {{"affinity", 10}}},
  };
  d.nodes.push_back(arch);
  d.nodes.push_back(line("searched", "rin", "Found the old photo.",
                         "choice_farewell"));
  d.nodes.push_back(
      line("left", "narrator", "Dust settles.", "choice_farewell"));
  d.nodes.push_back(line("drawer", "rin", "You remembered the key.",
                         "choice_farewell"));
  GalVnNode fare;
  fare.id = "choice_farewell";
  fare.kind = GalVnNodeKind::Choice;
  fare.choices = {
      {"Promise to stay", "promise", "", 0, {{"affinity", 10}}},
      {"Say nothing", "silent", "", 0, {}},
  };
  d.nodes.push_back(fare);
  d.nodes.push_back(
      line("promise", "rin", "Then stay.", "finale_gate"));
  d.nodes.push_back(
      line("silent", "narrator", "The train arrives.", "finale_gate"));
  GalVnNode gate;
  gate.id = "finale_gate";
  gate.kind = GalVnNodeKind::EndingGate;
  gate.gate_true = "end_true";
  gate.gate_good = "end_good";
  gate.gate_normal = "end_normal";
  d.nodes.push_back(gate);
  for (const char* e : {"end_true", "end_good", "end_normal"}) {
    GalVnNode n;
    n.id = e;
    n.kind = GalVnNodeKind::Ending;
    n.ending_id = e;
    d.nodes.push_back(n);
  }
  d.start_node = "intro";
  return d;
}

const char* to_string(GalVnPhase phase) {
  return phase == GalVnPhase::Ended ? "ended" : "playing";
}

void GalVnSession::reset_state() {
  vars_ = desc_.initial_vars;
  backlog_.clear();
  history_.clear();
  phase_ = GalVnPhase::Playing;
  ending_id_.clear();
  steps_ = 0;
  enter(desc_.start_node);
}

Result<GalVnSession> GalVnSession::create(const GalVnStoryDesc& desc) {
  if (auto s = desc.validate(); !s) return s.error();
  GalVnSession session;
  session.desc_ = desc;
  session.reset_state();
  return session;
}

Status GalVnSession::restart() {
  reset_state();
  return ok_status();
}

const GalVnNode& GalVnSession::node() const {
  return *desc_.find(current_);
}

std::int64_t GalVnSession::var(const std::string& name) const {
  auto it = vars_.find(name);
  return it == vars_.end() ? 0 : it->second;
}

void GalVnSession::push_history() {
  history_.push_back(
      {current_, vars_, steps_, backlog_.size(), phase_, ending_id_});
}

Status GalVnSession::enter(const std::string& id) {
  const GalVnNode* n = desc_.find(id);
  if (!n) return bad("galvn enter missing node");
  current_ = id;
  backlog_.push_back(id);
  for (const auto& e : n->on_enter) vars_[e.var] += e.delta;
  if (n->kind == GalVnNodeKind::EndingGate) {
    const std::int64_t v = var(n->gate_var);
    const std::string& target =
        v >= desc_.config.true_end_affinity ? n->gate_true
        : v >= desc_.config.good_end_affinity ? n->gate_good
                                               : n->gate_normal;
    return enter(target);
  }
  if (n->kind == GalVnNodeKind::Ending) {
    phase_ = GalVnPhase::Ended;
    ending_id_ = n->ending_id;
  }
  return ok_status();
}

Status GalVnSession::advance() {
  if (phase_ == GalVnPhase::Ended) return ok_status();
  const GalVnNode& n = node();
  if (n.kind == GalVnNodeKind::Choice)
    return bad("galvn advance at choice node: must choose");
  if (n.kind != GalVnNodeKind::Line)
    return bad("galvn advance at non-line node");
  push_history();
  ++steps_;
  return enter(n.next);
}

bool GalVnSession::choice_available(std::size_t index) const {
  const GalVnNode& n = node();
  if (n.kind != GalVnNodeKind::Choice || index >= n.choices.size())
    return false;
  const auto& c = n.choices[index];
  return c.condition_var.empty() ||
         var(c.condition_var) >= c.condition_min;
}

Status GalVnSession::choose(std::size_t index) {
  if (phase_ == GalVnPhase::Ended)
    return bad("galvn choose after ending");
  const GalVnNode& n = node();
  if (n.kind != GalVnNodeKind::Choice)
    return bad("galvn choose at non-choice node");
  if (index >= n.choices.size())
    return bad("galvn choice index out of range");
  const GalVnChoice& c = n.choices[index];
  if (!c.condition_var.empty() &&
      var(c.condition_var) < c.condition_min)
    return bad("galvn choice condition unmet");
  push_history();
  for (const auto& e : c.effects) vars_[e.var] += e.delta;
  ++steps_;
  return enter(c.target);
}

Status GalVnSession::rollback(std::size_t count) {
  if (count == 0 || count > history_.size())
    return bad("galvn rollback depth invalid");
  Snapshot snap = history_[history_.size() - count];
  history_.resize(history_.size() - count);
  current_ = snap.current;
  vars_ = snap.vars;
  steps_ = snap.steps;
  backlog_.resize(snap.backlog_size);
  phase_ = snap.phase;
  ending_id_ = snap.ending_id;
  return ok_status();
}

Status GalVnSession::apply_config_edit(const GalVnConfig& config) {
  if (auto s = config.validate(); !s) return s;
  desc_.config = config;
  return ok_status();
}

std::uint64_t GalVnSession::state_hash() const {
  std::ostringstream body;
  body << current_ << ' ' << steps_ << ' '
       << static_cast<std::uint32_t>(phase_) << ' ' << ending_id_
       << '\n';
  for (const auto& [k, v] : vars_) body << k << '=' << v << '\n';
  for (const auto& b : backlog_) body << b << ',';
  body << '\n';
  return fnv1a(body.str());
}

std::string GalVnSession::serialize_save() const {
  std::ostringstream body;
  body << "wf-galvn-save v1\n";
  body << "config " << desc_.config.true_end_affinity << ' '
       << desc_.config.good_end_affinity << "\n";
  auto write_state = [&](const char* tag, const std::string& cur,
                         const std::map<std::string, std::int64_t>& vs,
                         std::uint64_t steps, std::size_t backlog_size,
                         GalVnPhase phase, const std::string& ending) {
    body << tag << ' ' << cur << ' ' << steps << ' ' << backlog_size
         << ' ' << static_cast<std::uint32_t>(phase) << ' '
         << (ending.empty() ? "-" : ending);
    for (const auto& [k, v] : vs) body << ' ' << k << '=' << v;
    body << "\n";
  };
  write_state("session", current_, vars_, steps_, backlog_.size(),
              phase_, ending_id_);
  body << "backlog";
  for (const auto& b : backlog_) body << ' ' << b;
  body << "\n";
  for (const auto& h : history_)
    write_state("history", h.current, h.vars, h.steps,
                h.backlog_size, h.phase, h.ending_id);
  const std::string text = body.str();
  std::ostringstream out;
  out << text << "checksum " << fnv1a(text) << "\n";
  return out.str();
}

Status GalVnSession::load_save(const std::string& text) {
  const std::string marker = "\nchecksum ";
  const std::size_t pos = text.rfind(marker);
  if (pos == std::string::npos)
    return make_error(ErrorCode::ParseError,
                      "galvn save checksum missing");
  const std::string body = text.substr(0, pos + 1);
  std::uint64_t stored = 0;
  {
    std::istringstream tail(text.substr(pos + marker.size()));
    std::string extra;
    if (!(tail >> stored) || (tail >> extra))
      return make_error(ErrorCode::ParseError,
                        "galvn save checksum malformed");
  }
  if (stored != fnv1a(body))
    return make_error(ErrorCode::ChecksumMismatch,
                      "galvn save checksum mismatch");
  auto created = GalVnSession::create(desc_);
  if (!created.ok()) return created.error();
  GalVnSession candidate = created.value();
  candidate.history_.clear();
  std::istringstream in(body);
  std::string line;
  if (!std::getline(in, line) || line != "wf-galvn-save v1")
    return make_error(ErrorCode::ParseError,
                      "galvn save header/version mismatch");
  bool saw_session = false, saw_backlog = false;
  auto parse_state = [&](std::istringstream& ls, Snapshot& snap) {
    std::uint32_t phase = 0;
    std::string ending;
    if (!(ls >> snap.current >> snap.steps >> snap.backlog_size >>
          phase >> ending) ||
        phase > 1 || !desc_.find(snap.current))
      return false;
    snap.phase = static_cast<GalVnPhase>(phase);
    snap.ending_id = ending == "-" ? "" : ending;
    snap.vars = desc_.initial_vars;
    std::string kv;
    while (ls >> kv) {
      const auto eq = kv.find('=');
      if (eq == std::string::npos) return false;
      const std::string k = kv.substr(0, eq);
      if (!snap.vars.count(k)) return false;
      try {
        snap.vars[k] = std::stoll(kv.substr(eq + 1));
      } catch (...) {
        return false;
      }
    }
    return true;
  };
  while (std::getline(in, line)) {
    std::istringstream ls(line);
    std::string kind;
    ls >> kind;
    if (kind == "config") {
      GalVnConfig c;
      if (!(ls >> c.true_end_affinity >> c.good_end_affinity))
        return make_error(ErrorCode::ParseError,
                          "galvn save config malformed");
      if (auto s = c.validate(); !s) return s;
      candidate.desc_.config = c;
    } else if (kind == "session") {
      Snapshot snap;
      if (!parse_state(ls, snap))
        return make_error(ErrorCode::ParseError,
                          "galvn save session malformed");
      candidate.current_ = snap.current;
      candidate.vars_ = snap.vars;
      candidate.steps_ = snap.steps;
      candidate.phase_ = snap.phase;
      candidate.ending_id_ = snap.ending_id;
      saw_session = true;
    } else if (kind == "backlog") {
      candidate.backlog_.clear();
      std::string id;
      while (ls >> id) {
        if (!desc_.find(id))
          return make_error(ErrorCode::ParseError,
                            "galvn save backlog node missing");
        candidate.backlog_.push_back(id);
      }
      saw_backlog = true;
    } else if (kind == "history") {
      Snapshot snap;
      if (!parse_state(ls, snap))
        return make_error(ErrorCode::ParseError,
                          "galvn save history malformed");
      candidate.history_.push_back(snap);
    } else {
      return make_error(ErrorCode::ParseError,
                        "galvn save unknown line: " + line);
    }
  }
  if (!saw_session || !saw_backlog)
    return make_error(ErrorCode::ParseError, "galvn save incomplete");
  *this = candidate;
  return ok_status();
}

namespace {
// Bounded counts/strings: a corrupt/hostile buffer must
// not force unbounded allocation before validation.
constexpr std::uint32_t kMaxStateItems = 4096;
constexpr std::size_t kMaxStateString = 1u << 20;

void write_effects(BinaryWriter& w,
                   const std::vector<GalVnEffect>& effects) {
  w.write_u32(static_cast<std::uint32_t>(effects.size()));
  for (const auto& e : effects) {
    w.write_string(e.var);
    w.write_i64(e.delta);
  }
}
void write_vars(BinaryWriter& w,
                const std::map<std::string, std::int64_t>& vars) {
  w.write_u32(static_cast<std::uint32_t>(vars.size()));
  for (const auto& [k, v] : vars) {
    w.write_string(k);
    w.write_i64(v);
  }
}

Status read_string_field(BinaryReader& r, std::string* out,
                         const char* name) {
  auto got = r.read_string();
  if (!got) return got.error();
  if (got.value().size() > kMaxStateString)
    return bad((std::string("galvn state string too large: ") + name)
                   .c_str());
  *out = std::move(got.value());
  return ok_status();
}
Status read_count(BinaryReader& r, std::uint32_t* out,
                  const char* name) {
  auto got = r.read_u32();
  if (!got) return got.error();
  if (got.value() > kMaxStateItems)
    return bad((std::string("galvn state count too large: ") + name)
                   .c_str());
  *out = got.value();
  return ok_status();
}
Status read_effects(BinaryReader& r,
                    std::vector<GalVnEffect>* out) {
  std::uint32_t count = 0;
  if (auto s = read_count(r, &count, "effects"); !s) return s;
  out->resize(count);
  for (auto& e : *out) {
    if (auto s = read_string_field(r, &e.var, "effect.var"); !s)
      return s;
    auto delta = r.read_i64();
    if (!delta) return delta.error();
    e.delta = delta.value();
  }
  return ok_status();
}
Status read_vars(BinaryReader& r,
                 std::map<std::string, std::int64_t>* out) {
  std::uint32_t count = 0;
  if (auto s = read_count(r, &count, "vars"); !s) return s;
  out->clear();
  for (std::uint32_t i = 0; i < count; ++i) {
    std::string name;
    if (auto s = read_string_field(r, &name, "var.name"); !s)
      return s;
    auto value = r.read_i64();
    if (!value) return value.error();
    if (!out->emplace(name, value.value()).second)
      return bad("galvn state duplicate var");
  }
  return ok_status();
}
// Session/history var sets must match the declared set
// exactly: no undeclared, no missing.
bool vars_match_declared(
    const GalVnStoryDesc& desc,
    const std::map<std::string, std::int64_t>& vars) {
  if (vars.size() != desc.initial_vars.size()) return false;
  for (const auto& [k, v] : vars) {
    (void)v;
    if (!desc.initial_vars.count(k)) return false;
  }
  return true;
}
bool phase_consistent(const GalVnStoryDesc& desc,
                      const std::string& current, GalVnPhase phase,
                      const std::string& ending_id) {
  const GalVnNode* n = desc.find(current);
  if (n == nullptr || n->kind == GalVnNodeKind::EndingGate)
    return false;
  if (phase == GalVnPhase::Ended)
    return n->kind == GalVnNodeKind::Ending &&
           ending_id == n->ending_id;
  return n->kind != GalVnNodeKind::Ending && ending_id.empty();
}
}  // namespace

std::vector<std::uint8_t> GalVnSession::serialize_state() const {
  BinaryWriter w;
  w.write_header(kStateMagic, kStateVersion);
  w.write_i64(desc_.config.true_end_affinity);
  w.write_i64(desc_.config.good_end_affinity);
  write_vars(w, desc_.initial_vars);
  w.write_u32(static_cast<std::uint32_t>(desc_.nodes.size()));
  for (const auto& n : desc_.nodes) {
    w.write_string(n.id);
    w.write_u32(static_cast<std::uint32_t>(n.kind));
    w.write_string(n.speaker);
    w.write_string(n.text);
    w.write_string(n.next);
    w.write_u32(static_cast<std::uint32_t>(n.choices.size()));
    for (const auto& c : n.choices) {
      w.write_string(c.label);
      w.write_string(c.target);
      w.write_string(c.condition_var);
      w.write_i64(c.condition_min);
      write_effects(w, c.effects);
    }
    w.write_string(n.gate_var);
    w.write_string(n.gate_true);
    w.write_string(n.gate_good);
    w.write_string(n.gate_normal);
    w.write_string(n.ending_id);
    write_effects(w, n.on_enter);
  }
  w.write_string(desc_.start_node);
  w.write_string(current_);
  write_vars(w, vars_);
  w.write_u64(steps_);
  w.write_u32(static_cast<std::uint32_t>(phase_));
  w.write_string(ending_id_);
  w.write_u32(static_cast<std::uint32_t>(backlog_.size()));
  for (const auto& b : backlog_) w.write_string(b);
  w.write_u32(static_cast<std::uint32_t>(history_.size()));
  for (const auto& h : history_) {
    w.write_string(h.current);
    write_vars(w, h.vars);
    w.write_u64(h.steps);
    w.write_u64(static_cast<std::uint64_t>(h.backlog_size));
    w.write_u32(static_cast<std::uint32_t>(h.phase));
    w.write_string(h.ending_id);
  }
  w.finalize_with_crc();
  return w.bytes();
}

Status GalVnSession::restore_state(
    const std::vector<std::uint8_t>& bytes) {
  BinaryReader r(bytes);
  if (auto s = r.verify_crc(); !s) return s;
  auto header = r.read_header(kStateMagic, kStateVersion, kStateVersion);
  if (!header) return header.error();
  // Parse into a candidate; commit only on full success
  // so any rejection retains the live session untouched.
  GalVnStoryDesc desc;
  auto read_i64_into = [&](std::int64_t* out) -> Status {
    auto got = r.read_i64();
    if (!got) return got.error();
    *out = got.value();
    return ok_status();
  };
  if (auto s = read_i64_into(&desc.config.true_end_affinity); !s)
    return s;
  if (auto s = read_i64_into(&desc.config.good_end_affinity); !s)
    return s;
  if (auto s = read_vars(r, &desc.initial_vars); !s) return s;
  std::uint32_t node_count = 0;
  if (auto s = read_count(r, &node_count, "nodes"); !s) return s;
  desc.nodes.resize(node_count);
  for (auto& n : desc.nodes) {
    if (auto s = read_string_field(r, &n.id, "node.id"); !s)
      return s;
    auto kind = r.read_u32();
    if (!kind) return kind.error();
    if (kind.value() > 3) return bad("galvn state node kind unknown");
    n.kind = static_cast<GalVnNodeKind>(kind.value());
    if (auto s = read_string_field(r, &n.speaker, "node.speaker"); !s)
      return s;
    if (auto s = read_string_field(r, &n.text, "node.text"); !s)
      return s;
    if (auto s = read_string_field(r, &n.next, "node.next"); !s)
      return s;
    std::uint32_t choice_count = 0;
    if (auto s = read_count(r, &choice_count, "choices"); !s)
      return s;
    n.choices.resize(choice_count);
    for (auto& c : n.choices) {
      if (auto s = read_string_field(r, &c.label, "choice.label"); !s)
        return s;
      if (auto s = read_string_field(r, &c.target, "choice.target");
          !s)
        return s;
      if (auto s = read_string_field(r, &c.condition_var,
                                     "choice.condition_var");
          !s)
        return s;
      if (auto s = read_i64_into(&c.condition_min); !s) return s;
      if (auto s = read_effects(r, &c.effects); !s) return s;
    }
    if (auto s = read_string_field(r, &n.gate_var, "node.gate_var");
        !s)
      return s;
    if (auto s = read_string_field(r, &n.gate_true, "node.gate_true");
        !s)
      return s;
    if (auto s = read_string_field(r, &n.gate_good, "node.gate_good");
        !s)
      return s;
    if (auto s = read_string_field(r, &n.gate_normal,
                                   "node.gate_normal");
        !s)
      return s;
    if (auto s = read_string_field(r, &n.ending_id, "node.ending_id");
        !s)
      return s;
    if (auto s = read_effects(r, &n.on_enter); !s) return s;
  }
  if (auto s = read_string_field(r, &desc.start_node, "start_node");
      !s)
    return s;
  if (auto s = desc.validate(); !s) return s;

  std::string current;
  if (auto s = read_string_field(r, &current, "current"); !s)
    return s;
  std::map<std::string, std::int64_t> vars;
  if (auto s = read_vars(r, &vars); !s) return s;
  if (!vars_match_declared(desc, vars))
    return bad("galvn state vars do not match declared set");
  auto steps = r.read_u64();
  if (!steps) return steps.error();
  auto phase_raw = r.read_u32();
  if (!phase_raw) return phase_raw.error();
  if (phase_raw.value() > 1) return bad("galvn state phase unknown");
  const GalVnPhase phase =
      static_cast<GalVnPhase>(phase_raw.value());
  std::string ending_id;
  if (auto s = read_string_field(r, &ending_id, "ending_id"); !s)
    return s;
  if (!phase_consistent(desc, current, phase, ending_id))
    return bad("galvn state phase/current inconsistent");
  std::uint32_t backlog_count = 0;
  if (auto s = read_count(r, &backlog_count, "backlog"); !s) return s;
  std::vector<std::string> backlog;
  backlog.resize(backlog_count);
  for (auto& b : backlog) {
    if (auto s = read_string_field(r, &b, "backlog.id"); !s) return s;
    if (!desc.find(b)) return bad("galvn state backlog node missing");
  }
  if (backlog.empty() || backlog.back() != current)
    return bad("galvn state backlog tail is not current node");
  std::uint32_t history_count = 0;
  if (auto s = read_count(r, &history_count, "history"); !s) return s;
  std::vector<Snapshot> history;
  history.resize(history_count);
  std::uint64_t prev_steps = 0;
  for (std::size_t i = 0; i < history.size(); ++i) {
    Snapshot& h = history[i];
    if (auto s = read_string_field(r, &h.current, "history.current");
        !s)
      return s;
    if (auto s = read_vars(r, &h.vars); !s) return s;
    if (!vars_match_declared(desc, h.vars))
      return bad("galvn state history vars mismatch");
    auto h_steps = r.read_u64();
    if (!h_steps) return h_steps.error();
    h.steps = h_steps.value();
    auto h_backlog = r.read_u64();
    if (!h_backlog) return h_backlog.error();
    if (h_backlog.value() > backlog.size())
      return bad("galvn state history backlog_size out of range");
    h.backlog_size = static_cast<std::size_t>(h_backlog.value());
    auto h_phase = r.read_u32();
    if (!h_phase) return h_phase.error();
    if (h_phase.value() > 1)
      return bad("galvn state history phase unknown");
    h.phase = static_cast<GalVnPhase>(h_phase.value());
    if (auto s = read_string_field(r, &h.ending_id,
                                   "history.ending_id");
        !s)
      return s;
    if (!phase_consistent(desc, h.current, h.phase, h.ending_id))
      return bad("galvn state history phase/current inconsistent");
    if (i > 0 && h.steps < prev_steps)
      return bad("galvn state history steps not monotonic");
    prev_steps = h.steps;
  }
  if (!history.empty() && history.back().steps > steps.value())
    return bad("galvn state history steps exceed session steps");
  if (!r.at_end()) return bad("galvn state trailing bytes");

  desc_ = std::move(desc);
  current_ = std::move(current);
  vars_ = std::move(vars);
  steps_ = steps.value();
  phase_ = phase;
  ending_id_ = std::move(ending_id);
  backlog_ = std::move(backlog);
  history_ = std::move(history);
  return ok_status();
}

Status GalVnSession::save_state(const std::string& path) const {
  if (path.empty()) return bad("galvn state path empty");
  return fs::write_binary_file_atomic(path, serialize_state());
}

Status GalVnSession::load_state(const std::string& path) {
  if (path.empty()) return bad("galvn state path empty");
  auto bytes = fs::read_binary_file(path);
  if (!bytes) return bytes.error();
  return restore_state(bytes.value());
}

std::string GalVnSession::evidence_summary() const {
  std::ostringstream out;
  out << "galvn carrier phase=" << to_string(phase_)
      << " node=" << current_ << " steps=" << steps_
      << " affinity=" << var("affinity")
      << " ending=" << (ending_id_.empty() ? "-" : ending_id_)
      << " backlog=" << backlog_.size()
      << " state_hash=" << state_hash();
  return out.str();
}

}  // namespace wf::framework
