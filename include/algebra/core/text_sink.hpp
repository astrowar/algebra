#pragma once
// ── Text sink (internal) — the core's only text backend ───────────────────────
// Every diagnostic/printer in the tree used to build strings through
// `std::ostringstream`. That is not free on a bare target: `<sstream>` drags
// ios_base, the locale facets and codecvt/collate/moneypunct/time_get into every
// TU that formats anything (measured 2026-12-10 — see TODO_TAMANHO_ESP32.md §S:
// ~628 KB of libstdc++ linked into a program that only parses and simplifies).
// The core never writes to a terminal; it only appends. So it appends here.
//
// Contract: identical text to what the stream path produced. The single place
// where that needed care is Real leaves (see format_real below); integers,
// rationals and literals were always plain appends.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail {
namespace text {

class Sink {
public:
    void put(std::string_view t) { s_.append(t.data(), t.size()); }
    void put(char c) { s_.push_back(c); }
    void put_int(std::int64_t v) { s_ += std::to_string(v); }
    void put_size(std::size_t v) { s_ += std::to_string(v); }

    [[nodiscard]] auto str() const -> std::string { return s_; }
    // Raw view over the buffer: lets callers hash/format WITHOUT materializing
    // a std::string (TODO_PRIORITARIO.md P4 — e.g. EqualityContext::id()).
    [[nodiscard]] auto data() const -> const char* { return s_.data(); }
    [[nodiscard]] auto size() const -> std::size_t { return s_.size(); }
    // Take the buffer and keep going with an empty one (nested fragments).
    [[nodiscard]] auto take() -> std::string {
        std::string out = std::move(s_);
        s_.clear();
        return out;
    }

private:
    std::string s_;
};

// Real leaves print as `os.precision(max_digits10); os << d` printed before:
// defaultfloat at that precision IS printf's %.*g at the same precision, so this
// is byte-identical rather than merely close. Checked over 250k values
// (subnormals, denorm_min, max, inf, -inf, nan, ±0, integer-valued doubles and
// 200k uniform draws) on 2026-12-10: zero divergences.
// `prec` is the stream precision the caller used to set (max_digits10 for value
// keys and printed leaves; the numeric solvers asked for 12 digits).
//
// Buffer contract (snprintf-style): writes a NUL-terminated rendering into `out`
// when cap > 0 and RETURNS THE NUMBER OF CHARS EXCLUDING the NUL; a return >=
// cap means truncation. char[48] fits every double rendering (%g or %.Ng).
// The second overload is the common max_digits10 case. Defined once, in
// src/numeric/numeric_detail.cpp — a formatter duplicated per TU is exactly the
// drift risk num_key's own comment warns about.
[[nodiscard]] auto format_real(double d, int prec, char* out, std::size_t cap) -> std::size_t;
[[nodiscard]] auto format_real(double d, char* out, std::size_t cap) -> std::size_t;

}  // namespace text
}  // namespace detail