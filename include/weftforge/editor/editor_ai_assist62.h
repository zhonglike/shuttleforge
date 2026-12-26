#pragma once

// Shuttleforge editor step 12 (sixty-second cut,
// 2026-12-26): AI assistant panel, data layer.
// Natural-language scene edits are parsed OFFLINE by
// deterministic keyword rules (Chinese + English)
// into a structured intent plan: create / delete /
// move / set-property / select / rename, with target,
// object type, direction, distance, position, count
// and value extracted where stated. Ambiguous or
// underspecified input (two verbs in one clause, no
// verb, create without an object type, move without
// distance or destination, a name matching several
// scene objects, ...) is refused by name as a
// clarification request -- never guessed. Clauses
// split on sentence punctuation / "then" / "然后";
// one bad clause holds the whole plan (no partial
// plan). The plan is never executed here: it is
// produced awaiting user confirmation, confirmation
// is recorded as data, and execute_plan refuses by
// name in this layer.
//
// A3 online is unauthorized, always:
// kA3OnlineAuthorized is false, a config claiming
// a3_online_authorized or requesting online assist
// refuses by name (AiOnlineDenied, same caliber as
// the AICL layers: a3_online_authorized=false), an
// explicit online request refuses by name, and
// request text asking to go online refuses by name.
// There is no authorized online mode in this layer
// and no network call of any kind. Header-only;
// real-window panel rendering NOT_VERIFIED.

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::ai62 {

inline constexpr bool kRealWindowVerified = false;
// A3 online channel: unauthorized in this layer,
// permanently. Any online request refuses by name
// (AiOnlineDenied); see request_online_assist.
inline constexpr bool kA3OnlineAuthorized = false;
inline constexpr std::size_t kMaxInputLength = 2048;
inline constexpr std::size_t kMaxClauses = 16;
inline constexpr std::size_t kMaxCatalogObjects = 8192;
inline constexpr std::int64_t kMaxCreateCount = 1000;

struct AiAssistConfig {
  // Must stay false: A3 online channel unauthorized.
  // True refuses by name, always (AiOnlineDenied).
  bool a3_online_authorized = false;
  // Asking this layer to use an online model also
  // refuses by name, always (AiOnlineDenied).
  bool online_requested = false;
};

// Scene objects the parser may resolve names against.
struct SceneObjectRef {
  std::string id;
  std::string name;
  std::string type;  // e.g. "cube", "light"
  bool operator==(const SceneObjectRef& o) const {
    return id == o.id && name == o.name && type == o.type;
  }
};

enum class IntentKind {
  Create,
  Delete,
  Move,
  SetProperty,
  Select,
  Rename,
};

inline const char* intent_kind_name(IntentKind kind) {
  switch (kind) {
    case IntentKind::Create: return "create";
    case IntentKind::Delete: return "delete";
    case IntentKind::Move: return "move";
    case IntentKind::SetProperty: return "set-property";
    case IntentKind::Select: return "select";
    case IntentKind::Rename: return "rename";
  }
  return "?";
}

enum class Direction {
  None,
  Left,
  Right,
  Forward,
  Back,
  Up,
  Down,
};

inline const char* direction_name(Direction direction) {
  switch (direction) {
    case Direction::None: return "none";
    case Direction::Left: return "left";
    case Direction::Right: return "right";
    case Direction::Forward: return "forward";
    case Direction::Back: return "back";
    case Direction::Up: return "up";
    case Direction::Down: return "down";
  }
  return "?";
}

struct Intent {
  IntentKind kind = IntentKind::Select;
  // Resolved catalog target (empty when the target is
  // named by type only or is a create).
  std::string target_id;
  std::string target_name;
  // Object type for create, or target-by-type.
  std::string object_type;
  std::string property;    // set-property
  std::string value_text;  // color word / bool / raw value
  bool has_number = false;
  double number_value = 0.0;  // distance / numeric value
  Direction direction = Direction::None;
  bool has_position = false;
  std::array<double, 3> position{0.0, 0.0, 0.0};
  std::int64_t count = 1;  // create count
  std::string new_name;    // create name / rename target
  bool operator==(const Intent& o) const {
    return kind == o.kind && target_id == o.target_id &&
           target_name == o.target_name &&
           object_type == o.object_type &&
           property == o.property &&
           value_text == o.value_text &&
           has_number == o.has_number &&
           number_value == o.number_value &&
           direction == o.direction &&
           has_position == o.has_position &&
           position == o.position && count == o.count &&
           new_name == o.new_name;
  }
};

struct IntentPlan {
  // Hard refusal (online request, invalid input,
  // bad catalog). Empty when a plan or a
  // clarification was produced.
  std::string error;
  // Ambiguous / underspecified input: no intents are
  // produced; clarification_code names the defect and
  // clarification_question is what to ask the user.
  bool needs_clarification = false;
  std::string clarification_code;
  std::string clarification_question;
  std::vector<Intent> intents;
  // Plans are never executed by this layer.
  bool requires_confirmation = true;
  bool executed = false;
  bool a3_online_authorized = false;  // asserted false
  bool ok() const {
    return error.empty() && !needs_clarification;
  }
};

namespace detail {
inline std::string lowered(const std::string& text) {
  std::string out = text;
  for (char& c : out)
    if (c >= 'A' && c <= 'Z')
      c = static_cast<char>(c - 'A' + 'a');
  return out;
}
inline bool contains(const std::string& text,
                     const std::string& needle) {
  return text.find(needle) != std::string::npos;
}
inline bool contains_any(
    const std::string& text,
    const std::vector<std::string>& needles) {
  for (const std::string& needle : needles)
    if (contains(text, needle)) return true;
  return false;
}
inline std::string trim(const std::string& text) {
  const std::size_t begin = text.find_first_not_of(" \t\r\n");
  if (begin == std::string::npos) return "";
  const std::size_t end = text.find_last_not_of(" \t\r\n");
  return text.substr(begin, end - begin + 1);
}
// Split into clauses on sentence punctuation and
// sequence words. Byte-wise splitting is safe for
// UTF-8: the separators are whole code points and
// cannot appear inside another character.
inline std::vector<std::string> split_clauses(
    const std::string& text) {
  static const std::vector<std::string> separators = {
      "。", "；", ";", "\n", "，然后", ", then ", " then ",
      "然后", "接着"};
  std::vector<std::string> clauses;
  std::string rest = text;
  while (!rest.empty()) {
    std::size_t best_pos = std::string::npos;
    std::size_t best_len = 0;
    for (const std::string& sep : separators) {
      const std::size_t pos = rest.find(sep);
      if (pos != std::string::npos &&
          (best_pos == std::string::npos || pos < best_pos)) {
        best_pos = pos;
        best_len = sep.size();
      }
    }
    if (best_pos == std::string::npos) break;
    const std::string clause = trim(rest.substr(0, best_pos));
    if (!clause.empty()) clauses.push_back(clause);
    rest = rest.substr(best_pos + best_len);
  }
  const std::string tail = trim(rest);
  if (!tail.empty()) clauses.push_back(tail);
  return clauses;
}
// Quoted name: 「...」 "..." '...' 《...》.
inline std::string quoted_name(const std::string& text) {
  static const std::vector<std::pair<std::string, std::string>>
      pairs = {{"「", "」"}, {"《", "》"}, {"\"", "\""},
               {"'", "'"}};
  for (const auto& [open, close] : pairs) {
    const std::size_t begin = text.find(open);
    if (begin == std::string::npos) continue;
    const std::size_t start = begin + open.size();
    const std::size_t end = text.find(close, start);
    if (end != std::string::npos && end > start)
      return text.substr(start, end - start);
  }
  return "";
}
// First arabic number (int or decimal, optional sign)
// in the text.
inline bool arabic_number(const std::string& text,
                          double* value) {
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char c = text[i];
    const bool digit = c >= '0' && c <= '9';
    const bool sign = (c == '-' || c == '+') &&
                      i + 1 < text.size() &&
                      text[i + 1] >= '0' && text[i + 1] <= '9';
    if (!digit && !sign) continue;
    std::size_t j = i;
    if (sign) ++j;
    bool dot = false;
    while (j < text.size() &&
           ((text[j] >= '0' && text[j] <= '9') ||
            (text[j] == '.' && !dot))) {
      if (text[j] == '.') dot = true;
      ++j;
    }
    try {
      *value = std::stod(text.substr(i, j - i));
    } catch (...) {
      return false;
    }
    return std::isfinite(*value);
  }
  return false;
}
// Chinese numeral: 一..九 / 两, 十 compounds
// (十五, 二十, 二十五), optional 负 sign.
inline bool chinese_number(const std::string& text,
                           double* value) {
  static const std::vector<std::pair<std::string, int>> digits = {
      {"一", 1}, {"二", 2}, {"两", 2}, {"三", 3},
      {"四", 4}, {"五", 5}, {"六", 6}, {"七", 7},
      {"八", 8}, {"九", 9}};
  const auto digit_at = [&](std::size_t pos, int* digit,
                            std::size_t* len) {
    for (const auto& [word, v] : digits)
      if (text.compare(pos, word.size(), word) == 0) {
        *digit = v;
        *len = word.size();
        return true;
      }
    return false;
  };
  for (std::size_t i = 0; i < text.size();) {
    int digit = 0;
    std::size_t len = 0;
    const bool has_digit = digit_at(i, &digit, &len);
    const bool has_ten =
        text.compare(i, std::string("十").size(), "十") == 0;
    if (!has_digit && !has_ten) {
      ++i;
      continue;
    }
    int total = 0;
    std::size_t pos = i;
    if (has_digit) {
      const std::size_t after = i + len;
      if (text.compare(after, std::string("十").size(), "十") ==
          0) {
        total = digit * 10;
        pos = after + std::string("十").size();
        int tail = 0;
        std::size_t tail_len = 0;
        if (digit_at(pos, &tail, &tail_len)) total += tail;
      } else {
        total = digit;
      }
    } else {
      total = 10;
      pos = i + std::string("十").size();
      int tail = 0;
      std::size_t tail_len = 0;
      if (digit_at(pos, &tail, &tail_len)) total += tail;
    }
    const bool negative =
        i >= std::string("负").size() &&
        text.compare(i - std::string("负").size(),
                     std::string("负").size(), "负") == 0;
    *value = negative ? -static_cast<double>(total)
                      : static_cast<double>(total);
    return true;
  }
  return false;
}
inline bool any_number(const std::string& text, double* value) {
  return arabic_number(text, value) ||
         chinese_number(text, value);
}
// Position: "x=1 y=2 z=3" or "(1, 2, 3)" / "（1,2,3）".
inline bool parse_position(const std::string& lowered_text,
                           std::array<double, 3>* position) {
  const auto axis = [&](char name, double* value) {
    const std::string key = std::string(1, name) + "=";
    const std::size_t pos = lowered_text.find(key);
    if (pos == std::string::npos) return false;
    return arabic_number(lowered_text.substr(pos + key.size()),
                         value);
  };
  double x = 0, y = 0, z = 0;
  if (axis('x', &x) && axis('y', &y) && axis('z', &z)) {
    *position = {x, y, z};
    return true;
  }
  std::string normalized = lowered_text;
  for (const auto& [from, to] :
       {std::pair<std::string, std::string>{"（", "("},
        {"）", ")"},
        {"，", ","}}) {
    std::size_t pos = 0;
    while ((pos = normalized.find(from, pos)) !=
           std::string::npos) {
      normalized.replace(pos, from.size(), to);
      pos += to.size();
    }
  }
  for (const char* open : {"("}) {
    const std::size_t begin = normalized.find(open);
    if (begin == std::string::npos) continue;
    const std::string rest = normalized.substr(begin + 1);
    std::vector<double> values;
    std::string chunk;
    for (char c : rest) {
      if (c == ',' || c == ')') {
        double v = 0;
        if (arabic_number(chunk, &v)) values.push_back(v);
        chunk.clear();
        if (c == ')') break;
      } else {
        chunk += c;
      }
    }
    if (values.size() == 3) {
      *position = {values[0], values[1], values[2]};
      return true;
    }
  }
  return false;
}
struct KeywordType {
  std::vector<std::string> keywords;
  const char* type;
};
// Longest/most specific first within each type group
// is handled by scanning all and preferring the
// longest matched keyword.
inline const std::vector<KeywordType>& object_types() {
  static const std::vector<KeywordType> types = {
      {{"立方体", "方块", "箱子", "cube", "box"}, "cube"},
      {{"球体", "球", "sphere", "ball"}, "sphere"},
      {{"圆柱体", "圆柱", "cylinder"}, "cylinder"},
      {{"平面", "地面", "plane", "ground"}, "plane"},
      {{"灯光", "光源", "灯", "light", "lamp"}, "light"},
      {{"摄像机", "相机", "camera"}, "camera"},
      {{"树木", "树", "tree"}, "tree"},
      {{"石头", "岩石", "rock", "stone"}, "rock"},
      {{"房子", "房屋", "house", "building"}, "house"},
      {{"角色", "人物", "character", "npc"}, "character"},
      {{"粒子", "particle"}, "particle"},
      {{"墙壁", "墙", "wall"}, "wall"},
      {{"门", "door"}, "door"},
  };
  return types;
}
// All distinct object types named in the clause.
inline std::vector<std::string> named_types(
    const std::string& lowered_text) {
  std::vector<std::string> found;
  for (const KeywordType& entry : object_types()) {
    bool hit = false;
    for (const std::string& keyword : entry.keywords)
      if (contains(lowered_text, keyword)) hit = true;
    if (hit) found.push_back(entry.type);
  }
  return found;
}
struct KeywordValue {
  std::vector<std::string> keywords;
  const char* value;
};
inline bool match_keyword_value(
    const std::string& lowered_text,
    const std::vector<KeywordValue>& table,
    std::string* value) {
  std::size_t best_len = 0;
  bool found = false;
  for (const KeywordValue& entry : table)
    for (const std::string& keyword : entry.keywords)
      if (contains(lowered_text, keyword) &&
          keyword.size() > best_len) {
        best_len = keyword.size();
        *value = entry.value;
        found = true;
      }
  return found;
}
inline std::string fmt(double value) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%g", value);
  return buf;
}
}  // namespace detail

