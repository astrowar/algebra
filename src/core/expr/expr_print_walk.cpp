// ── Expression printer — the ITERATIVE walk (P1 of TODO_ROBUSTEZ_E_HIGIENE) ──
// print_into_impl used to recurse one frame per level with its own sanitizer
// boundary (~150–200 levels under ASan+Debug, measured 2026-12): a tree that
// simplify happily accepted could kill the process at PRINT time. The walk below
// is an explicit task stack — literals, close-parens and nodes popped LIFO — so
// depth costs heap, not stack frames. Output order and every precedence quirk
// are byte-identical transcriptions of the recursive body (R13/R24/R28 notes
// travel with their cases): the value contract of the printer never changes.
#include <algebra/core/text_sink.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/funclib/funclib.hpp>

#include <string>
#include <utility>
#include <vector>

namespace algebra::detail::expr {

namespace fl = algebra::funclib;

void print_num(text::Sink& os, const NumValue& v, int parent_prec);

namespace {

struct PrintTask {
    enum class Kind { Literal, CloseParen, Node };
    Kind        kind  = Kind::Literal;
    std::string text;            // Literal payload
    const Expr* e     = nullptr; // Node payload
    int         prec  = 0;       // parent precedence (Node)
    int         depth = 0;       // node depth for max_depth truncation (Node)
};

auto make_literal(std::string s) -> PrintTask {
    PrintTask t;
    t.text = std::move(s);
    return t;
}

auto make_close() -> PrintTask {
    PrintTask t;
    t.kind = PrintTask::Kind::CloseParen;
    return t;
}

auto make_node(const Expr& e, int prec, int depth) -> PrintTask {
    PrintTask t;
    t.kind  = PrintTask::Kind::Node;
    t.e     = &e;
    t.prec  = prec;
    t.depth = depth;
    return t;
}

} // namespace

void print_into_impl(text::Sink& os, const Expr& n, int parent_prec,
                     int depth, int max_depth) {
    using E = Expr;
    std::vector<PrintTask> st;
    // Push in REVERSE output order: the stack pops front-first.
    auto push_seq = [&st](std::vector<PrintTask> seq) {
        for (auto it = seq.rbegin(); it != seq.rend(); ++it)
            st.push_back(*it);
    };
    st.push_back(make_node(n, parent_prec, depth));

    while (!st.empty()) {
        PrintTask t = std::move(st.back());
        st.pop_back();
        if (t.kind == PrintTask::Kind::Literal) { os.put(t.text); continue; }
        if (t.kind == PrintTask::Kind::CloseParen) { os.put(")"); continue; }
        const E& e = *t.e;
        const int d = t.depth + 1;
        if (max_depth >= 0 && t.depth > max_depth) { os.put("..."); continue; }

        // Function application is self-delimiting (name(…)) — never parenthesized.
        if (e.op == E::Op::Apply) {
            if (fl::is_call(e, fl::Kind::Fact) && e.args().size() == 1) {
                push_seq({make_node(*e.args()[0], prec_pow, d),
                          make_literal("!")});
                continue;
            }
            std::vector<PrintTask> seq{make_literal(std::string(e.name()) + "(")};
            for (std::size_t i = 0; i < e.args().size(); ++i) {
                if (i) seq.push_back(make_literal(", "));
                seq.push_back(make_node(*e.args()[i], prec_add, d));
            }
            seq.push_back(make_close());
            push_seq(std::move(seq));
            continue;
        }
        if (e.op == E::Op::Number) { print_num(os, e.num(), t.prec); continue; }
        if (e.op == E::Op::Variable) { os.put(e.name()); continue; }

        int my_prec = prec_add;
        switch (e.op) {
            case E::Op::Neg:                    my_prec = prec_neg; break;
            case E::Op::Mul: case E::Op::Div:   my_prec = prec_mul; break;
            case E::Op::Pow:                    my_prec = prec_pow; break;
            default: break;   // Add/Sub keep prec_add
        }
        std::vector<PrintTask> seq;
        const bool open = my_prec < t.prec;
        // '(' opens the sequence when needed; ')' closes it at the end.
        if (open) seq.push_back(make_literal("("));
        switch (e.op) {
            case E::Op::Neg:
                seq.push_back(make_literal("-"));
                seq.push_back(make_node(*e.lhs, prec_pow, d));
                break;
            case E::Op::Add:
                seq.push_back(make_node(*e.lhs, my_prec, d));
                if (e.rhs->op == E::Op::Number &&
                    e.rhs->num() < NumValue{std::int64_t{0}}) {
                    // The Add carried "- c".
                    auto pos = -e.rhs->num();
                    if (auto iv = pos.as_int())
                        seq.push_back(make_literal(" - " + std::to_string(*iv)));
                    else {
                        text::Sink tmp;
                        print_num(tmp, pos, prec_mul);
                        seq.push_back(make_literal(" - " + tmp.str()));
                    }
                } else if (e.rhs->op == E::Op::Neg) {
                    // R28: the Neg folds into " - ", so what follows reads under
                    // a leading minus — only tighter-binding operands print flat.
                    seq.push_back(make_literal(" - "));
                    seq.push_back(make_node(*e.rhs->lhs, prec_mul, d));
                } else {
                    seq.push_back(make_literal(" + "));
                    seq.push_back(make_node(*e.rhs, my_prec, d));
                }
                break;
            case E::Op::Sub:
                seq.push_back(make_node(*e.lhs, my_prec, d));
                seq.push_back(make_literal(" - "));
                // The subtrahend binds looser than '-' for Add/Sub only.
                seq.push_back(make_node(*e.rhs, prec_mul, d));
                break;
            case E::Op::Mul:
                if (expr_is_one(e.lhs)) {
                    seq.push_back(make_node(*e.rhs, my_prec, d));
                } else if (e.lhs->op == E::Op::Number && e.lhs->num().as_int()
                           && e.rhs->op == E::Op::Variable) {
                    // Juxtaposition is safe only for an integer coefficient.
                    seq.push_back(make_literal(
                        std::to_string(*e.lhs->num().as_int()) + std::string(e.rhs->name())));
                } else if (e.rhs->op == E::Op::Number && e.rhs->num().as_int()
                           && e.lhs->op == E::Op::Variable) {
                    seq.push_back(make_literal(
                        std::to_string(*e.rhs->num().as_int()) + std::string(e.lhs->name())));
                } else if (e.lhs->op == E::Op::Variable
                           && e.rhs->op == E::Op::Variable) {
                    const bool swapped = e.lhs->name() > e.rhs->name();
                    seq.push_back(make_literal(
                        std::string((swapped ? e.rhs : e.lhs)->name()) + " * "
                      + std::string((swapped ? e.lhs : e.rhs)->name())));
                } else {
                    seq.push_back(make_node(*e.lhs, my_prec, d));
                    seq.push_back(make_literal(" * "));
                    // A right-hand Div/Mul/Add factor needs parentheses.
                    seq.push_back(make_node(*e.rhs, prec_pow, d));
                }
                break;
            case E::Op::Div:
                seq.push_back(make_node(*e.lhs, prec_mul, d));
                seq.push_back(make_literal(" / "));
                // Only operands binding tighter than Div stay unparenthesized.
                seq.push_back(make_node(*e.rhs, prec_pow, d));
                break;
            case E::Op::Pow:
                seq.push_back(make_node(*e.lhs, my_prec + 1, d));
                seq.push_back(make_literal("^"));
                // The exponent goes through the normal precedence machinery
                // (a Rational exponent must come out parenthesized: x^1/2).
                seq.push_back(make_node(*e.rhs, my_prec + 1, d));
                break;
            default: break;
        }
        if (open) seq.push_back(make_close());
        push_seq(std::move(seq));
    }
}

}  // namespace algebra::detail::expr