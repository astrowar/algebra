// ── Definitions for <algebra/expr/expr_cons.hpp> ─────────────────────────────
// See the header for the contract: iterative hash, kind-agnostic number
// normalization, verification against hash collisions, honest refusals.

#include <algebra/expr/expr_cons.hpp>
#include <algebra/matching/matching.hpp>

#include <cstdint>
#include <cstring>
#include <functional>
#include <utility>

namespace algebra {
namespace {

// boost-style hash combine.
constexpr std::size_t kSeed = 1469598103934665603ULL;

constexpr auto mix(std::size_t h, std::size_t v) -> std::size_t {
    h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return h;
}

// Tags keep the different leaf kinds in disjoint hash regions.
constexpr std::size_t kTagInt    = std::size_t{1} << 62;
constexpr std::size_t kTagReal   = std::size_t{2} << 62;
// Poison (bad) values are never equal to anything — including themselves —
// so they need no consistency; one tag keeps them out of the valid region.
constexpr std::size_t kTagPoison = std::size_t{3} << 62;
// Any constant distinct from the other tags works — mix() scrambles it with
// the value; the tags are labels, not bit regions.
constexpr std::size_t kTagComplex = 0xDEADBEEFCAFEBABEULL;

// Hash of a numeric leaf, consistent with NumValue::operator==:
//   - integral values (any kind) hash by their exact integer, so
//     2, 2/1 and 2.0 collide onto one bucket;
//   - non-integral values hash by the promoted double bits (with -0.0
//     normalized to +0.0, since operator== calls them equal).
// Conservative note: an integral Real outside int64 range can be == to an
// Int yet hash differently (as_int() range-checks); that only misses a dedup
// opportunity, never fabricates one — verification is structurally_equal.
auto num_hash(const NumValue& n) -> std::size_t {
    if (!n.ok()) return kTagPoison;
    if (n.kind == NumValue::Kind::ComplexValue) {
        // Consistency with the component-wise ==: a zero imaginary part means
        // the value equals its real part (2 == 2+0i), so it must hash like
        // it. Otherwise: tag + each part's own hash (the part hashes are
        // already ==-consistent: 1/2 and 0.5 hash alike).
        const NumValue re = n.re_value(), im = n.im_value();
        if (im == NumValue{std::int64_t{0}}) return num_hash(re);
        if (!re.ok() || !im.ok()) return kTagPoison;
        return mix(kTagComplex, mix(num_hash(re), num_hash(im)));
    }
    if (const auto iv = n.as_int())
        return mix(kTagInt, static_cast<std::size_t>(*iv));
    double d = n.to_real();
    if (d == 0.0) d = 0.0;   // -0.0 == 0.0 under operator==
    std::uint64_t bits = 0;
    std::memcpy(&bits, &d, sizeof(bits));
    return mix(kTagReal, static_cast<std::size_t>(bits));
}

auto name_hash(const std::string& s) -> std::size_t {
    return std::hash<std::string>{}(s);
}

} // namespace

// Iterative post-order hash. One frame per node; children fold their finished
// hash into the parent's accumulator when they pop. No reference into the
// worklist survives a push (the vector may reallocate): every stage advance
// re-reads st.back().
auto structural_hash(const Expr& root, const ConsOptions& opts)
    -> std::optional<std::size_t> {
    struct Frame {
        const Expr*  node;
        std::uint8_t stage;   // 0: lhs, 1: rhs, 2: args, 3: fold into parent
        std::size_t  acc;
    };

    std::vector<Frame> st;
    st.reserve(64);
    st.push_back(Frame{&root, 0, kSeed});

    long long visited = 0;
    while (!st.empty()) {
        if (++visited > opts.max_nodes) return std::nullopt;

        const std::uint8_t stage = st.back().stage;
        if (stage == 3) {
            // This node is finished: compute its leaf contribution and fold
            // it into the parent (or return, for the root).
            const Frame f = st.back();
            const Expr& n = *f.node;
            std::size_t h = f.acc;
            switch (n.op) {
                case Expr::Op::Number:   h = mix(h, num_hash(n.num())); break;
                case Expr::Op::Variable: h = mix(h, name_hash(n.name())); break;
                case Expr::Op::Apply:    h = mix(h, name_hash(n.name())); break;
                default: break;
            }
            st.pop_back();
            if (st.empty()) return h;
            st.back().acc = mix(st.back().acc, h);
            continue;
        }

        const Expr& n = *st.back().node;
        if (stage == 0) {
            st.back().acc   = mix(kSeed, static_cast<std::size_t>(n.op) + 1u);
            st.back().stage = 1;
            if (n.lhs) {
                st.push_back(Frame{n.lhs.get(), 0, kSeed});
                continue;
            }
        }
        if (st.back().stage == 1) {
            st.back().stage = 2;
            if (n.rhs) {
                st.push_back(Frame{n.rhs.get(), 0, kSeed});
                continue;
            }
        }
        // stage 2: push the variadic arguments, then finish.
        st.back().stage = 3;
        for (const auto& a : n.args())
            st.push_back(Frame{a.get(), 0, kSeed});
    }
    return std::nullopt;   // unreachable: the loop returns on an empty stack
}

auto ExprCons::intern(const Expr& e, const ConsOptions& opts) -> const Expr* {
    const auto h = structural_hash(e, opts);
    if (!h) return nullptr;   // honest refusal: over budget, no claim made

    auto& bucket = table_[*h];
    for (const Expr* cand : bucket)
        if (structurally_equal(e, *cand))   // collisions never fabricate merges
            return cand;

    auto copy = e.clone();
    const Expr* canonical = copy.get();
    bucket.push_back(canonical);
    nodes_.push_back(std::move(copy));
    ++size_;
    return canonical;
}

auto ExprCons::clear() -> void {
    table_.clear();
    nodes_.clear();
    size_ = 0;
}

} // namespace algebra