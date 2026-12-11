// ── Definitions for <algebra/proof/proof_recorder.hpp> ─────────────────────────────
// The non-template record() overload lives HERE (one TU) instead of inline in
// the header, where it tripled into every tier that records proof events —
// the dedupe behind TODO_PRIORITARIO.md P4. Templates (record_built) stay
// inline by nature.
#include <algebra/proof/proof_recorder.hpp>

#include <initializer_list>
#include <utility>

namespace algebra::detail::proof {

auto ProofRecorder::record(TraceStepKind kind, std::string_view note,
                           bool decisive, std::initializer_list<const Expr*> exprs)
    -> void {
    if (!enabled()) return;
    if (static_cast<int>(events_.size()) >= max_events_) {
        truncated_ = true;   // keep recording nothing; mark once
        return;
    }
    TraceEvent ev;
    ev.step_id = next_id_++;
    ev.kind = kind;
    ev.note.assign(note.data(), note.size());
    ev.decisive = decisive;
    for (const auto* e : exprs)
        if (e) {
            const int id = intern(*e);
            if (id >= 0) ev.expr_refs.push_back(id);
        }
    events_.push_back(std::move(ev));
}

}  // namespace algebra::detail::proof