inline std::string online_denied_error(
    const std::string& trigger) {
  return "AiAssistA3OnlineDenied:AiOnlineDenied:" + trigger +
         ":a3_online_authorized=false"
         ":A3 online channel unauthorized"
         ":never_authorized_in_this_layer=true";
}

// Explicit online request: refused by name, always.
inline std::string request_online_assist() {
  return online_denied_error("online_requested=true");
}

namespace detail {
struct ClauseOutcome {
  std::string clarification_code;
  std::string clarification_question;
  Intent intent;
  bool ok() const { return clarification_code.empty(); }
};
inline ClauseOutcome clarify(const std::string& code,
                             const std::string& question) {
  ClauseOutcome out;
  out.clarification_code = code;
  out.clarification_question = question;
  return out;
}

inline ClauseOutcome parse_clause(
    const std::string& clause,
    const std::vector<SceneObjectRef>& catalog) {
  const std::string text = lowered(clause);
  // Verb detection. Rename phrases are checked first
  // so their 改 does not also count as set-property.
  const bool rename = contains_any(
      text, {"重命名", "改名", "rename"});
  const bool create = contains_any(
      text, {"创建", "新建", "添加", "生成", "放一个",
             "create", "add ", "spawn", "make "});
  const bool remove = contains_any(
      text, {"删除", "移除", "去掉", "delete", "remove",
             "destroy"});
  const bool move = contains_any(
      text, {"移动", "挪动", "挪", "移到", "移", "move", "shift"});
  const bool select = contains_any(
      text, {"选中", "选择", "select", "pick "});
  bool set_property = contains_any(
      text, {"设置", "改成", "改为", "调整", "set ",
             "change"});
  // "把颜色改成红色" style: 改 + property word.
  static const std::vector<KeywordValue> properties = {
      {{"颜色", "color", "colour"}, "color"},
      {{"大小", "缩放", "尺寸", "size", "scale"}, "scale"},
      {{"位置", "坐标", "position"}, "position"},
      {{"旋转", "角度", "rotation"}, "rotation"},
      {{"可见", "显示", "隐藏", "visible", "visibility"},
       "visible"},
      {{"血量", "生命", "health"}, "health"},
      {{"速度", "speed"}, "speed"},
      {{"亮度", "强度", "intensity", "brightness"},
       "intensity"},
  };
  std::string property;
  const bool has_property =
      match_keyword_value(text, properties, &property);
  if (!rename && has_property &&
      contains_any(text, {"改", "调"}))
    set_property = true;
  if (rename) set_property = false;

  std::vector<std::string> verbs;
  if (create) verbs.push_back("create");
  if (remove) verbs.push_back("delete");
  if (move) verbs.push_back("move");
  if (set_property) verbs.push_back("set-property");
  if (select) verbs.push_back("select");
  if (rename) verbs.push_back("rename");
  if (verbs.empty())
    return clarify(
        "AiIntentUnknownVerb:clause=" + clause,
        "没听懂要做什么：创建、删除、移动、改属性、"
        "选中还是重命名？");
  if (verbs.size() > 1) {
    std::string joined;
    for (std::size_t i = 0; i < verbs.size(); ++i) {
      if (i > 0) joined += ",";
      joined += verbs[i];
    }
    return clarify(
        "AiIntentAmbiguousVerb:clause=" + clause +
            ":verbs=" + joined,
        "一句话里有多个动作（" + joined +
            "），请拆开一句一个动作。");
  }

  Intent intent;
  const std::string quoted = quoted_name(clause);
  const std::vector<std::string> types = named_types(text);

  // Resolve a catalog target by quoted name, else by
  // a catalog name appearing in the clause.
  const auto resolve_target = [&]() -> ClauseOutcome {
    std::vector<const SceneObjectRef*> matches;
    if (!quoted.empty()) {
      for (const SceneObjectRef& object : catalog)
        if (object.name == quoted) matches.push_back(&object);
    }
    if (matches.empty()) {
      std::size_t best_len = 0;
      for (const SceneObjectRef& object : catalog)
        if (!object.name.empty() &&
            contains(clause, object.name) &&
            object.name.size() >= best_len) {
          if (object.name.size() > best_len) {
            matches.clear();
            best_len = object.name.size();
          }
          matches.push_back(&object);
        }
    }
    if (matches.size() > 1) {
      std::string ids;
      for (std::size_t i = 0; i < matches.size(); ++i) {
        if (i > 0) ids += ",";
        ids += matches[i]->id;
      }
      return clarify(
          "AiIntentAmbiguousTarget:name=" +
              matches.front()->name + ":ids=" + ids,
          "场景里有多个叫「" + matches.front()->name +
              "」的对象（" + ids + "），指哪一个？");
    }
    if (matches.size() == 1) {
      intent.target_id = matches.front()->id;
      intent.target_name = matches.front()->name;
      intent.object_type = matches.front()->type;
    } else if (!quoted.empty()) {
      intent.target_name = quoted;
    }
    return ClauseOutcome{};
  };

  if (create) {
    intent.kind = IntentKind::Create;
    if (types.empty())
      return clarify(
          "AiIntentMissingObjectType:clause=" + clause,
          "要创建什么？立方体、球、灯光、相机、树……");
    if (types.size() > 1) {
      std::string joined;
      for (std::size_t i = 0; i < types.size(); ++i) {
        if (i > 0) joined += ",";
        joined += types[i];
      }
      return clarify(
          "AiIntentAmbiguousObjectType:clause=" + clause +
              ":types=" + joined,
          "提到了多种对象（" + joined +
              "），一次创建一种，请拆开说。");
    }
    intent.object_type = types.front();
    double number = 0;
    if (any_number(text, &number) &&
        (contains_any(text, {"个", "只", "棵", "盏"}) ||
         contains(text, " x") || contains(text, "x "))) {
      const std::int64_t count =
          static_cast<std::int64_t>(std::llround(number));
      if (count < 1 || count > kMaxCreateCount)
        return clarify(
            "AiIntentCountOutOfRange:count=" +
                std::to_string(count) + ":range=1.." +
                std::to_string(kMaxCreateCount),
            "创建数量要在 1.." +
                std::to_string(kMaxCreateCount) + " 之间。");
      intent.count = count;
    }
    intent.new_name = quoted;
    intent.has_position =
        parse_position(text, &intent.position);
    ClauseOutcome out;
    out.intent = intent;
    return out;
  }

  // All remaining verbs act on an existing target.
  const ClauseOutcome resolved = resolve_target();
  if (!resolved.ok()) return resolved;
  if (intent.target_id.empty() && intent.target_name.empty()) {
    if (types.size() == 1) {
      intent.object_type = types.front();
    } else if (types.size() > 1) {
      return clarify(
          "AiIntentAmbiguousTarget:clause=" + clause,
          "指哪个对象？请说名字（加引号）或只提一种类型。");
    } else {
      return clarify(
          "AiIntentMissingTarget:clause=" + clause,
          "要操作哪个对象？请说它的名字。");
    }
  }

  if (remove) {
    intent.kind = IntentKind::Delete;
  } else if (select) {
    intent.kind = IntentKind::Select;
  } else if (rename) {
    intent.kind = IntentKind::Rename;
    // New name: quoted text that is not the target
    // name, or text after 为/成/to.
    std::string new_name;
    if (!quoted.empty() && quoted != intent.target_name)
      new_name = quoted;
    if (new_name.empty()) {
      for (const char* marker_c :
           {"改名为", "重命名为", "改成", "rename to ",
            "为"}) {
        const std::string marker = marker_c;
        const std::size_t pos = clause.find(marker);
        if (pos != std::string::npos) {
          const std::string rest =
              clause.substr(pos + marker.size());
          const std::string quoted_rest = quoted_name(rest);
          new_name =
              quoted_rest.empty() ? trim(rest) : quoted_rest;
          break;
        }
      }
    }
    if (new_name.empty())
      return clarify(
          "AiIntentMissingNewName:clause=" + clause,
          "要改成什么名字？");
    intent.new_name = new_name;
  } else if (move) {
    intent.kind = IntentKind::Move;
    static const std::vector<KeywordValue> directions = {
        {{"向左", "往左", "左移", "left"}, "left"},
        {{"向右", "往右", "右移", "right"}, "right"},
        {{"向前", "往前", "前移", "forward"}, "forward"},
        {{"向后", "往后", "后移", "back", "backward"},
         "back"},
        {{"向上", "往上", "上移", "抬高", "up"}, "up"},
        {{"向下", "往下", "下移", "降低", "down"}, "down"},
    };
    std::string direction;
    if (match_keyword_value(text, directions, &direction)) {
      if (direction == "left")
        intent.direction = Direction::Left;
      else if (direction == "right")
        intent.direction = Direction::Right;
      else if (direction == "forward")
        intent.direction = Direction::Forward;
      else if (direction == "back")
        intent.direction = Direction::Back;
      else if (direction == "up")
        intent.direction = Direction::Up;
      else
        intent.direction = Direction::Down;
    }
    intent.has_position =
        parse_position(text, &intent.position);
    if (contains_any(text, {"原点", "origin"})) {
      intent.has_position = true;
      intent.position = {0.0, 0.0, 0.0};
    }
    double distance = 0;
    if (!intent.has_position && any_number(text, &distance)) {
      intent.has_number = true;
      intent.number_value = distance;
    }
    if (intent.direction == Direction::None &&
        !intent.has_position)
      return clarify(
          "AiIntentMissingDirection:clause=" + clause,
          "往哪个方向移，或者移到哪个坐标？");
    if (intent.direction != Direction::None &&
        !intent.has_number)
      return clarify(
          "AiIntentMissingDistance:clause=" + clause,
          "移多远？请给个距离（米）。");
  } else {  // set-property
    intent.kind = IntentKind::SetProperty;
    if (!has_property)
      return clarify(
          "AiIntentMissingProperty:clause=" + clause,
          "要改哪个属性？颜色、大小、位置、旋转、"
          "可见、血量、速度还是亮度？");
    intent.property = property;
    if (property == "color") {
      static const std::vector<KeywordValue> colors = {
          {{"红色", "红", "red"}, "red"},
          {{"绿色", "绿", "green"}, "green"},
          {{"蓝色", "蓝", "blue"}, "blue"},
          {{"黄色", "黄", "yellow"}, "yellow"},
          {{"白色", "白", "white"}, "white"},
          {{"黑色", "黑", "black"}, "black"},
          {{"橙色", "橙", "orange"}, "orange"},
          {{"紫色", "紫", "purple"}, "purple"},
          {{"粉色", "粉", "pink"}, "pink"},
          {{"灰色", "灰", "gray", "grey"}, "gray"},
      };
      if (!match_keyword_value(text, colors,
                               &intent.value_text))
        return clarify(
            "AiIntentMissingValue:clause=" + clause +
                ":property=color",
            "改成什么颜色？");
    } else if (property == "visible") {
      if (contains_any(text, {"隐藏", "hide", "invisible",
                              "false", "关"}))
        intent.value_text = "false";
      else if (contains_any(text, {"显示", "show", "visible",
                                   "true", "开"}))
        intent.value_text = "true";
      else
        return clarify(
            "AiIntentMissingValue:clause=" + clause +
                ":property=visible",
            "显示还是隐藏？");
    } else if (property == "position") {
      intent.has_position =
          parse_position(text, &intent.position);
      if (!intent.has_position)
        return clarify(
            "AiIntentMissingValue:clause=" + clause +
                ":property=position",
            "位置改成多少？请给坐标，如 (1, 2, 3)。");
    } else {
      double value = 0;
      if (!any_number(text, &value))
        return clarify(
            "AiIntentMissingValue:clause=" + clause +
                ":property=" + property,
            "改成多少？请给个数值。");
      intent.has_number = true;
      intent.number_value = value;
    }
  }
  ClauseOutcome out;
  out.intent = intent;
  return out;
}
}  // namespace detail

