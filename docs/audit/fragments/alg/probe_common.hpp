// probe_common.hpp — serialização/emit compartilhada dos probes de auditoria shc-alg.
// Estilo eq_probe.cpp (tools/audit): JSONL, uma linha por caso. format() para leitura humana.
#pragma once
#include "symmath/symmath.hpp"

#include <cstdio>
#include <string>

namespace probe {

using namespace symmath;

inline std::string esc(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out;
}

inline std::string f(const Expression& e) { return e.is_null() ? "<null>" : esc(format(e)); }

inline const char* kind_name(FailureKind k) { return failure_kind_name(k); }

struct Row {
  std::string id, family, desc, input, output;
  std::string extra;  // campos extras crus JSON ("k":v,...)
};

inline void emit(const Row& r) {
  std::printf("{\"id\":\"%s\",\"family\":\"%s\",\"desc\":\"%s\",\"input\":\"%s\","
              "\"output\":\"%s\"%s}\n",
              r.id.c_str(), r.family.c_str(), r.desc.c_str(), r.input.c_str(),
              r.output.c_str(), r.extra.empty() ? "" : r.extra.c_str());
  std::fflush(stdout);
}

inline Expression X() { return symbol("x"); }
inline Expression Y() { return symbol("y"); }
inline Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

}  // namespace probe