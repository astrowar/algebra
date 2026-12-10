// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — S6 primitive pseudo-remainder sequence ────────
// Split de polynomial_gcd.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1b): movimento
// puro; o antigo namespace anônimo do kernel é agora poly_ops::poly_kernel
// (declarações em gcd_detail.hpp).
#include <algebra/polynomial/polynomial_gcd.hpp>
#include <algebra/polynomial/polynomial_detail.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/numeric/int128.hpp>
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <algebra/polynomial/gcd_detail.hpp>

namespace algebra::detail::poly_ops {
namespace poly_kernel {


// ── §6 primitive pseudo-remainder sequence ───────────────────────────────────

// Pseudo-remainder with NO final b^remaining factor (allowed variant: callers
// primitive-normalize immediately; the omitted scalar is content/sign only).
auto prem_primitive(const IntPoly& A, const IntPoly& B) -> std::optional<IntPoly> {
    if (A.empty()) return IntPoly{};
    if (B.empty()) return std::nullopt;            // division by zero: caller error
    if (A.size() < B.size()) return A;             // guide: remainder is A itself
    const std::int64_t blc = B.back();
    const std::size_t gd = B.size() - 1;
    IntPoly R = A;
    while (!R.empty() && R.size() - 1 >= gd) {
        const std::size_t k = R.size() - 1 - gd;
        const std::int64_t t = R.back();           // lc(R)
        IntPoly out(std::max(R.size(), k + B.size()), 0);
        for (std::size_t i = 0; i < R.size(); ++i) {
            auto s = gmul(blc, R[i]);
            if (!s) return std::nullopt;
            out[i] = *s;
        }
        for (std::size_t j = 0; j < B.size(); ++j) {
            auto pr = gmul(t, B[j]);
            if (!pr) return std::nullopt;
            auto d = gsub(out[j + k], *pr);
            if (!d) return std::nullopt;
            out[j + k] = *d;
        }
        R.swap(out);
        trim_tail(R);                              // cancellations shrink R honestly
    }
    return R;
}

// §6 gcd_primitive over PRIMITIVE integer inputs: positive-lc primitive gcd,
// nullopt on guard refusal. A constant remainder of primitive inputs is ±1,
// so size<=1 surfaces as the unit case (caller maps it to coprime).
auto gcd_prim_int(const IntPoly& Ain, const IntPoly& Bin) -> std::optional<IntPoly> {
    IntPoly a = Ain, b = Bin;
    if (a.empty() || b.empty()) return std::nullopt;   // caller handles zeros
    if (a.size() < b.size()) std::swap(a, b);          // deg A >= deg B
    while (!b.empty()) {
        if (b.size() == 1) return IntPoly{1};          // unit remainder (guide §6)
        auto r = prem_primitive(a, b);
        if (!r) return std::nullopt;
        if (!primitive_part(*r)) return std::nullopt;
        a = std::move(b);
        b = std::move(*r);
    }
    if (a.back() < 0) {
        // Negating INT64_MIN is undefined -- refuse honestly instead.
        for (std::int64_t c : a)
            if (c == std::numeric_limits<std::int64_t>::min()) return std::nullopt;
        for (auto& c : a) c = -c;
    }
    return a;
}

}  // namespace poly_kernel
}  // namespace algebra::detail::poly_ops
