// ── Structural keys: the identity proof behind three simplifier decisions ─────────
// `skey` is not decoration. It decides (1) `a/a → 1`, (2) which fractions share a
// denominator when terms merge, and (3) whether two arguments of an elementary
// function are the same subtree (the canonicalise-with-cache in the pair scan).
// Where it is used, an equal key IS treated as an equality proof — so the encoding
// has to be injective: equal trees ⇔ equal strings.
//
// It was not. Two families collided, both value-changing (ISSUES.md 2026-12-10):
//
//   * `Variable` emitted its bare name while `Number` emitted "n" + num_key, so a
//     variable named `n5` had the key of the number 5  →  `5/n5` simplified to 1;
//   * `Apply` concatenated "f" + name + the children's keys with no separator and
//     no arity, so a variable named `fsinx` had the key of `sin(x)`
//     →  `fsinx/sin(x)` → 1, `sin(fsinx) - sin(sin(x))` → 0.
//
// The fix is an S-expression encoding: every node emits its own tag, operands are
// delimited (parenthesis for unary, comma for binary), and names are length-prefixed
// so their content cannot reopen the ambiguity — identifiers are alphanumeric today,
// but user functions arrive through define_function() with no such promise.
//
// One destination string, appended through the whole recursion: the previous body
// built a fresh std::string per node and chained `operator+` five times over, which
// meant one temporary + copy per level instead of one buffer.
#include <algebra/simplify/simplify_term.hpp>
#include <algebra/expr/expr_print.hpp>

#include <cstddef>
#include <string>

namespace algebra::detail::simplify {
namespace {

using E = Expr;

// A name token: "<len>:<name>". Length-prefixing is what makes the encoding
// injective without needing an escape rule that every caller would have to know.
auto append_name(std::string& out, const std::string& name) -> void {
    out += std::to_string(name.size());
    out += ':';
    out += name;
}

void append_skey(std::string& out, const E& t) {
    switch (t.op) {
        case E::Op::Number:
            out += "n(";
            out += detail::expr::num_key(t.num());   // documented injective on NumValue
            out += ')';
            return;
        case E::Op::Variable:
            out += "v(";
            append_name(out, t.name());
            out += ')';
            return;
        case E::Op::Neg:
            out += "neg(";
            append_skey(out, *t.lhs);
            out += ')';
            return;
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Div:
        case E::Op::Pow: {
            // Tags stay distinct words: "-(" served both Neg and Sub before, and
            // only the presence of a comma kept them apart.
            const char* tag = (t.op == E::Op::Add) ? "add"
                            : (t.op == E::Op::Sub) ? "sub"
                            : (t.op == E::Op::Mul) ? "mul"
                            : (t.op == E::Op::Div) ? "div"
                                                   : "pow";
            out += tag;
            out += '(';
            append_skey(out, *t.lhs);
            out += ',';
            append_skey(out, *t.rhs);
            out += ')';
            return;
        }
        case E::Op::Apply: {
            // Arity is part of the tag data: f(a,b) and f(a)(b) must never agree,
            // and the children are self-delimiting, so plain concatenation is safe.
            out += "app(";
            out += std::to_string(t.args().size());
            out += ':';
            append_name(out, t.name());
            for (const auto& a : t.args())
                append_skey(out, *a);
            out += ')';
            return;
        }
    }
    out += "?";
}

}  // namespace

auto skey(const Expr& t) -> std::string {
    std::string out;
    append_skey(out, t);
    return out;
}

}  // namespace algebra::detail::simplify