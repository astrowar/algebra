// ── Definitions for <algebra/expr_core.hpp> (compiled once, not per TU)───────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/expr/expr_core.hpp>

#include <array>
#include <utility>
#include <memory>
#include <string_view>

namespace algebra {

// THE owner of the three reserved names: literals live here and nowhere else in
// the core (gate hygiene.core_names). Every other module reaches them by id.
namespace {
// Indexed BY ENUM VALUE (slot 0 is MathConst::None) so a lookup can never drift.
constexpr std::array<std::pair<MathConst, std::string_view>, 4> kConstants{{
    {MathConst::None, {}}, {MathConst::Pi, "pi"}, {MathConst::E, "e"}, {MathConst::I, "i"}}};

// Lazily resolved ids, one per constant. kNoSymbol means "not resolved yet" or
// "cannot be resolved" (tiny registry budget) — both mean: no identity to compare.
std::array<SymbolId, kConstants.size()> g_const_ids{};
}  // namespace

auto const_id(MathConst c) -> SymbolId {
    const auto idx = static_cast<std::size_t>(c);
    if (idx >= kConstants.size() || kConstants[idx].first != c)
        return kNoSymbol;
    SymbolId& slot = g_const_ids[idx];
    if (slot != kNoSymbol)
        return slot;
    slot = intern_name(kConstants[idx].second);   // refusal-safe: stays kNoSymbol
    return slot;
}

auto const_name(MathConst c) -> std::string_view {
    const auto idx = static_cast<std::size_t>(c);
    return idx < kConstants.size() ? kConstants[idx].second : std::string_view();
}

auto math_const_of(SymbolId id) -> MathConst {
    if (id == kNoSymbol)
        return MathConst::None;
    for (const auto& [c, name] : kConstants)
        if (c != MathConst::None && const_id(c) == id)
            return c;
    return MathConst::None;
}

auto is_math_constant(std::string_view n) -> bool {
    // "i" is the imaginary unit (level B): formal.cpp already built exp(i·u)
    // with variable("i"), and no test uses i as a generic variable.
    return n == "pi" || n == "e" || n == "i";
}

// ── Operator-shaped names: conj / re / im, same identity machinery ───────────────
namespace {
constexpr std::array<std::pair<CoreOp, std::string_view>, 4> kCoreOps{{
    {CoreOp::None, {}}, {CoreOp::Conj, "conj"}, {CoreOp::Re, "re"}, {CoreOp::Im, "im"}}};
std::array<SymbolId, kCoreOps.size()> g_coreop_ids{};
}  // namespace

auto core_op_id(CoreOp c) -> SymbolId {
    const auto idx = static_cast<std::size_t>(c);
    if (idx >= kCoreOps.size() || kCoreOps[idx].first != c)
        return kNoSymbol;
    SymbolId& slot = g_coreop_ids[idx];
    if (slot != kNoSymbol)
        return slot;
    slot = intern_name(kCoreOps[idx].second);   // refusal-safe
    return slot;
}

auto core_op_of(SymbolId id) -> CoreOp {
    if (id == kNoSymbol)
        return CoreOp::None;
    for (const auto& [c, name] : kCoreOps)
        if (c != CoreOp::None && core_op_id(c) == id)
            return c;
    return CoreOp::None;
}
}  // namespace algebra