// Offline rule parse. Online configs and online
// requests in the text refuse by name
// (AiOnlineDenied) before any parsing.
inline IntentPlan parse_intent(
    const std::string& input,
    const std::vector<SceneObjectRef>& catalog,
    const AiAssistConfig& config = {}) {
  IntentPlan plan;
  if (config.a3_online_authorized) {
    plan.error =
        online_denied_error("a3_online_authorized=true claimed");
    return plan;
  }
  if (config.online_requested) {
    plan.error = online_denied_error("online_requested=true");
    return plan;
  }
  if (input.size() > kMaxInputLength) {
    plan.error = "AiAssistInputTooLong:length=" +
                 std::to_string(input.size()) + ":max=" +
                 std::to_string(kMaxInputLength);
    return plan;
  }
  for (unsigned char c : input)
    if (c < 0x20 && c != '\n' && c != '\t') {
      plan.error = "AiAssistInputControlCharacter";
      return plan;
    }
  if (catalog.size() > kMaxCatalogObjects) {
    plan.error = "AiAssistCatalogTooLarge:count=" +
                 std::to_string(catalog.size()) + ":max=" +
                 std::to_string(kMaxCatalogObjects);
    return plan;
  }
  for (std::size_t i = 0; i < catalog.size(); ++i) {
    if (catalog[i].id.empty()) {
      plan.error = "AiAssistCatalogIdEmpty:index=" +
                   std::to_string(i);
      return plan;
    }
    for (std::size_t j = i + 1; j < catalog.size(); ++j)
      if (catalog[j].id == catalog[i].id) {
        plan.error =
            "AiAssistCatalogIdDuplicate:id=" + catalog[i].id;
        return plan;
      }
  }
  const std::string text = detail::lowered(input);
  if (detail::contains_any(
          text, {"联网", "在线", "网上搜", "云端", "问gpt",
                 "问 gpt", "search online", "online",
                 "ask gpt", "cloud ai"})) {
    plan.error =
        online_denied_error("online_request_in_text=true");
    return plan;
  }
  const std::vector<std::string> clauses =
      detail::split_clauses(input);
  if (clauses.empty()) {
    plan.needs_clarification = true;
    plan.clarification_code = "AiIntentEmptyInput";
    plan.clarification_question =
        "想让我改场景的什么？例如「创建一个立方体」。";
    return plan;
  }
  if (clauses.size() > kMaxClauses) {
    plan.error = "AiAssistTooManyClauses:count=" +
                 std::to_string(clauses.size()) + ":max=" +
                 std::to_string(kMaxClauses);
    return plan;
  }
  for (const std::string& clause : clauses) {
    const detail::ClauseOutcome outcome =
        detail::parse_clause(clause, catalog);
    if (!outcome.ok()) {
      plan.needs_clarification = true;
      plan.clarification_code = outcome.clarification_code;
      plan.clarification_question =
          outcome.clarification_question;
      plan.intents.clear();  // no partial plan
      return plan;
    }
    plan.intents.push_back(outcome.intent);
  }
  return plan;
}

// Deterministic step lines for the confirmation UI.
inline std::vector<std::string> plan_steps(
    const IntentPlan& plan) {
  std::vector<std::string> steps;
  if (!plan.ok()) return steps;
  for (std::size_t i = 0; i < plan.intents.size(); ++i) {
    const Intent& intent = plan.intents[i];
    std::string line = std::to_string(i + 1) + ". " +
                       intent_kind_name(intent.kind);
    if (!intent.target_id.empty())
      line += " target=" + intent.target_id;
    if (!intent.target_name.empty())
      line += " name=" + intent.target_name;
    if (!intent.object_type.empty())
      line += " type=" + intent.object_type;
    if (intent.kind == IntentKind::Create &&
        intent.count != 1)
      line += " count=" + std::to_string(intent.count);
    if (!intent.new_name.empty())
      line += " new_name=" + intent.new_name;
    if (intent.direction != Direction::None)
      line +=
          std::string(" direction=") +
          direction_name(intent.direction);
    if (intent.has_number)
      line += " value=" + detail::fmt(intent.number_value);
    if (intent.has_position)
      line += " position=(" +
              detail::fmt(intent.position[0]) + "," +
              detail::fmt(intent.position[1]) + "," +
              detail::fmt(intent.position[2]) + ")";
    if (!intent.property.empty())
      line += " property=" + intent.property;
    if (!intent.value_text.empty())
      line += " value_text=" + intent.value_text;
    steps.push_back(line);
  }
  return steps;
}

struct ConfirmationResult {
  std::string error;
  bool confirmed = false;
  bool executed = false;  // asserted false in this layer
  bool ok() const { return error.empty(); }
};

// Record the user's confirmation decision as data.
// Confirming does not execute anything here; the
// editor command layer (not this data layer) would
// apply a confirmed plan.
inline ConfirmationResult confirm_plan(const IntentPlan& plan,
                                       bool user_confirmed) {
  ConfirmationResult result;
  if (!plan.error.empty()) {
    result.error = plan.error;
    return result;
  }
  if (plan.needs_clarification) {
    result.error = "AiAssistPlanNeedsClarification:code=" +
                   plan.clarification_code;
    return result;
  }
  if (plan.intents.empty()) {
    result.error = "AiAssistPlanEmpty";
    return result;
  }
  if (!user_confirmed) {
    result.error = "AiAssistPlanNotConfirmed:intents=" +
                   std::to_string(plan.intents.size());
    return result;
  }
  result.confirmed = true;
  return result;
}

// Execution is outside this data layer, always.
inline std::string execute_plan(const IntentPlan& plan) {
  return "AiAssistExecutionRefused:intents=" +
         std::to_string(plan.intents.size()) +
         ":data_layer_only=true"
         ":awaiting_editor_command_layer=true";
}

inline std::string describe_plan(const IntentPlan& plan) {
  std::string state = "awaiting-confirmation";
  if (!plan.error.empty())
    state = "refused";
  else if (plan.needs_clarification)
    state = "needs-clarification";
  return "AiAssistPlan state=" + state + " intents=" +
         std::to_string(plan.intents.size()) +
         " requires_confirmation=true executed=false"
         " a3_online_authorized=false"
         " real_window=NOT_VERIFIED";
}

}  // namespace wf::editor::ai62
